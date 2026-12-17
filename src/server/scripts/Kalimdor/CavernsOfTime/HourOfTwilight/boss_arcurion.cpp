/* ScriptData
SDName: boss_arcurion (rewrite)
SDCategory: Hour of Twilight
Mechanics (retail 4.3.0, Wowhead / Icy Veins / Warcraft Tavern):
 - Hand of Frost        : big frost hit on current target
 - Chains of Frost      : raid wide frost damage + root (65y, 10s)
 - Frozen Servitors     : canyon-edge adds, throw Icy Boulders on random players (Thrall burns them down)
 - Icy Tomb             : encases Thrall, tomb must be destroyed
 - Torrent of Frost     : at 30% hp, channelled raid damage + slow
EndScriptData */

#include "ScriptPCH.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "SpellAuraEffects.h"
#include "hour_of_twilight.h"

enum ArcurionTexts
{
    SAY_AGGRO   = 0,
    SAY_KILL    = 1,
    SAY_DEATH   = 2,
    SAY_HP_LOW  = 3,
    SAY_FORCES  = 4,   // boss emote, group 4
    SAY_TOMB    = 5
};

enum ArcurionSpells
{
    SPELL_HANDS_OF_FROST            = 102593,
    SPELL_CHAINS_OF_FROST           = 102582,
    SPELL_ICY_TOMB                  = 103252,
    SPELL_ICY_BOULDER_TARGET        = 102198,   // ground marker
    SPELL_ICY_BOULDER_IMPACT        = 102199,   // damage
    SPELL_TORRENT_OF_FROST          = 103962,
    SPELL_ARCURION_SPAWN_VISUAL     = 104767,
    SPELL_TELE_ARCURION_DEAD_VISUAL = 108928
};

enum ArcurionEvents
{
    EVENT_SUMMON_SERVITORS = 1,
    EVENT_HANDS_OF_FROST,
    EVENT_CHAINS_OF_FROST,
    EVENT_ICY_TOMB,
    EVENT_FREE_THRALL,
    EVENT_SERVITOR_BOULDER,
    EVENT_SERVITOR_IMPACT
};

#define SERVITOR_COUNT 14
// canyon edge positions (taken from sniffed spawn points already present in the old DB)
static Position const ServitorPositions[SERVITOR_COUNT] =
{
    {4739.72f,  84.1997f, 107.23f,  5.30915f},
    {4756.07f, 103.248f,  114.95f,  5.74322f},
    {4750.13f,  97.3125f, 112.217f, 5.8437f },
    {4818.98f,  44.75f,   106.324f, 3.22131f},
    {4771.36f, 110.743f,  121.498f, 5.00128f},
    {4838.94f,  90.1892f, 108.409f, 3.56877f},
    {4737.55f,  75.5538f, 105.757f, 5.68455f},
    {4842.17f, 110.13f,   107.272f, 4.03014f},
    {4777.38f,  30.809f,   92.5167f,1.58226f},
    {4788.47f, 125.67f,   129.112f, 4.73712f},
    {4796.06f, 131.432f,  132.468f, 4.60976f},
    {4827.03f,  50.566f,  108.63f,  3.05247f},
    {4831.26f,  64.6198f, 108.553f, 3.28342f},
    {4810.14f,  31.5191f, 104.593f, 2.3692f }
};

// Where the ice wall (exit) is built while the fight is alive
static Position const IceWallPos = {4711.87f, 33.5087f, 64.559f, 0.471238f};

class boss_arcurion : public CreatureScript
{
public:
    boss_arcurion() : CreatureScript("boss_arcurion") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new boss_arcurionAI(creature);
    }

    struct boss_arcurionAI : public ScriptedAI
    {
        boss_arcurionAI(Creature* creature) : ScriptedAI(creature), summons(creature)
        {
            instance = creature->GetInstanceScript();
            iceWallGuid = 0;
            tombThrallGuid = 0;
        }

        InstanceScript* instance;
        EventMap events;
        SummonList summons;
        bool torrentDone;
        bool servitorsSummoned;
        uint64 tombThrallGuid;
        uint64 iceWallGuid;

        void Reset()
        {
            events.Reset();
            summons.DespawnAll();
            torrentDone = false;
            servitorsSummoned = false;
            tombThrallGuid = 0;
            RemoveIceWall();

            me->RemoveAllAuras();
            if (instance)
                instance->SetData(DATA_ARCURION_EVENT, NOT_STARTED);
        }

        void RemoveIceWall()
        {
            if (iceWallGuid)
                if (GameObject* wall = ObjectAccessor::GetGameObject(*me, iceWallGuid))
                    wall->Delete();
            iceWallGuid = 0;
        }

        void EnterCombat(Unit* /*who*/)
        {
            if (instance)
                instance->SetData(DATA_ARCURION_EVENT, IN_PROGRESS);

            // exit wall (stored by guid so the DB-spawned wall at the dungeon start is never touched)
            if (GameObject* wall = me->SummonGameObject(GO_ICEWALL_DOOR, IceWallPos.GetPositionX(), IceWallPos.GetPositionY(),
                                                        IceWallPos.GetPositionZ(), IceWallPos.GetOrientation(), 0, 0, 0, 0, 0))
                iceWallGuid = wall->GetGUID();

            Talk(SAY_AGGRO);
            Talk(SAY_FORCES);

            events.ScheduleEvent(EVENT_SUMMON_SERVITORS, 5000);
            events.ScheduleEvent(EVENT_HANDS_OF_FROST, urand(5000, 8000));
            events.ScheduleEvent(EVENT_CHAINS_OF_FROST, urand(12000, 19000));
            events.ScheduleEvent(EVENT_ICY_TOMB, 30000);

            DoZoneInCombat();
        }

        void JustSummoned(Creature* summon)
        {
            summons.Summon(summon);
            summon->setActive(true);

            if (summon->GetEntry() == NPC_FROZEN_SERVITOR)
                summon->SetReactState(REACT_PASSIVE);
        }

        void SummonedCreatureDespawn(Creature* summon)
        {
            summons.Despawn(summon);
        }

        void KilledUnit(Unit* victim)
        {
            if (victim->GetTypeId() == TYPEID_PLAYER)
                Talk(SAY_KILL);
        }

        void JustDied(Unit* /*killer*/)
        {
            Talk(SAY_DEATH);
            DoCast(me, SPELL_TELE_ARCURION_DEAD_VISUAL, true);
            summons.DespawnAll();     // old script dereferenced a null "frozen" pointer here
            RemoveIceWall();

            if (instance)
                instance->SetData(DATA_ARCURION_EVENT, DONE);
        }

        void FreeThrall()
        {
            if (Creature* thrall = ObjectAccessor::GetCreature(*me, tombThrallGuid))
            {
                thrall->RemoveAurasDueToSpell(SPELL_ICY_TOMB);
                thrall->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_STUNNED);
                if (thrall->AI())
                    thrall->AI()->DoAction(ACTION_THRALL_FREE);
            }
            tombThrallGuid = 0;
        }

        void UpdateAI(const uint32 diff)
        {
            if (!UpdateVictim())
                return;

            events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            // 30%: Torrent of Frost (exactly once - the old script re-cast it every tick)
            if (!torrentDone && me->HealthBelowPct(30))
            {
                torrentDone = true;
                Talk(SAY_HP_LOW);
                DoCast(me, SPELL_TORRENT_OF_FROST);
                return;
            }

            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_SUMMON_SERVITORS:
                        if (!servitorsSummoned)
                        {
                            servitorsSummoned = true;
                            for (uint8 i = 0; i < SERVITOR_COUNT; ++i)
                                me->SummonCreature(NPC_FROZEN_SERVITOR, ServitorPositions[i], TEMPSUMMON_MANUAL_DESPAWN);
                        }
                        break;

                    case EVENT_HANDS_OF_FROST:
                        if (Unit* victim = SelectTarget(SELECT_TARGET_TOPAGGRO, 0, 0.0f, true))
                            DoCast(victim, SPELL_HANDS_OF_FROST);
                        events.ScheduleEvent(EVENT_HANDS_OF_FROST, urand(9000, 12000));
                        break;

                    case EVENT_CHAINS_OF_FROST:
                        DoCast(me, SPELL_CHAINS_OF_FROST);
                        events.ScheduleEvent(EVENT_CHAINS_OF_FROST, urand(17000, 20000));
                        break;

                    case EVENT_ICY_TOMB:
                        if (instance)
                        {
                            if (Creature* thrall = ObjectAccessor::GetCreature(*me, instance->GetData64(DATA_THRALL)))
                            {
                                Talk(SAY_TOMB);
                                DoCast(thrall, SPELL_ICY_TOMB, true);
                                tombThrallGuid = thrall->GetGUID();
                                if (thrall->AI())
                                    thrall->AI()->DoAction(ACTION_THRALL_TOMB);
                                // safety valve so the fight can never soft-lock if the tomb object is not killable
                                events.ScheduleEvent(EVENT_FREE_THRALL, 15000);
                            }
                        }
                        events.ScheduleEvent(EVENT_ICY_TOMB, urand(60000, 75000));
                        break;

                    case EVENT_FREE_THRALL:
                        FreeThrall();
                        break;

                    default:
                        break;
                }
            }

            DoMeleeAttackIfReady();
        }
    };
};

/* Frozen Servitor - throws Icy Boulders on random players, never melees */
class npc_hot_frozen_servitor : public CreatureScript
{
public:
    npc_hot_frozen_servitor() : CreatureScript("npc_hot_frozen_servitor") { }

    struct npc_hot_frozen_servitorAI : public ScriptedAI
    {
        npc_hot_frozen_servitorAI(Creature* creature) : ScriptedAI(creature) { }

        EventMap events;
        float tx, ty, tz;

        void Reset()
        {
            events.Reset();
            me->SetReactState(REACT_PASSIVE);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);
            events.ScheduleEvent(EVENT_SERVITOR_BOULDER, urand(5000, 10000));
        }

        void IsSummonedBy(Unit* /*summoner*/)
        {
            Reset();
        }

        Player* GetRandomPlayer()
        {
            std::list<Player*> candidates;
            Map::PlayerList const& list = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = list.begin(); itr != list.end(); ++itr)
                if (Player* p = itr->getSource())
                    if (HoTIsValidPlayer(p))
                        candidates.push_back(p);

            if (candidates.empty())
                return NULL;

            std::list<Player*>::iterator it = candidates.begin();
            std::advance(it, urand(0, candidates.size() - 1));
            return *it;
        }

        void UpdateAI(const uint32 diff)
        {
            events.Update(diff);

            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_SERVITOR_BOULDER:
                        if (Player* target = GetRandomPlayer())
                        {
                            tx = target->GetPositionX();
                            ty = target->GetPositionY();
                            tz = target->GetPositionZ();
                            // ground warning, impact 3s later so players can move out (retail behaviour)
                            me->CastSpell(tx, ty, tz, SPELL_ICY_BOULDER_TARGET, true);
                            events.ScheduleEvent(EVENT_SERVITOR_IMPACT, 3000);
                        }
                        else
                            events.ScheduleEvent(EVENT_SERVITOR_BOULDER, 3000);
                        break;

                    case EVENT_SERVITOR_IMPACT:
                        me->CastSpell(tx, ty, tz, SPELL_ICY_BOULDER_IMPACT, true);
                        events.ScheduleEvent(EVENT_SERVITOR_BOULDER, urand(8000, 12000));
                        break;
                }
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_hot_frozen_servitorAI(creature);
    }
};

void AddSC_boss_arcurion()
{
    new boss_arcurion();
    new npc_hot_frozen_servitor();
}
