/* ScriptData
SDName: boss_archbishop_benedictus (rewrite)
SDCategory: Hour of Twilight
Mechanics (retail 4.3.0):
 Phase 1 (100-60%) - Holy
  - Righteous Shear   : random player, holy AoE damage around target per stack
  - Purifying Light   : 3 orbs chase a player, explode as Purifying Blast (Thrall Chain Lightning kills orbs)
  - Wave of Virtue    : giant wave across platform, ~100k holy + knockback (Thrall's Water Shell protects)
 60% - Twilight Epiphany: transforms, Thrall imprisoned
 Phase 2 (60-0%) - Shadow, same set renamed: Twilight Shear, Corrupting Twilight (Twilight Blast),
  Wave of Twilight. Thrall Cleanses.
 Eclipse (achv 6132): kill 10 Twilight Sparks before the boss.
EndScriptData */

#include "ScriptPCH.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "SpellAuraEffects.h"
#include "hour_of_twilight.h"

enum BenedictusTexts
{
    SAY_AGGRO                = 0,
    SAY_KILL                 = 1,
    SAY_DEATH                = 2,
    SAY_EMOTE_TRANSFORM      = 4,
    SAY_TRANSFORM            = 5,
    SAY_WAVE_VIRTUE          = 6,
    SAY_WAVE_TWILIGHT        = 7,
    SAY_EMOTE_WAVE_VIRTUE    = 8,
    SAY_EMOTE_WAVE_TWILIGHT  = 9
};

enum BenedictusSpells
{
    // phase 1
    SPELL_RIGHTEOUS_SHEAR    = 103151,
    SPELL_PURIFYING_LIGHT    = 103565,
    SPELL_PURIFYING_BLAST    = 103651,
    SPELL_WAVE_VIRTUE        = 103678,
    // transition
    SPELL_TWILIGHT_EPIPHANY  = 103754,
    SPELL_TWILIGHT_PRISON    = 103755,
    // phase 2
    SPELL_TWILIGHT_SHEAR     = 103363,
    SPELL_CORRUPTING_TWILIGHT= 103767,
    SPELL_TWILIGHT_BLAST     = 95506,
    SPELL_WAVE_TWILIGHT      = 103780
};

enum BenedictusEvents
{
    EVENT_RIGHTEOUS_SHEAR = 1,
    EVENT_PURIFYING_LIGHT,
    EVENT_WAVE_VIRTUE_WARN,
    EVENT_WAVE_VIRTUE,
    EVENT_TWILIGHT_SHEAR,
    EVENT_CORRUPTING_TWILIGHT,
    EVENT_WAVE_TWILIGHT_WARN,
    EVENT_WAVE_TWILIGHT,
    EVENT_TRANSFORM,
    EVENT_FINISH_TRANSFORM
};

enum BenedictusMisc
{
    DISPLAY_NORMAL      = 38991,
    DISPLAY_TWILIGHT    = 38992,
    ACHIEVEMENT_ECLIPSE = 6132,
    ECLIPSE_SPARKS      = 10
};

class boss_archbishop_benedictus : public CreatureScript
{
public:
    boss_archbishop_benedictus() : CreatureScript("boss_archbishop_benedictus") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new boss_archbishop_benedictusAI(creature);
    }

    struct boss_archbishop_benedictusAI : public ScriptedAI
    {
        boss_archbishop_benedictusAI(Creature* creature) : ScriptedAI(creature), summons(creature)
        {
            instance = creature->GetInstanceScript();
        }

        InstanceScript* instance;
        EventMap events;
        SummonList summons;
        bool twilightPhase;
        bool transforming;

        void Reset()
        {
            events.Reset();
            summons.DespawnAll();
            twilightPhase = false;
            transforming = false;

            me->SetDisplayId(DISPLAY_NORMAL);          // old script never restored the model on wipe
            me->SetReactState(REACT_AGGRESSIVE);
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);

            if (instance)
            {
                instance->SetData(DATA_ARCHBISHOP_EVENT, NOT_STARTED);
                instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_TWILIGHT_PRISON);
            }
        }

        void EnterCombat(Unit* /*who*/)
        {
            Talk(SAY_AGGRO);
            DoZoneInCombat();

            events.ScheduleEvent(EVENT_RIGHTEOUS_SHEAR, 4000);
            events.ScheduleEvent(EVENT_PURIFYING_LIGHT, 8000);
            events.ScheduleEvent(EVENT_WAVE_VIRTUE_WARN, 27000);

            if (instance)
                instance->SetData(DATA_ARCHBISHOP_EVENT, IN_PROGRESS);
        }

        void JustSummoned(Creature* summon)
        {
            summons.Summon(summon);
            if (me->isInCombat())
                summon->setActive(true);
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
            summons.DespawnAll();

            if (instance)
            {
                instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_TWILIGHT_PRISON);
                instance->SetData(DATA_ARCHBISHOP_EVENT, DONE);

                if (instance->GetData(DATA_TWILIGHT_SPARKS) >= ECLIPSE_SPARKS)
                    instance->DoCompleteAchievement(ACHIEVEMENT_ECLIPSE);
            }

            // exit portals to both capitals (retail spawns one after the last boss)
            me->SummonGameObject(GO_PORTAL_STORMWIND, me->GetPositionX() + 6.0f, me->GetPositionY() + 4.0f, me->GetPositionZ(), 0.0f, 0, 0, 0, 0, 0);
            me->SummonGameObject(GO_PORTAL_ORGRIMMAR, me->GetPositionX() + 6.0f, me->GetPositionY() - 4.0f, me->GetPositionZ(), 0.0f, 0, 0, 0, 0, 0);
        }

        void DamageTaken(Unit* /*attacker*/, uint32& damage)
        {
            // Phase change at 60% - make sure a big hit cannot skip it
            if (!twilightPhase && !transforming && me->HealthBelowPctDamaged(60, damage))
            {
                damage = 0;
                me->SetHealth(me->CountPctFromMaxHealth(60));
                StartTransformation();
            }

            if (transforming)
                damage = 0;
        }

        void StartTransformation()
        {
            transforming = true;
            events.Reset();
            me->InterruptNonMeleeSpells(false);
            me->SetReactState(REACT_PASSIVE);
            me->AttackStop();

            Talk(SAY_EMOTE_TRANSFORM);
            DoCast(me, SPELL_TWILIGHT_EPIPHANY);

            if (instance)
                if (Creature* thrall = ObjectAccessor::GetCreature(*me, instance->GetData64(DATA_THRALL)))
                {
                    DoCast(thrall, SPELL_TWILIGHT_PRISON, true);
                    if (thrall->AI())
                        thrall->AI()->DoAction(ACTION_THRALL_PHASE2);
                }

            events.ScheduleEvent(EVENT_TRANSFORM, 2500);
        }

        void FinishTransformation()
        {
            transforming = false;
            twilightPhase = true;
            me->SetDisplayId(DISPLAY_TWILIGHT);
            Talk(SAY_TRANSFORM);
            me->SetReactState(REACT_AGGRESSIVE);

            events.ScheduleEvent(EVENT_TWILIGHT_SHEAR, 4000);
            events.ScheduleEvent(EVENT_CORRUPTING_TWILIGHT, 8000);
            events.ScheduleEvent(EVENT_WAVE_TWILIGHT_WARN, 27000);
        }

        void SummonOrbs(uint32 orbEntry)
        {
            for (uint8 i = 0; i < 3; ++i)
            {
                float angle = (float(i) * 2.0f * M_PI / 3.0f);
                float x = me->GetPositionX() + 2.5f * cos(angle);
                float y = me->GetPositionY() + 2.5f * sin(angle);
                me->SummonCreature(orbEntry, x, y, me->GetPositionZ() + 5.0f, 0.0f, TEMPSUMMON_TIMED_DESPAWN, 20000);
            }
        }

        void UpdateAI(const uint32 diff)
        {
            if (!UpdateVictim() && !transforming)
                return;

            events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_RIGHTEOUS_SHEAR:
                        if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 100.0f, true))
                            DoCast(target, SPELL_RIGHTEOUS_SHEAR);
                        events.ScheduleEvent(EVENT_RIGHTEOUS_SHEAR, urand(4000, 6000));
                        break;

                    case EVENT_PURIFYING_LIGHT:
                        DoCast(me, SPELL_PURIFYING_LIGHT);
                        SummonOrbs(NPC_PURIFYING_LIGHT);
                        events.ScheduleEvent(EVENT_PURIFYING_LIGHT, urand(17000, 20000));
                        break;

                    case EVENT_WAVE_VIRTUE_WARN:
                        // Thrall pops Water Shell 3 seconds ahead so players can stack in it
                        Talk(SAY_WAVE_VIRTUE);
                        Talk(SAY_EMOTE_WAVE_VIRTUE);
                        if (instance)
                            if (Creature* thrall = ObjectAccessor::GetCreature(*me, instance->GetData64(DATA_THRALL)))
                                if (thrall->AI())
                                    thrall->AI()->DoAction(ACTION_THRALL_WATER_SHELL);
                        events.ScheduleEvent(EVENT_WAVE_VIRTUE, 3000);
                        break;

                    case EVENT_WAVE_VIRTUE:
                        DoCast(me, SPELL_WAVE_VIRTUE);
                        events.ScheduleEvent(EVENT_WAVE_VIRTUE_WARN, 27000);
                        break;

                    case EVENT_TRANSFORM:
                        FinishTransformation();
                        break;

                    case EVENT_TWILIGHT_SHEAR:
                        if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 100.0f, true))
                            DoCast(target, SPELL_TWILIGHT_SHEAR);
                        events.ScheduleEvent(EVENT_TWILIGHT_SHEAR, urand(4000, 6000));
                        break;

                    case EVENT_CORRUPTING_TWILIGHT:
                        DoCast(me, SPELL_CORRUPTING_TWILIGHT);
                        SummonOrbs(NPC_CORRUPTING_TWILIGHT);
                        events.ScheduleEvent(EVENT_CORRUPTING_TWILIGHT, urand(17000, 20000));
                        break;

                    case EVENT_WAVE_TWILIGHT_WARN:
                        Talk(SAY_WAVE_TWILIGHT);
                        Talk(SAY_EMOTE_WAVE_TWILIGHT);
                        events.ScheduleEvent(EVENT_WAVE_TWILIGHT, 3000);
                        break;

                    case EVENT_WAVE_TWILIGHT:
                        DoCast(me, SPELL_WAVE_TWILIGHT);
                        events.ScheduleEvent(EVENT_WAVE_TWILIGHT_WARN, 27000);
                        break;
                }
            }

            if (!transforming)
                DoMeleeAttackIfReady();
        }
    };
};

/* Purifying Light / Corrupting Twilight orb - chases the nearest player and explodes */
class npc_hot_blast_orb : public CreatureScript
{
public:
    npc_hot_blast_orb() : CreatureScript("npc_hot_blast_orb") { }

    struct npc_hot_blast_orbAI : public ScriptedAI
    {
        npc_hot_blast_orbAI(Creature* creature) : ScriptedAI(creature) { }

        uint32 checkTimer;
        bool exploded;

        void Reset()
        {
            checkTimer = 1000;
            exploded = false;
            me->SetReactState(REACT_PASSIVE);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_DISABLE_MOVE);
        }

        void IsSummonedBy(Unit* /*summoner*/)
        {
            Reset();
        }

        void DoAction(const int32 action)
        {
            // Thrall Chain Lightning destroys the orb before it explodes
            if (action == ACTION_BLAST_ORB_RELEASE)
                me->DespawnOrUnsummon();
        }

        void Explode()
        {
            if (exploded)
                return;
            exploded = true;
            uint32 spell = (me->GetEntry() == NPC_PURIFYING_LIGHT) ? SPELL_PURIFYING_BLAST : SPELL_TWILIGHT_BLAST;
            DoCast(me, spell, true);
            me->DespawnOrUnsummon(500);
        }

        void UpdateAI(const uint32 diff)
        {
            if (exploded)
                return;

            if (checkTimer > diff)
            {
                checkTimer -= diff;
                return;
            }
            checkTimer = 500;

            Player* nearest = NULL;
            float best = 1000.0f;
            Map::PlayerList const& list = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = list.begin(); itr != list.end(); ++itr)
                if (Player* p = itr->getSource())
                    if (HoTIsValidPlayer(p))
                    {
                        float d = me->GetDistance(p);
                        if (d < best) { best = d; nearest = p; }
                    }

            if (!nearest)
                return;

            if (best <= 3.0f)
                Explode();
            else
            {
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);
                me->GetMotionMaster()->MovePoint(1, nearest->GetPositionX(), nearest->GetPositionY(), nearest->GetPositionZ());
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_hot_blast_orbAI(creature);
    }
};

/* Twilight Spark - only purpose is the Eclipse achievement counter */
class npc_hot_twilight_spark : public CreatureScript
{
public:
    npc_hot_twilight_spark() : CreatureScript("npc_hot_twilight_spark") { }

    struct npc_hot_twilight_sparkAI : public ScriptedAI
    {
        npc_hot_twilight_sparkAI(Creature* creature) : ScriptedAI(creature)
        {
            instance = creature->GetInstanceScript();
        }

        InstanceScript* instance;

        void JustDied(Unit* /*killer*/)
        {
            if (instance)
                instance->SetData(DATA_TWILIGHT_SPARKS, instance->GetData(DATA_TWILIGHT_SPARKS) + 1);
        }

        void UpdateAI(const uint32 /*diff*/)
        {
            if (!UpdateVictim())
                return;
            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_hot_twilight_sparkAI(creature);
    }
};

void AddSC_boss_archbishop_benedictus()
{
    new boss_archbishop_benedictus();
    new npc_hot_blast_orb();
    new npc_hot_twilight_spark();
}
