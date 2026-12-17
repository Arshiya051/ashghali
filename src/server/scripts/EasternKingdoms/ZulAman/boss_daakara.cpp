
#include "ScriptPCH.h"
#include "ObjectMgr.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "MapManager.h"
#include "Spell.h"
#include "Vehicle.h"
#include "Cell.h"
#include "CellImpl.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "CreatureTextMgr.h"

#include "zulaman.h"

// ---------------------------------------------------------------------------
//  Daakara (Zul'jin) - Zul'Aman final boss, 4.3.4 heroic.
//  creature_text groups of entry 23863 (see daakara_fix.sql / DB):
//   0 intro1, 1 intro2, 2 aggro, 3 berserk, 4 bear, 5 kill, 6 death,
//   7 lynx, 8 eagle, 9 dragonhawk, 10 fire breath, 11-14 form announcements
// ---------------------------------------------------------------------------

enum Yells
{
    YELL_INTRO                 = 0,
    YELL_INTRO_2               = 1,
    YELL_AGGRO                 = 2,
    YELL_BERSERK               = 3,
    YELL_BEAR                  = 4,
    YELL_KILL                  = 5,
    YELL_DEATH                 = 6,
    YELL_LYNX                  = 7,
    YELL_EAGLE                 = 8,
    YELL_DRAGONHAWK            = 9,
    YELL_FIRE_BREATH           = 10,

    ANN_BEAR                   = 11,
    ANN_LYNX                   = 12,
    ANN_EAGLE                  = 13,
    ANN_DRAGONHAWK             = 14
};

enum PhaseDaakara
{
    PHASE_NONE                  = 0,
    PHASE_TROLL                 = 1,
    // At 80%.
    PHASE_BEAR                  = 2,
    PHASE_LYNX                  = 3,
    // At 40%.
    PHASE_EAGLE                 = 4,
    PHASE_DRAGONHAWK            = 5
};

enum Spells
{
//====== Troll Form
    SPELL_WHIRLWIND             = 17207,
    SPELL_GRIEVOUS_THROW        = 43093,

//====== Bear Form
    SPELL_CREEPING_PARALYSIS    = 43095,
    SPELL_OVERPOWER             = 43456,
    SPELL_SURGE                 = 42402,

//====== Eagle Form
    SPELL_ZAP_DAMAGE            = 43137,   // contact damage of the feather vortex
    SPELL_CYCLONE_VISUAL        = 97835,
    SPELL_TOTEM_LIGHTNING       = 43301,   // cast by the lightning totem

//====== Lynx Form
    SPELL_CLAW_RAGE_CHARGE      = 42583,
    SPELL_CLAW_RAGE_DAMAGE      = 43150,
    SPELL_LYNX_RUSH             = 43153,

//====== Dragonhawk Form
    SPELL_FLAME_WHIRL           = 43213,
    SPELL_FLAME_BREATH          = 43140,
    SPELL_PILLAR_VISUAL         = 43218,
    SPELL_PILLAR_DAMAGE         = 43217,

//====== Transforms
    SPELL_SHAPE_OF_THE_BEAR     = 42594,
    SPELL_SHAPE_OF_THE_EAGLE    = 42606,
    SPELL_SHAPE_OF_THE_LYNX     = 42607,
    SPELL_SHAPE_OF_DRAGONHAWK   = 42608,

    SPELL_BERSERK               = 45078
};

enum Npc
{
    // custom entries, created by daakara_fix.sql
    CREATURE_FEATHER_VORTEX     = 9250001,
    CREATURE_LIGHTNING_TOTEM    = 9250002,
    CREATURE_COLUMN_OF_FIRE     = 9250003,
    // existing in the ZA database
    CREATURE_AMANI_LYNX         = 24043
};

enum Misc
{
    GO_ZULJIN_FIRE_DOOR         = 186859
};

enum Events
{
//====== Troll Form
    EVENT_WHIRLWIND             = 1,
    EVENT_GRIEVOUS_THROW,
//====== Bear Form
    EVENT_SURGE,
    EVENT_OVERPOWER,
    EVENT_CREEPING_PARALYSIS,
//====== Lynx Form
    EVENT_SUMMON_LYNX,
    EVENT_CLAW_RAGE,
    EVENT_CLAW_TICK,
    EVENT_LYNX_RUSH,
//====== Eagle Form
    EVENT_LIGHTNING_TOTEM,
    EVENT_SWEEPING_WINDS,
    EVENT_TORNADO_STOP,
//====== Dragonhawk Form
    EVENT_FLAME_BREATH,
    EVENT_FLAME_WHIRL,
    EVENT_PILLAR_OF_FIRE,

    EVENT_BERSERK
};

class boss_daakara : public CreatureScript
{
public:
    boss_daakara() : CreatureScript("boss_daakara") { }

    struct boss_daakaraAI : public ScriptedAI
    {
        boss_daakaraAI(Creature* creature) : ScriptedAI(creature), summons(me)
        {
            instance = creature->GetInstanceScript();
            introDone = false;
            introStage = 0;
            introTimer = 0;
            Phase = PHASE_NONE;
            firstSelection = false;
            secondSelection = false;
            isFlameBreathing = false;
            clawRageTicks = 0;
            lynxRushes = 0;
            clawTargetGUID = 0;
        }

        InstanceScript* instance;
        SummonList summons;
        EventMap events;

        bool introDone, firstSelection, secondSelection, isFlameBreathing;
        uint8 introStage;
        uint32 introTimer;
        PhaseDaakara Phase;
        uint32 clawRageTicks;
        uint32 lynxRushes;
        uint64 clawTargetGUID;

        // Never keep Unit* between updates (dangling pointer = crash); keep GUID and look it up.
        Player* GetPlayerByGUID(uint64 guid)
        {
            if (!guid)
                return NULL;

            Map* map = me->GetMap();
            if (!map)
                return NULL;

            Map::PlayerList const& players = map->GetPlayers();
            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                if (Player* player = itr->getSource())
                    if (player->GetGUID() == guid)
                        return player;

            return NULL;
        }

        void RemoveForms()
        {
            me->RemoveAurasDueToSpell(SPELL_SHAPE_OF_THE_BEAR);
            me->RemoveAurasDueToSpell(SPELL_SHAPE_OF_THE_LYNX);
            me->RemoveAurasDueToSpell(SPELL_SHAPE_OF_THE_EAGLE);
            me->RemoveAurasDueToSpell(SPELL_SHAPE_OF_DRAGONHAWK);
        }

        void SetFireDoor(bool open)
        {
            if (GameObject* door = me->FindNearestGameObject(GO_ZULJIN_FIRE_DOOR, 120.0f))
                door->SetGoState(open ? GO_STATE_ACTIVE : GO_STATE_READY);
        }

        void Reset()
        {
            events.Reset();
            summons.DespawnAll();

            if (instance)
                instance->SetData(DATA_DAAKARAEVENT, NOT_STARTED);

            Phase = PHASE_NONE;
            firstSelection = false;
            secondSelection = false;

            clawRageTicks = 0;
            lynxRushes = 0;
            clawTargetGUID = 0;
            isFlameBreathing = false;

            RemoveForms();

            if (me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE))
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);

            SetEquipmentSlots(false, 69916, 0, 0);
        }

        void MoveInLineOfSight(Unit* who)
        {
            if (!introDone && who && who->GetTypeId() == TYPEID_PLAYER && !me->isInCombat() && me->IsWithinDistInMap(who, 45.0f))
            {
                introDone = true;
                introStage = 1;
                introTimer = 12000;
                Talk(YELL_INTRO);
            }

            // keep the normal proximity aggro
            ScriptedAI::MoveInLineOfSight(who);
        }

        void EnterCombat(Unit* /*who*/)
        {
            introDone = true;
            introStage = 2;

            Talk(YELL_AGGRO);

            if (instance)
            {
                instance->SetData(DATA_DAAKARAEVENT, IN_PROGRESS);
                instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
            }

            SetFireDoor(false);
            DoZoneInCombat();

            EnterPhase(PHASE_TROLL);
            events.ScheduleEvent(EVENT_BERSERK, 10 * MINUTE * IN_MILLISECONDS);
        }

        void JustSummoned(Creature* summon)
        {
            summons.Summon(summon);
            summon->setActive(true);

            if (summon->GetEntry() == CREATURE_AMANI_LYNX && me->isInCombat() && summon->AI())
                summon->AI()->DoZoneInCombat();
        }

        void EnterEvadeMode()
        {
            ScriptedAI::EnterEvadeMode();   // clears threat/combat, goes home, calls Reset()

            summons.DespawnAll();
            RemoveForms();
            me->SetHealth(me->GetMaxHealth());

            SetFireDoor(true);

            if (instance)
            {
                instance->SetData(DATA_DAAKARAEVENT, FAIL);
                instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
            }
        }

        void KilledUnit(Unit* victim)
        {
            if (victim && victim->GetTypeId() == TYPEID_PLAYER)
                Talk(YELL_KILL);
        }

        void JustDied(Unit* /*killer*/)
        {
            Talk(YELL_DEATH);
            summons.DespawnAll();
            events.Reset();

            SetFireDoor(true);

            if (instance)
            {
                instance->SetData(DATA_DAAKARAEVENT, DONE);
                instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
            }
        }

        void EnterPhase(PhaseDaakara NextPhase)
        {
            switch (NextPhase)
            {
                case PHASE_TROLL:
                    events.ScheduleEvent(EVENT_WHIRLWIND, 7000);
                    events.ScheduleEvent(EVENT_GRIEVOUS_THROW, 9500);
                    break;

                case PHASE_BEAR:
                    SetEquipmentSlots(false, 0, 0, 0);
                    Talk(YELL_BEAR);
                    Talk(ANN_BEAR);
                    DoCast(me, SPELL_SHAPE_OF_THE_BEAR, true);

                    events.ScheduleEvent(EVENT_SURGE, 6000);
                    events.ScheduleEvent(EVENT_OVERPOWER, 15000);
                    events.ScheduleEvent(EVENT_CREEPING_PARALYSIS, 9000);
                    break;

                case PHASE_LYNX:
                    SetEquipmentSlots(false, 0, 0, 0);
                    Talk(YELL_LYNX);
                    Talk(ANN_LYNX);
                    DoCast(me, SPELL_SHAPE_OF_THE_LYNX, true);

                    clawRageTicks = 0;
                    lynxRushes = 0;
                    events.ScheduleEvent(EVENT_SUMMON_LYNX, 2000);
                    events.ScheduleEvent(EVENT_CLAW_RAGE, 6000);
                    break;

                case PHASE_EAGLE:
                {
                    SetEquipmentSlots(false, 0, 0, 0);
                    Talk(YELL_EAGLE);
                    Talk(ANN_EAGLE);
                    DoCast(me, SPELL_SHAPE_OF_THE_EAGLE, true);

                    // one feather vortex per player, they chase their player
                    Map::PlayerList const& players = me->GetMap()->GetPlayers();
                    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                    {
                        Player* player = itr->getSource();
                        if (!player || !player->isAlive())
                            continue;

                        if (Creature* vortex = me->SummonCreature(CREATURE_FEATHER_VORTEX, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), 0.0f, TEMPSUMMON_MANUAL_DESPAWN))
                            if (vortex->AI())
                                vortex->AI()->AttackStart(player);
                    }

                    events.ScheduleEvent(EVENT_LIGHTNING_TOTEM, 3000);
                    events.ScheduleEvent(EVENT_SWEEPING_WINDS, 12000);

                    me->GetMotionMaster()->Clear();
                    me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);
                    break;
                }

                case PHASE_DRAGONHAWK:
                    SetEquipmentSlots(false, 0, 0, 0);
                    Talk(YELL_DRAGONHAWK);
                    Talk(ANN_DRAGONHAWK);
                    DoCast(me, SPELL_SHAPE_OF_DRAGONHAWK, true);

                    events.ScheduleEvent(EVENT_FLAME_BREATH, 7000);
                    events.ScheduleEvent(EVENT_FLAME_WHIRL, 5000);
                    events.ScheduleEvent(EVENT_PILLAR_OF_FIRE, 6000);
                    break;

                default:
                    break;
            }
            Phase = NextPhase;

            if (NextPhase != PHASE_TROLL && NextPhase != PHASE_EAGLE && me->GetVictim())
                AttackStart(me->GetVictim());
        }

        void DamageDealt(Unit* target, uint32 &damage, DamageEffectType /*damagetype*/)
        {
            if (isFlameBreathing && target)
            {
                if (!me->HasInArc(M_PI/6, target))
                    damage = 0;
            }
        }

        void UpdateAI(const uint32 diff)
        {
            if (!UpdateVictim())
            {
                // intro speech runs out of combat
                if (introStage == 1 && !me->isInCombat())
                {
                    if (introTimer <= diff)
                    {
                        Talk(YELL_INTRO_2);
                        introStage = 2;
                    }
                    else
                        introTimer -= diff;
                }
                return;
            }

            // Phase changes are checked first, so a long cast can not delay them.
            if (me->HealthBelowPct(81) && !firstSelection)
            {
                events.CancelEvent(EVENT_WHIRLWIND);
                events.CancelEvent(EVENT_GRIEVOUS_THROW);
                firstSelection = true;
                EnterPhase(urand(0, 1) ? PHASE_BEAR : PHASE_LYNX);
            }

            if (me->HealthBelowPct(41) && !secondSelection && firstSelection)
            {
                events.Reset();
                events.ScheduleEvent(EVENT_BERSERK, 6 * MINUTE * IN_MILLISECONDS);
                RemoveForms();
                isFlameBreathing = false;
                secondSelection = true;
                EnterPhase(urand(0, 1) ? PHASE_EAGLE : PHASE_DRAGONHAWK);
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            if (isFlameBreathing)
            {
                if (!me->IsNonMeleeSpellCasted(false))
                {
                    isFlameBreathing = false;
                    if (me->GetVictim())
                        AttackStart(me->GetVictim());
                }
                else
                    return;
            }

            events.Update(diff);

            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    //====== Troll Form
                    case EVENT_WHIRLWIND:
                        DoCast(me, SPELL_WHIRLWIND);
                        events.ScheduleEvent(EVENT_WHIRLWIND, urand(15000, 20000));
                        break;

                    case EVENT_GRIEVOUS_THROW:
                        if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 100.0f, true))
                            DoCast(target, SPELL_GRIEVOUS_THROW);
                        events.ScheduleEvent(EVENT_GRIEVOUS_THROW, urand(10000, 11000));
                        break;

                    //====== Bear Form
                    case EVENT_SURGE:
                        if (Unit* target = SelectTarget(SELECT_TARGET_FARTHEST, 0, 80.0f, true))
                            DoCast(target, SPELL_SURGE);
                        events.ScheduleEvent(EVENT_SURGE, urand(15000, 20000));
                        break;

                    case EVENT_OVERPOWER:
                        DoCastVictim(SPELL_OVERPOWER);
                        events.ScheduleEvent(EVENT_OVERPOWER, urand(11000, 15000));
                        break;

                    case EVENT_CREEPING_PARALYSIS:
                    {
                        Map::PlayerList const& players = me->GetMap()->GetPlayers();
                        for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                            if (Player* player = itr->getSource())
                                if (player->isAlive())
                                    DoCast(player, SPELL_CREEPING_PARALYSIS, true);

                        events.ScheduleEvent(EVENT_CREEPING_PARALYSIS, urand(19000, 21000));
                        break;
                    }

                    //====== Lynx Form
                    case EVENT_SUMMON_LYNX:
                        for (uint8 i = 0; i < 2; ++i)
                            me->SummonCreature(CREATURE_AMANI_LYNX, me->GetPositionX() + frand(-4.0f, 4.0f), me->GetPositionY() + frand(-4.0f, 4.0f), me->GetPositionZ(), me->GetOrientation(), TEMPSUMMON_CORPSE_TIMED_DESPAWN, 20000);
                        break;

                    case EVENT_CLAW_RAGE:
                        clawRageTicks = 0;
                        clawTargetGUID = 0;
                        if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 100.0f, true))
                        {
                            clawTargetGUID = target->GetGUID();
                            DoCast(target, SPELL_CLAW_RAGE_CHARGE, true);
                            events.ScheduleEvent(EVENT_CLAW_TICK, 500);
                        }
                        else
                            events.ScheduleEvent(EVENT_CLAW_RAGE, 5000);
                        break;

                    case EVENT_CLAW_TICK:
                    {
                        Player* target = GetPlayerByGUID(clawTargetGUID);
                        if (target && target->isAlive() && clawRageTicks < 10)
                        {
                            DoCast(target, SPELL_CLAW_RAGE_DAMAGE, true);
                            ++clawRageTicks;
                            events.ScheduleEvent(EVENT_CLAW_TICK, 500);
                        }
                        else
                        {
                            clawTargetGUID = 0;
                            clawRageTicks = 0;
                            lynxRushes = 0;
                            events.ScheduleEvent(EVENT_LYNX_RUSH, 1000);
                        }
                        break;
                    }

                    case EVENT_LYNX_RUSH:
                        if (lynxRushes < 4)
                        {
                            if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 100.0f, true))
                                DoCast(target, SPELL_LYNX_RUSH, true);

                            ++lynxRushes;
                            events.ScheduleEvent(EVENT_LYNX_RUSH, 1000);
                        }
                        else
                        {
                            lynxRushes = 0;
                            events.ScheduleEvent(EVENT_CLAW_RAGE, urand(12000, 16000));
                        }
                        break;

                    //====== Eagle Form
                    case EVENT_LIGHTNING_TOTEM:
                    {
                        float x, y, z;
                        me->GetClosePoint(x, y, z, me->GetObjectSize(), frand(4.0f, 10.0f), frand(0.0f, 6.28f));
                        me->SummonCreature(CREATURE_LIGHTNING_TOTEM, x, y, z, 0.0f, TEMPSUMMON_TIMED_DESPAWN, 40000);
                        events.ScheduleEvent(EVENT_LIGHTNING_TOTEM, urand(15000, 18000));
                        break;
                    }

                    case EVENT_SWEEPING_WINDS:
                    {
                        // vortices run around randomly for a short time
                        std::list<Creature*> vortices;
                        GetCreatureListWithEntryInGrid(vortices, me, CREATURE_FEATHER_VORTEX, 150.0f);
                        for (std::list<Creature*>::iterator iter = vortices.begin(); iter != vortices.end(); ++iter)
                            if (*iter && (*iter)->isAlive())
                            {
                                (*iter)->SetWalk(false);
                                (*iter)->SetSpeed(MOVE_RUN, 2.5f);
                                (*iter)->GetMotionMaster()->MoveRandom(20.0f);
                            }

                        events.ScheduleEvent(EVENT_TORNADO_STOP, 3000);
                        events.ScheduleEvent(EVENT_SWEEPING_WINDS, urand(16000, 20000));
                        break;
                    }

                    case EVENT_TORNADO_STOP:
                    {
                        std::list<Creature*> vortices;
                        GetCreatureListWithEntryInGrid(vortices, me, CREATURE_FEATHER_VORTEX, 150.0f);
                        for (std::list<Creature*>::iterator iter = vortices.begin(); iter != vortices.end(); ++iter)
                        {
                            if (!*iter || !(*iter)->isAlive())
                                continue;

                            (*iter)->SetSpeed(MOVE_RUN, 1.0f);
                            (*iter)->GetMotionMaster()->Clear();
                            if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 100.0f, true))
                                if ((*iter)->AI())
                                    (*iter)->AI()->AttackStart(target);
                        }
                        break;
                    }

                    //====== Dragonhawk Form
                    case EVENT_FLAME_BREATH:
                        if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 100.0f, true))
                        {
                            Talk(YELL_FIRE_BREATH);
                            me->StopMoving();
                            DoCast(target, SPELL_FLAME_BREATH);
                            isFlameBreathing = true;
                        }
                        events.ScheduleEvent(EVENT_FLAME_BREATH, urand(10000, 15000));
                        break;

                    case EVENT_FLAME_WHIRL:
                        DoCast(me, SPELL_FLAME_WHIRL);
                        events.ScheduleEvent(EVENT_FLAME_WHIRL, urand(10000, 12000));
                        break;

                    case EVENT_PILLAR_OF_FIRE:
                        if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 100.0f, true))
                            me->SummonCreature(CREATURE_COLUMN_OF_FIRE, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), 0.0f, TEMPSUMMON_TIMED_DESPAWN, 30000);
                        events.ScheduleEvent(EVENT_PILLAR_OF_FIRE, urand(8000, 11000));
                        break;

                    case EVENT_BERSERK:
                        Talk(YELL_BERSERK);
                        DoCast(me, SPELL_BERSERK, true);
                        break;
                }
            }

            if (Phase != PHASE_EAGLE)
                DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new boss_daakaraAI(creature);
    }
};

// ---------------------------------------------------------------------------
//  Feather Vortex: chases a player, damages players it touches.
// ---------------------------------------------------------------------------
class mob_daakara_vortex : public CreatureScript
{
public:
    mob_daakara_vortex() : CreatureScript("mob_daakara_vortex") { }

    struct mob_daakara_vortexAI : public ScriptedAI
    {
        mob_daakara_vortexAI(Creature* creature) : ScriptedAI(creature)
        {
            hitTimer = 1000;
        }

        uint32 hitTimer;

        void Reset()
        {
            hitTimer = 1000;
            DoCast(me, SPELL_CYCLONE_VISUAL, true);
        }

        void EnterCombat(Unit* /*target*/) { }

        void UpdateAI(const uint32 diff)
        {
            if (hitTimer > diff)
            {
                hitTimer -= diff;
                return;
            }
            hitTimer = 1000;

            Map* map = me->GetMap();
            if (!map)
                return;

            Map::PlayerList const& players = map->GetPlayers();
            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                if (Player* player = itr->getSource())
                    if (player->isAlive() && me->IsWithinDist(player, 4.0f))
                        DoCast(player, SPELL_ZAP_DAMAGE, true);
        }
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new mob_daakara_vortexAI(creature);
    }
};

// ---------------------------------------------------------------------------
//  Lightning Totem: low health, casts lightning at a random player.
// ---------------------------------------------------------------------------
class mob_daakara_totem : public CreatureScript
{
public:
    mob_daakara_totem() : CreatureScript("mob_daakara_totem") { }

    struct mob_daakara_totemAI : public ScriptedAI
    {
        mob_daakara_totemAI(Creature* creature) : ScriptedAI(creature)
        {
            castTimer = 2000;
        }

        uint32 castTimer;

        void Reset()
        {
            castTimer = 2000;
            me->SetReactState(REACT_PASSIVE);
        }

        void EnterCombat(Unit* /*target*/) { }

        void UpdateAI(const uint32 diff)
        {
            if (castTimer > diff)
            {
                castTimer -= diff;
                return;
            }
            castTimer = 2000;

            Map* map = me->GetMap();
            if (!map)
                return;

            std::list<Player*> targets;
            Map::PlayerList const& players = map->GetPlayers();
            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                if (Player* player = itr->getSource())
                    if (player->isAlive() && me->IsWithinDist(player, 40.0f))
                        targets.push_back(player);

            if (targets.empty())
                return;

            std::list<Player*>::iterator it = targets.begin();
            std::advance(it, urand(0, targets.size() - 1));
            DoCast(*it, SPELL_TOTEM_LIGHTNING, true);
        }
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new mob_daakara_totemAI(creature);
    }
};

// ---------------------------------------------------------------------------
//  Column of Fire: damages players standing in it for 30 seconds.
// ---------------------------------------------------------------------------
class mob_daakara_pillar : public CreatureScript
{
public:
    mob_daakara_pillar() : CreatureScript("mob_daakara_pillar") { }

    struct mob_daakara_pillarAI : public ScriptedAI
    {
        mob_daakara_pillarAI(Creature* creature) : ScriptedAI(creature)
        {
            tickTimer = 1000;
        }

        uint32 tickTimer;

        void Reset()
        {
            tickTimer = 1000;
            me->SetReactState(REACT_PASSIVE);
            DoCast(me, SPELL_PILLAR_VISUAL, true);
        }

        void EnterCombat(Unit* /*target*/) { }

        void UpdateAI(const uint32 diff)
        {
            if (tickTimer > diff)
            {
                tickTimer -= diff;
                return;
            }
            tickTimer = 1000;

            Map* map = me->GetMap();
            if (!map)
                return;

            Map::PlayerList const& players = map->GetPlayers();
            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                if (Player* player = itr->getSource())
                    if (player->isAlive() && me->IsWithinDist(player, 3.0f))
                        DoCast(player, SPELL_PILLAR_DAMAGE, true);
        }
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new mob_daakara_pillarAI(creature);
    }
};

void AddSC_boss_daakara()
{
    new boss_daakara();
    new mob_daakara_vortex();
    new mob_daakara_totem();
    new mob_daakara_pillar();
}
