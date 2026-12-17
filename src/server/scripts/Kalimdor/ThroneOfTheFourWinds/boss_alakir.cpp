/*
 * Al'Akir (Throne of the Four Winds, 4.3.4)
 *
 * Tuned against the Wowhead Cataclysm Classic guide:
 *   https://www.wowhead.com/cata/guide/raids/throne-of-the-four-winds/alakir-strategy
 *
 *   Phase 1  100% -> 80%  Electrocute (nobody in melee range), Static Shock (casting in melee
 *                         range), Wind Burst every 25 s, Lightning Strike every 10 s,
 *                         Squall Line every 30 s (full circle in 30 s, alternating direction),
 *                         Ice Storms (trail melts after 15 s)
 *   Phase 2   80% -> 25%  Acid Rain, Stormling every 20 s (killing one gives Al'Akir
 *                         "Feedback"), Squall Line every 30 s, Electrocute, Static Shock
 *   Phase 3   25% ->  0%  Raid is lifted into the Relentless Storm: Lightning every 4 s,
 *                         Lightning Rod every 20 s, Wind Burst every 25 s, Lightning Clouds
 *                         15 s into the phase and every 10 s afterwards, placed in a fixed
 *                         high / lower / low / higher height pattern (never fully random, so a
 *                         safe altitude always exists). Stormlings are removed when the phase
 *                         starts, the Feedback aura on Al'Akir keeps running until it expires
 *                         (Four Play = Al'Akir dies while Feedback is still active).
 *   Berserk               9 minutes after the pull, all difficulties (Wowhead / Icy Veins / Warcraft Wiki).
 *   Static Shock          Used on every difficulty (design document: casting in melee range
 *                         must trigger it).
 *   Squall Line           Heroic: TWO walls at the same time, turning in opposite directions.
 *
 * All helper creatures keep their ORIGINAL entries (see throne_of_the_four_winds.h).
 */

#include "ScriptPCH.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "WorldPacket.h"
#include "Vehicle.h"
#include "throne_of_the_four_winds.h"

enum AlakirSpells
{
    SPELL_BERSERK                       = 47008,
    SPELL_TOO_CLOSE_KNOCKBACK           = 90658,
    SPELL_STATIC_SHOCK                  = 87873,
    SPELL_SQUALL_LINE                   = 87856,   // cast by a player on the tornado that caught him
    SPELL_WIND_BURST                    = 87770,
    SPELL_LIGHTNING_STRIKE_PLAYERS      = 88214,
    SPELL_LIGHTNING_STRIKE_SINGLE       = 95764,
    SPELL_LIGHTNING_STRIKE_EFFECT       = 88238,
    SPELL_ELECTROCUTE                   = 88427,
    SPELL_FEEDBACK                      = 87904,
    SPELL_ACID_RAIN                     = 88290,
    SPELL_ACID_RAIN_REMOVE              = 91216,
    SPELL_WIND_BURST_INSTANT            = 88858,
    SPELL_RELENTLESS_STORM_VEHICLE      = 89104,
    SPELL_RELENTLESS_STORM_VISUAL       = 89428,
    SPELL_RELENTLESS_STORM_RING         = 88866,
    SPELL_RELENTLESS_STORM_CHANNEL      = 88875,
    SPELL_EYE_OF_THE_STORM              = 89107,   // flight buff
    SPELL_LIGHTNING                     = 89641,
    SPELL_LIGHTNING_ROD                 = 89666,
    SPELL_LIGHTNING_CLOUDS_SINGLE_VIS   = 89583,
    SPELL_LIGHTNING_CLOUDS_DMG          = 89587,
    SPELL_EYE_OF_THE_STORM_TRIGGERED    = 82724,

    // Ice Storm
    SPELL_ICE_STORM_VISUAL              = 87472,
    SPELL_ICE_STORM_ZONE                = 87469,    // aura: every 0.5 s FORCE_CAST 91020 (damage + slow) on enemies next to the npc

    // Stormling
    SPELL_STORMLING_AURA                = 87905,
    SPELL_STORMLING_AURA_VISUAL         = 87906,
    SPELL_STORMLING_PRE_AURA            = 87913,

    SPELL_SLIPSTREAM_BUFF               = 87740,
};

enum AlakirEvents
{
    EVENT_MELEE_CHECK = 1,
    EVENT_STATIC_SHOCK,
    EVENT_SQUALL_LINE,
    EVENT_WIND_BURST,
    EVENT_ICE_STORM,
    EVENT_LIGHTNING_STRIKE,
    EVENT_STORMLING,
    EVENT_LIGHTNING,
    EVENT_LIGHTNING_ROD,
    EVENT_WIND_BURST_INSTANT,
    EVENT_LIGHTNING_CLOUDS,
    EVENT_EYE_OF_THE_STORM_REFRESH,
    EVENT_BERSERK,
    EVENT_CHECK_STORM,
};

enum AlakirPhase
{
    PHASE_NONE,
    PHASE_ICE_STORM,     // 100% - 80%
    PHASE_STORMLING,     // 80%  - 25%
    PHASE_WEATHER,       // 25%  - 0%
};

enum AlakirMisc
{
    DATA_ALAKIR_BUFF                    = 1,
    DATA_CLOUDS_DEAL_DMG                = 2,

    TIMER_MELEE_CHECK                   = 400,
    TIMER_STATIC_SHOCK_CHECK            = 1000,     // how often we look for a caster in melee range
    TIMER_STATIC_SHOCK_COOLDOWN         = 5000,
    TIMER_SQUALL_LINE_FIRST             = 12000,
    TIMER_SQUALL_LINE                   = 30000,    // Wowhead: every 30 s
    TIMER_WIND_BURST                    = 25000,    // Wowhead: roughly every 25 s (phase 1 and 3)
    TIMER_ICE_STORM                     = 10000,
    TIMER_ICE_STORM_REPEAT              = 20000,
    TIMER_STORMLING                     = 20000,    // Wowhead: every 20 s in phase 2
    TIMER_LIGHTNING_STRIKE              = 10000,    // Wowhead: every 10 s
    TIMER_LIGHTNING                     = 4000,     // Wowhead: every 4 s in phase 3
    TIMER_LIGHTNING_ROD                 = 20000,    // Wowhead: every 20 s in phase 3
    TIMER_LIGHTNING_CLOUDS_FIRST        = 15000,    // Wowhead: 15 s into phase 3 ...
    TIMER_LIGHTNING_CLOUDS              = 10000,    // ... and every 10 s afterwards
    LIGHTNING_CLOUD_ARM_TIME            = 5000,     // the cloud becomes dangerous 5 s after it appeared
    LIGHTNING_CLOUD_LIFETIME            = 35000,    // 5 s arming + 30 s lifetime
    TIMER_BERSERK                       = 540000,   // 9 minutes from the pull

    ICE_STORM_TRAIL_LIFETIME            = 15000,    // Wowhead: the trail melts after 15 s
    SQUALL_LINE_ROTATION_TIME           = 30000,    // Wowhead: full circle in 30 s
    SQUALL_LINE_LIFETIME                = 32000,
    SQUALL_LINE_STEP                    = 1000,
    STORM_RING_RADIUS                   = 150,
    STORM_CATCH_RADIUS                  = 80,
};

Position const CenterPoint = { -49.6458f, 815.082f, 191.101f, 3.12414f };

// Lightning Clouds height pattern (yards above the platform level, CenterPoint.z).
// The damage only hits players within +-10 yards of a cloud layer, so the pattern is:
//   cloud 1 high, cloud 2 slightly lower, cloud 3 low, cloud 4 slightly higher than 3, repeat.
// Clouds live 30 s and a new one comes every 10 s, so at most three layers exist at once and
// a free band always remains in the middle. Change the two values to move the whole pattern.
float const CLOUD_HEIGHT_LOW  = 12.0f;
float const CLOUD_HEIGHT_HIGH = 72.0f;
float const CLOUD_HEIGHT_STEP = 14.0f;

Position const SquallLinePos[2] =
{
    {-13.16094f, 780.8931f, 191.1009f, 3.566774f},
    {0.279162f, 812.344f, 191.1009f, 1.905972f},
};

// ---------------------------------------------------------------------------
//  helpers
// ---------------------------------------------------------------------------
static void AlakirMakeUntouchable(Creature* creature, bool selectable = false)
{
    creature->SetReactState(REACT_PASSIVE);
    if (!selectable)
        creature->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
    creature->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
    creature->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED);
    creature->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, true);
    creature->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_GRIP, true);
}

// Point on the circle around the arena centre, `angleDelta` radians further along
// the same circle the unit currently stands on.
static void AlakirCirclePoint(Unit const* unit, float radius, float angleDelta, float& x, float& y)
{
    float angle = atan2(unit->GetPositionY() - CenterPoint.GetPositionY(), unit->GetPositionX() - CenterPoint.GetPositionX());
    angle += angleDelta;
    x = CenterPoint.GetPositionX() + radius * cos(angle);
    y = CenterPoint.GetPositionY() + radius * sin(angle);
}

// Point `radius` yards from the centre, in the direction of `unit`.
static void AlakirPointTowards(Unit const* unit, float radius, float& x, float& y)
{
    AlakirCirclePoint(unit, radius, 0.0f, x, y);
}

// ---------------------------------------------------------------------------
//  Al'Akir
// ---------------------------------------------------------------------------
class boss_alakir : public CreatureScript
{
public:
    boss_alakir() : CreatureScript("boss_alakir") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new boss_alakirAI(creature);
    }

    struct boss_alakirAI : public BossAI
    {
        boss_alakirAI(Creature* creature) : BossAI(creature, DATA_ALAKIR_EVENT),
            phase(PHASE_NONE), castedElectrocute(false), squallClockwise(false), rangeCheckTimer(TIMER_MELEE_CHECK) { }

        AlakirPhase phase;
        bool castedElectrocute;
        bool squallClockwise;
        uint32 rangeCheckTimer;
        uint8 cloudStep;
        bool feedbackOnKill;        // auras are already gone when JustDied() runs, so it is sampled on the lethal hit

        void Reset()
        {
            _Reset();
            cloudStep = 0;
            feedbackOnKill = false;

            me->AddUnitState(UNIT_STATE_IGNORE_UNATTACKABLE);
            me->AddUnitState(UNIT_STATE_IGNORE_LOS);
            me->RemoveAurasDueToSpell(SPELL_ACID_RAIN);
            me->RemoveAurasDueToSpell(SPELL_BERSERK);
            me->RemoveAurasDueToSpell(SPELL_FEEDBACK);
            me->RemoveAurasDueToSpell(SPELL_TOO_CLOSE_KNOCKBACK);   // applied in EnterCombat, not while the grid loads
            me->StopMoving();

            phase = PHASE_NONE;
            castedElectrocute = false;
            squallClockwise = false;
            rangeCheckTimer = TIMER_MELEE_CHECK;

            if (instance)
            {
                instance->SetData(DATA_ALAKIR_FLIGHT_PHASE, NOT_STARTED);
                instance->SetData(DATA_ALAKIR_EVENT, NOT_STARTED);
                instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_EYE_OF_THE_STORM_TRIGGERED);
            }
        }

        void CleanupPlayers()
        {
            if (!instance)
                return;

            instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_RELENTLESS_STORM_VISUAL);
            instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_RELENTLESS_STORM_VEHICLE);
        }

        void EnterEvadeMode()
        {
            _EnterEvadeMode();
            // wipe: EVERYTHING the boss summoned has to disappear (stormlings, ice, squall lines,
            // lightning clouds, storm vehicles ...) so the next attempt starts clean
            summons.DespawnAll();
            DespawnCreatures(NPC_STORMLING);
            DespawnCreatures(NPC_LIGHTNING_CLOUD_TRIGGER);
            DespawnCreatures(NPC_RING_TRIGGER);
            summons.DespawnEntry(NPC_SQUILL_LINE_1);
            summons.DespawnEntry(NPC_SQUILL_LINE_2);
            summons.DespawnEntry(NPC_SQUILL_1);
            summons.DespawnEntry(NPC_SQUILL_2);
            summons.DespawnEntry(NPC_ICE_STORM);
            summons.DespawnEntry(NPC_ICE_STORM_RAIN);
            summons.DespawnEntry(NPC_STORMLING_PRE_EFFECT);
            DespawnCreatures(NPC_STORMLING_PRE_EFFECT);
            DespawnCreatures(NPC_SQUILL_LINE_1);
            DespawnCreatures(NPC_SQUILL_LINE_2);
            DespawnCreatures(NPC_SQUILL_1);
            DespawnCreatures(NPC_SQUILL_2);
            DespawnCreatures(NPC_RELENTLESS_STORM);
            DespawnCreatures(NPC_RELENTLESS_STORM_VEHICLE);
            CleanupPlayers();

            if (instance)
            {
                instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_EYE_OF_THE_STORM);
                instance->SetData(DATA_ALAKIR_FLIGHT_PHASE, FAIL);
                instance->SetData(DATA_ALAKIR_EVENT, FAIL);
            }
            Reset();
        }

        void EnterCombat(Unit* /*who*/)
        {
            _EnterCombat();
            Talk(0);
            if (!me->HasAura(SPELL_TOO_CLOSE_KNOCKBACK))
                me->AddAura(SPELL_TOO_CLOSE_KNOCKBACK, me);

            events.Reset();
            events.ScheduleEvent(EVENT_BERSERK, TIMER_BERSERK);
            events.ScheduleEvent(EVENT_MELEE_CHECK, TIMER_MELEE_CHECK);
            events.ScheduleEvent(EVENT_STATIC_SHOCK, TIMER_STATIC_SHOCK_CHECK);
            events.ScheduleEvent(EVENT_SQUALL_LINE, TIMER_SQUALL_LINE_FIRST);
            events.ScheduleEvent(EVENT_WIND_BURST, TIMER_WIND_BURST);
            events.ScheduleEvent(EVENT_ICE_STORM, TIMER_ICE_STORM);
            events.ScheduleEvent(EVENT_LIGHTNING_STRIKE, TIMER_LIGHTNING_STRIKE);

            DoZoneInCombat();
            phase = PHASE_ICE_STORM;

            if (instance)
                instance->SetData(DATA_ALAKIR_EVENT, IN_PROGRESS);
        }

        void KilledUnit(Unit* victim)
        {
            if (victim && victim->GetTypeId() == TYPEID_PLAYER)
                Talk(6);
        }

        void JustDied(Unit* /*killer*/)
        {
            _JustDied();
            Talk(7);
            summons.DespawnAll();
            DespawnCreatures(NPC_STORMLING);
            CleanupPlayers();

            // Four Play: only when Al'Akir dies while Feedback is still on him (the credit used to be
            // handed out on EVERY kill)
            bool fourPlay = feedbackOnKill;

            if (instance)
            {
                if (fourPlay)
                    instance->DoUpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_BE_SPELL_TARGET, 95673);
                instance->SetData(DATA_ALAKIR_FLIGHT_PHASE, DONE);
                instance->SetData(DATA_ALAKIR_EVENT, DONE);
            }
        }

        void JustSummoned(Creature* summoned)
        {
            summons.Summon(summoned);
        }

        void SummonedCreatureDespawn(Creature* summoned)
        {
            summons.Despawn(summoned);
        }

        void DamageTaken(Unit* /*attacker*/, uint32& damage)
        {
            uint32 health = me->GetHealth();

            if (damage >= health)
                feedbackOnKill = me->HasAura(SPELL_FEEDBACK);

            float pctAfter = health > damage ? 100.0f * float(health - damage) / float(me->GetMaxHealth()) : 0.0f;

            if (pctAfter <= 80.0f && phase == PHASE_ICE_STORM)
                EnterPhaseStormling();

            if (pctAfter <= 25.0f && phase == PHASE_STORMLING)
                EnterPhaseWeather();
        }

        void EnterPhaseStormling()
        {
            phase = PHASE_STORMLING;
            Talk(3);
            me->CastSpell(me, SPELL_ACID_RAIN, true);
            events.CancelEvent(EVENT_ICE_STORM);
            events.CancelEvent(EVENT_WIND_BURST);
            events.CancelEvent(EVENT_LIGHTNING_STRIKE);
            events.ScheduleEvent(EVENT_STORMLING, TIMER_STORMLING);
        }

        void EnterPhaseWeather()
        {
            phase = PHASE_WEATHER;
            Talk(5);

            summons.DespawnAll();
            DespawnCreatures(NPC_STORMLING);
            DespawnCreatures(NPC_STORMLING_PRE_EFFECT);
            DespawnCreatures(NPC_SQUILL_LINE_1);
            DespawnCreatures(NPC_SQUILL_LINE_2);
            DespawnCreatures(NPC_SQUILL_1);
            DespawnCreatures(NPC_SQUILL_2);
            DespawnCreatures(NPC_ICE_STORM);
            DespawnCreatures(NPC_ICE_STORM_RAIN);

            me->InterruptNonMeleeSpells(false);
            castedElectrocute = false;
            me->RemoveAurasDueToSpell(SPELL_TOO_CLOSE_KNOCKBACK);
            me->RemoveAurasDueToSpell(SPELL_ACID_RAIN);
            me->CastSpell(me, SPELL_ACID_RAIN_REMOVE, true);

            events.CancelEvent(EVENT_MELEE_CHECK);
            events.CancelEvent(EVENT_STATIC_SHOCK);
            events.CancelEvent(EVENT_SQUALL_LINE);
            events.CancelEvent(EVENT_STORMLING);

            if (instance)
                instance->SetData(DATA_ALAKIR_FLIGHT_PHASE, IN_PROGRESS);

            me->CastSpell(me, SPELL_RELENTLESS_STORM_CHANNEL, true);
            if (Creature* ring = me->SummonCreature(NPC_RING_TRIGGER, CenterPoint.GetPositionX(), CenterPoint.GetPositionY(), 190.0f, 0.0f, TEMPSUMMON_MANUAL_DESPAWN))
                ring->CastSpell(ring, SPELL_RELENTLESS_STORM_RING, true);

            PlayersHover();

            events.ScheduleEvent(EVENT_LIGHTNING, TIMER_LIGHTNING);
            events.ScheduleEvent(EVENT_LIGHTNING_ROD, TIMER_LIGHTNING_ROD);
            events.ScheduleEvent(EVENT_WIND_BURST_INSTANT, TIMER_WIND_BURST);
            cloudStep = 0;                      // every attempt starts the height pattern at "high"
            events.ScheduleEvent(EVENT_LIGHTNING_CLOUDS, TIMER_LIGHTNING_CLOUDS_FIRST);
            events.ScheduleEvent(EVENT_CHECK_STORM, 1000);
        }

        void DespawnCreatures(uint32 entry)
        {
            std::list<Creature*> creatures;
            GetCreatureListWithEntryInGrid(creatures, me, entry, 200.0f);

            for (std::list<Creature*>::iterator iter = creatures.begin(); iter != creatures.end(); ++iter)
                (*iter)->DespawnOrUnsummon();
        }

        // ---- Phase 3 helpers --------------------------------------------------
        void PlayersHover()
        {
            Map::PlayerList const& playerList = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator i = playerList.begin(); i != playerList.end(); ++i)
            {
                Player* player = i->getSource();
                if (!player || !player->isAlive())
                    continue;

                player->CastSpell(player, SPELL_EYE_OF_THE_STORM, true);
                if (Creature* storm = me->SummonCreature(NPC_RELENTLESS_STORM_VEHICLE, player->GetPositionX(), player->GetPositionY(),
                    player->GetPositionZ(), player->GetOrientation(), TEMPSUMMON_MANUAL_DESPAWN))
                    player->EnterVehicle(storm);
            }
        }

        void PlayersGetFlyBuff()
        {
            Map::PlayerList const& playerList = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator i = playerList.begin(); i != playerList.end(); ++i)
                if (Player* player = i->getSource())
                    if (player->isAlive())
                        player->CastSpell(player, SPELL_EYE_OF_THE_STORM, true);
        }

        // Anybody who drifts outside the storm ring gets caught by a Relentless Storm
        // and carried back.
        void CatchStragglers()
        {
            Map::PlayerList const& playerList = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator i = playerList.begin(); i != playerList.end(); ++i)
            {
                Player* player = i->getSource();
                if (!player || !player->isAlive() || player->GetVehicle())
                    continue;

                if (player->IsInDist2d(CenterPoint.GetPositionX(), CenterPoint.GetPositionY(), float(STORM_RING_RADIUS)))
                    continue;

                float x, y;
                AlakirPointTowards(player, float(STORM_CATCH_RADIUS), x, y);
                if (Creature* storm = me->SummonCreature(NPC_RELENTLESS_STORM, x, y, player->GetPositionZ(), 0.0f, TEMPSUMMON_TIMED_DESPAWN, 6000))
                {
                    player->EnterVehicle(storm);
                }
            }
        }

        // One "layer" of lightning clouds: a centre cloud (which deals the damage) and
        // concentric rings of purely visual clouds around it.
        void SummonLightningClouds()
        {
            // Fixed height pattern (see CLOUD_HEIGHT_*): high -> slightly lower -> low -> slightly
            // higher -> repeat. Totally random heights could cover every altitude at once and leave
            // the raid without any safe layer.
            float base = CenterPoint.GetPositionZ();
            float posZ;
            switch (cloudStep % 4)
            {
                case 0:  posZ = base + CLOUD_HEIGHT_HIGH; break;
                case 1:  posZ = base + CLOUD_HEIGHT_HIGH - CLOUD_HEIGHT_STEP; break;
                case 2:  posZ = base + CLOUD_HEIGHT_LOW; break;
                default: posZ = base + CLOUD_HEIGHT_LOW + CLOUD_HEIGHT_STEP; break;
            }
            ++cloudStep;

            Creature* centre = me->SummonCreature(NPC_LIGHTNING_CLOUD_TRIGGER, CenterPoint.GetPositionX(), CenterPoint.GetPositionY(),
                posZ, 0.0f, TEMPSUMMON_TIMED_DESPAWN, LIGHTNING_CLOUD_LIFETIME);
            if (!centre)
                return;

            centre->AI()->SetData(0, DATA_CLOUDS_DEAL_DMG);

            int number = 8;
            float interval = (2 * float(M_PI)) / number;

            for (float distance = 30.0f; distance < 151.0f; distance += 30.0f)
            {
                for (int i = 1; i <= number; ++i)
                {
                    float x = CenterPoint.GetPositionX() + distance * cos(i * interval);
                    float y = CenterPoint.GetPositionY() + distance * sin(i * interval);
                    me->SummonCreature(NPC_LIGHTNING_CLOUD_TRIGGER, x, y, posZ, 0.0f, TEMPSUMMON_TIMED_DESPAWN, LIGHTNING_CLOUD_LIFETIME);
                }
                number += 4;
                interval = (2 * float(M_PI)) / number;
            }
        }

        // Stormling died -> Al'Akir gets Feedback
        void SetData(uint32 /*type*/, uint32 value)
        {
            if (value == DATA_ALAKIR_BUFF)
                me->AddAura(SPELL_FEEDBACK, me);      // stacks / refreshes like the real spell
        }

        bool AnyCasterInMeleeRange() const
        {
            Map::PlayerList const& playerList = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator i = playerList.begin(); i != playerList.end(); ++i)
                if (Player* player = i->getSource())
                    if (player->isAlive() && me->IsWithinMeleeRange(player) && player->IsNonMeleeSpellCasted(false))
                        return true;
            return false;
        }

        bool AnyPlayerInMeleeRange() const
        {
            Map::PlayerList const& playerList = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator i = playerList.begin(); i != playerList.end(); ++i)
                if (Player* player = i->getSource())
                    if (player->isAlive() && me->IsWithinMeleeRange(player))
                        return true;
            return false;
        }

        void UpdateAI(uint32 const diff)
        {
            if (!UpdateVictim())
                return;

            events.Update(diff);

            // stop channelling Electrocute the moment somebody walks into melee range
            if (castedElectrocute)
            {
                if (rangeCheckTimer <= diff)
                {
                    if (AnyPlayerInMeleeRange())
                    {
                        me->InterruptSpell(CURRENT_CHANNELED_SPELL);
                        castedElectrocute = false;
                    }
                    rangeCheckTimer = TIMER_MELEE_CHECK;
                }
                else rangeCheckTimer -= diff;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            while (uint32 eventId = events.ExecuteEvent())
            {
                if (eventId == EVENT_BERSERK)
                {
                    Talk(8);
                    me->CastSpell(me, SPELL_BERSERK, true);
                    continue;
                }

                switch (phase)
                {
                    case PHASE_ICE_STORM:
                        ExecutePhaseOne(eventId);
                        break;
                    case PHASE_STORMLING:
                        ExecutePhaseTwo(eventId);
                        break;
                    case PHASE_WEATHER:
                        ExecutePhaseThree(eventId);
                        break;
                    default:
                        break;
                }

                if (me->HasUnitState(UNIT_STATE_CASTING))
                    break;
            }

            if (phase != PHASE_WEATHER)
                DoMeleeAttackIfReady();
        }

        // events shared by phase 1 and 2
        void ExecuteCommon(uint32 eventId)
        {
            switch (eventId)
            {
                case EVENT_MELEE_CHECK:
                    if (!AnyPlayerInMeleeRange())
                    {
                        if (Unit* victim = me->GetVictim())
                        {
                            castedElectrocute = true;
                            rangeCheckTimer = TIMER_MELEE_CHECK;
                            DoCast(victim, SPELL_ELECTROCUTE);
                        }
                    }
                    events.ScheduleEvent(EVENT_MELEE_CHECK, TIMER_MELEE_CHECK);
                    break;

                case EVENT_STATIC_SHOCK:
                    // Wowhead: Static Shock interrupts any attempt at casting in melee range
                    // (and hits everybody within 45 yards). It is not cast on a timer.
                    if (AnyCasterInMeleeRange())
                    {
                        me->CastSpell(me, SPELL_STATIC_SHOCK, true);
                        events.ScheduleEvent(EVENT_STATIC_SHOCK, TIMER_STATIC_SHOCK_COOLDOWN);
                    }
                    else
                        events.ScheduleEvent(EVENT_STATIC_SHOCK, TIMER_STATIC_SHOCK_CHECK);
                    break;

                case EVENT_SQUALL_LINE:
                {
                    // Wowhead: the Squall Line alternates between clockwise and counter-clockwise.
                    // LINE_1 turns clockwise, LINE_2 counter-clockwise (see npc_squall_line).
                    if (TotfwIsHeroic(me->GetMap()))
                    {
                        // Heroic: two walls at once, one turning each way
                        me->SummonCreature(NPC_SQUILL_LINE_1, SquallLinePos[1], TEMPSUMMON_TIMED_DESPAWN, SQUALL_LINE_LIFETIME);
                        me->SummonCreature(NPC_SQUILL_LINE_2, SquallLinePos[0], TEMPSUMMON_TIMED_DESPAWN, SQUALL_LINE_LIFETIME);
                    }
                    else
                    {
                        squallClockwise = !squallClockwise;
                        if (squallClockwise)
                            me->SummonCreature(NPC_SQUILL_LINE_1, SquallLinePos[1], TEMPSUMMON_TIMED_DESPAWN, SQUALL_LINE_LIFETIME);
                        else
                            me->SummonCreature(NPC_SQUILL_LINE_2, SquallLinePos[0], TEMPSUMMON_TIMED_DESPAWN, SQUALL_LINE_LIFETIME);
                    }
                    events.ScheduleEvent(EVENT_SQUALL_LINE, TIMER_SQUALL_LINE);
                    break;
                }
            }
        }

        void ExecutePhaseOne(uint32 eventId)
        {
            ExecuteCommon(eventId);

            switch (eventId)
            {
                case EVENT_WIND_BURST:
                    Talk(1);
                    me->CastSpell(me, SPELL_WIND_BURST, false);
                    events.ScheduleEvent(EVENT_WIND_BURST, TIMER_WIND_BURST);
                    break;

                case EVENT_ICE_STORM:
                    if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 24.0f, true))
                        me->SummonCreature(NPC_ICE_STORM_RAIN, target->GetPositionX(), target->GetPositionY(), CenterPoint.GetPositionZ(),
                            target->GetOrientation(), TEMPSUMMON_TIMED_DESPAWN, 15000);
                    events.ScheduleEvent(EVENT_ICE_STORM, TIMER_ICE_STORM_REPEAT);
                    break;

                case EVENT_LIGHTNING_STRIKE:
                    // 88214: cone (24) towards a random enemy; spell_lightning_strike_chain adds the
                    // "chains to all other enemies hit" damage.
                    if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 80.0f, true))
                    {
                        me->SetOrientation(me->GetAngle(target));
                        me->SetFacingToObject(target);
                        me->CastSpell(target, SPELL_LIGHTNING_STRIKE_PLAYERS, true);
                    }
                    events.ScheduleEvent(EVENT_LIGHTNING_STRIKE, TIMER_LIGHTNING_STRIKE);
                    break;
            }
        }

        void ExecutePhaseTwo(uint32 eventId)
        {
            ExecuteCommon(eventId);

            if (eventId == EVENT_STORMLING)
            {
                Talk(4);
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 25.0f, true))
                    me->SummonCreature(NPC_STORMLING_PRE_EFFECT, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(),
                        0.0f, TEMPSUMMON_MANUAL_DESPAWN);
                events.ScheduleEvent(EVENT_STORMLING, TIMER_STORMLING);
            }
        }

        void ExecutePhaseThree(uint32 eventId)
        {
            switch (eventId)
            {
                case EVENT_LIGHTNING:
                    if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 200.0f, true))
                        me->CastSpell(target, SPELL_LIGHTNING, false);
                    events.ScheduleEvent(EVENT_LIGHTNING, TIMER_LIGHTNING);
                    break;

                case EVENT_LIGHTNING_ROD:
                    if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 200.0f, true))
                        target->CastSpell(target, SPELL_LIGHTNING_ROD, true);
                    events.ScheduleEvent(EVENT_LIGHTNING_ROD, TIMER_LIGHTNING_ROD);
                    break;

                case EVENT_WIND_BURST_INSTANT:
                    Talk(1);
                    me->CastSpell(me, SPELL_WIND_BURST_INSTANT, true);
                    events.ScheduleEvent(EVENT_WIND_BURST_INSTANT, TIMER_WIND_BURST);
                    events.ScheduleEvent(EVENT_EYE_OF_THE_STORM_REFRESH, 1000);
                    break;

                case EVENT_EYE_OF_THE_STORM_REFRESH:
                    PlayersGetFlyBuff();
                    break;

                case EVENT_LIGHTNING_CLOUDS:
                    SummonLightningClouds();
                    events.ScheduleEvent(EVENT_LIGHTNING_CLOUDS, TIMER_LIGHTNING_CLOUDS);
                    break;

                case EVENT_CHECK_STORM:
                    CatchStragglers();
                    events.ScheduleEvent(EVENT_CHECK_STORM, 1000);
                    break;
            }
        }
    };
};

// ---------------------------------------------------------------------------
//  Squall Line (vehicle with 8 tornado passengers, two of them removed = the gap)
// ---------------------------------------------------------------------------
class npc_squall_line : public CreatureScript
{
public:
    npc_squall_line() : CreatureScript("npc_squall_line") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_squall_lineAI(creature);
    }

    struct npc_squall_lineAI : public ScriptedAI
    {
        npc_squall_lineAI(Creature* creature) : ScriptedAI(creature), stepTimer(SQUALL_LINE_STEP), elapsed(0), direction(1.0f), radius(0.0f)
        {
            AlakirMakeUntouchable(me);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_INTERRUPT, false);
        }

        uint32 stepTimer;
        uint32 elapsed;
        float direction;     // +1 = counter-clockwise, -1 = clockwise
        float radius;

        void Reset() { }

        void KillPassenger(int8 seat)
        {
            if (Unit* passenger = me->GetVehicleKit()->GetPassenger(seat))
                if (Creature* tornado = passenger->ToCreature())
                    tornado->DespawnOrUnsummon();
        }

        void IsSummonedBy(Unit* /*summoner*/)
        {
            if (!me->GetVehicleKit())
                return;

            uint32 tornadoEntry = (me->GetEntry() == NPC_SQUILL_LINE_2) ? NPC_SQUILL_2 : NPC_SQUILL_1;

            // Wowhead: the Squall Line alternates between clockwise and counter-clockwise.
            // The boss alternates LINE_1 / LINE_2, so the entry decides the direction.
            direction = (me->GetEntry() == NPC_SQUILL_LINE_2) ? 1.0f : -1.0f;

            for (int8 i = 0; i < 8; ++i)
                if (Creature* tornado = me->SummonCreature(tornadoEntry, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(),
                    me->GetOrientation(), TEMPSUMMON_TIMED_DESPAWN, SQUALL_LINE_LIFETIME))
                    tornado->EnterVehicle(me, i);

            // The gap is two neighbouring seats; the second seat index depends on the line
            // layout (kept from the previous, working seat mapping).
            uint8 hole = urand(0, 7);
            uint8 holeWall = hole;

            if (hole == 7 && tornadoEntry == NPC_SQUILL_1)
                holeWall = 6;
            else if (hole == 7 && tornadoEntry == NPC_SQUILL_2)
                holeWall = 5;
            else if (hole == 6 && tornadoEntry == NPC_SQUILL_1)
                holeWall = 7;
            else if (hole == 6 && tornadoEntry == NPC_SQUILL_2)
                holeWall = 4;
            else if (hole == 5)
                holeWall = 3;
            else
                holeWall = hole + 2;

            KillPassenger(hole);
            if (holeWall != hole)
                KillPassenger(holeWall);

            // Wowhead: the wall travels around the platform and completes ONE full circle in 30 s.
            // Speed = circumference / 30 s. Creature base speed is 7 yd/s per 1.0 rate.
            radius = me->GetDistance2d(CenterPoint.GetPositionX(), CenterPoint.GetPositionY());
            float speedRate = (2.0f * float(M_PI) * radius / (SQUALL_LINE_ROTATION_TIME / 1000.0f)) / 7.0f;

            me->SetSpeed(MOVE_WALK, speedRate, true);
            me->SetSpeed(MOVE_RUN, speedRate, true);
            me->SetSpeed(MOVE_FLIGHT, speedRate, true);
        }

        void UpdateAI(uint32 const diff)
        {
            elapsed += diff;
            if (elapsed >= SQUALL_LINE_ROTATION_TIME)
            {
                me->DespawnOrUnsummon();
                return;
            }

            if (stepTimer > diff)
            {
                stepTimer -= diff;
                return;
            }
            stepTimer = SQUALL_LINE_STEP;

            // next point on the circle, one step (1 s worth of the 360 degrees) further
            float stepAngle = 2.0f * float(M_PI) * (SQUALL_LINE_STEP / float(SQUALL_LINE_ROTATION_TIME));
            float x, y;
            AlakirCirclePoint(me, radius, direction * stepAngle, x, y);
            me->GetMotionMaster()->MovePoint(1, x, y, me->GetPositionZ());
        }
    };
};

// Tornado that catches players that touch it
class npc_wind_funnel : public CreatureScript
{
public:
    npc_wind_funnel() : CreatureScript("npc_wind_funnel") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_wind_funnelAI(creature);
    }

    struct npc_wind_funnelAI : public ScriptedAI
    {
        npc_wind_funnelAI(Creature* creature) : ScriptedAI(creature), carryingPlayer(false), checkTimer(500)
        {
            me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, true);
        }

        bool carryingPlayer;
        uint32 checkTimer;

        void Reset()
        {
            carryingPlayer = false;
            checkTimer = 500;
        }

        void PassengerBoarded(Unit* /*who*/, int8 /*seatId*/, bool apply)
        {
            carryingPlayer = apply;
        }

        void UpdateAI(uint32 const diff)
        {
            if (checkTimer > diff)
            {
                checkTimer -= diff;
                return;
            }
            checkTimer = 500;

            // a tornado that already carries somebody does not catch a second player
            if (carryingPlayer)
                return;

            if (Player* player = me->FindNearestPlayer(2.0f, true))
                if (!player->HasAura(SPELL_SQUALL_LINE))
                    player->CastSpell(me, SPELL_SQUALL_LINE, true);
        }
    };
};

// ---------------------------------------------------------------------------
//  Ice Storm
// ---------------------------------------------------------------------------
// Persistent ice zone (damage comes from the aura on the template_addon)
class npc_ice_storm : public CreatureScript
{
public:
    npc_ice_storm() : CreatureScript("npc_ice_storm") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_ice_stormAI(creature);
    }

    struct npc_ice_stormAI : public ScriptedAI
    {
        npc_ice_stormAI(Creature* creature) : ScriptedAI(creature)
        {
            AlakirMakeUntouchable(me);
        }

        void Reset()
        {
            me->DespawnOrUnsummon(ICE_STORM_TRAIL_LIFETIME);
            if (!me->HasAura(SPELL_ICE_STORM_ZONE))
                me->CastSpell(me, SPELL_ICE_STORM_ZONE, true);
        }
        void UpdateAI(uint32 const /*diff*/) { }
    };
};

// The "rain cloud": circles around the arena and leaves ice storm zones behind it
class npc_ice_storm_rain : public CreatureScript
{
public:
    npc_ice_storm_rain() : CreatureScript("npc_ice_storm_rain") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_ice_storm_rainAI(creature);
    }

    struct npc_ice_storm_rainAI : public ScriptedAI
    {
        npc_ice_storm_rainAI(Creature* creature) : ScriptedAI(creature), direction(1.0f), radius(0.0f),
            moveTimer(1), visualTimer(1500), zoneTimer(1500)
        {
            AlakirMakeUntouchable(me);
        }

        float direction;
        float radius;
        uint32 moveTimer;
        uint32 visualTimer;
        uint32 zoneTimer;

        void Reset()
        {
            moveTimer = 1;
            visualTimer = 1500;
            zoneTimer = 1500;
            radius = me->GetDistance2d(CenterPoint.GetPositionX(), CenterPoint.GetPositionY());
            direction = urand(0, 1) ? 1.0f : -1.0f;
            me->CastSpell(me, SPELL_ICE_STORM_VISUAL, true);           // once: every cast creates a new dynamic object
            if (!me->HasAura(SPELL_ICE_STORM_ZONE))
                me->CastSpell(me, SPELL_ICE_STORM_ZONE, true);
        }

        void UpdateAI(uint32 const diff)
        {
            if (moveTimer <= diff)
            {
                float x, y;
                AlakirCirclePoint(me, radius, direction * 1.0f, x, y);
                me->GetMotionMaster()->Clear(true);
                me->GetMotionMaster()->MovePoint(0, x, y, me->GetPositionZ());
                moveTimer = 3000;
            }
            else moveTimer -= diff;

            if (zoneTimer <= diff)
            {
                me->SummonCreature(NPC_ICE_STORM, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), 0.0f, TEMPSUMMON_TIMED_DESPAWN, ICE_STORM_TRAIL_LIFETIME);
                zoneTimer = 1500;
            }
            else zoneTimer -= diff;
        }
    };
};

// ---------------------------------------------------------------------------
//  Stormlings (Phase 2)
// ---------------------------------------------------------------------------
class npc_stormling_pre_effect : public CreatureScript
{
public:
    npc_stormling_pre_effect() : CreatureScript("npc_stormling_pre_effect") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_stormling_pre_effectAI(creature);
    }

    struct npc_stormling_pre_effectAI : public ScriptedAI
    {
        npc_stormling_pre_effectAI(Creature* creature) : ScriptedAI(creature), summonTimer(5000)
        {
            AlakirMakeUntouchable(me);
        }

        uint32 summonTimer;

        void Reset()
        {
            summonTimer = 5000;
            me->CastSpell(me, SPELL_STORMLING_PRE_AURA, true);
        }

        void UpdateAI(uint32 const diff)
        {
            if (summonTimer <= diff)
            {
                me->SummonCreature(NPC_STORMLING, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), 0.0f, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10000);
                me->DespawnOrUnsummon();
                summonTimer = 0xFFFFFF;
            }
            else summonTimer -= diff;
        }
    };
};

class npc_stormling : public CreatureScript
{
public:
    npc_stormling() : CreatureScript("npc_stormling") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_stormlingAI(creature);
    }

    struct npc_stormlingAI : public ScriptedAI
    {
        npc_stormlingAI(Creature* creature) : ScriptedAI(creature)
        {
            instance = me->GetInstanceScript();
        }

        InstanceScript* instance;

        void Reset()
        {
            me->CastSpell(me, SPELL_STORMLING_AURA, true);
            me->CastSpell(me, SPELL_STORMLING_AURA_VISUAL, true);
        }

        void IsSummonedBy(Unit* /*summoner*/)
        {
            DoZoneInCombat();
        }

        void JustDied(Unit* /*killer*/)
        {
            if (!instance)
                return;

            if (Creature* boss = me->GetCreature(*me, instance->GetData64(DATA_ALAKIR)))
                if (boss->isAlive())
                    boss->AI()->SetData(0, DATA_ALAKIR_BUFF);
        }

        void UpdateAI(uint32 const /*diff*/)
        {
            if (!UpdateVictim())
                return;

            DoMeleeAttackIfReady();
        }
    };
};

// ---------------------------------------------------------------------------
//  Wind Burst -> players are thrown out, a trigger remembers where to bring them back
// ---------------------------------------------------------------------------
class npc_wind_burst_trigger : public CreatureScript
{
public:
    npc_wind_burst_trigger() : CreatureScript("npc_wind_burst_trigger") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_wind_burst_triggerAI(creature);
    }

    struct npc_wind_burst_triggerAI : public ScriptedAI
    {
        npc_wind_burst_triggerAI(Creature* creature) : ScriptedAI(creature), playerGUID(0), playerReturnTimer(13000)
        {
            me->SetReactState(REACT_PASSIVE);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED);
            me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, true);
        }

        uint64 playerGUID;
        uint32 playerReturnTimer;

        void Reset()
        {
            playerGUID = 0;
            playerReturnTimer = 13000;
        }

        void IsSummonedBy(Unit* summoner)
        {
            if (summoner && summoner->GetTypeId() == TYPEID_PLAYER)
                playerGUID = summoner->GetGUID();
        }

        void UpdateAI(uint32 const diff)
        {
            if (playerReturnTimer > diff)
            {
                playerReturnTimer -= diff;
                return;
            }

            if (Player* player = me->GetPlayer(*me, playerGUID))
            {
                if (player->isAlive() && player->HasAura(SPELL_RELENTLESS_STORM_VISUAL))
                {
                    player->RemoveAurasDueToSpell(SPELL_RELENTLESS_STORM_VISUAL);
                    player->GetMotionMaster()->Clear();
                    player->GetMotionMaster()->MoveJump(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), 20.0f, 6.0f);
                }
            }
            me->DespawnOrUnsummon();
            playerReturnTimer = 0xFFFFFF;
        }
    };
};

// ---------------------------------------------------------------------------
//  Relentless Storm vehicles (Phase 3)
// ---------------------------------------------------------------------------
// Initial vehicle: carries a player outwards and up when phase 3 starts
class npc_relentless_storm_initial_vehicle : public CreatureScript
{
public:
    npc_relentless_storm_initial_vehicle() : CreatureScript("npc_relentless_storm_initial_vehicle") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_relentless_storm_initial_vehicleAI(creature);
    }

    struct npc_relentless_storm_initial_vehicleAI : public ScriptedAI
    {
        npc_relentless_storm_initial_vehicleAI(Creature* creature) : ScriptedAI(creature)
        {
            instance = me->GetInstanceScript();
            me->SetReactState(REACT_PASSIVE);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
            me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, true);
        }

        InstanceScript* instance;

        void MovementInform(uint32 type, uint32 id)
        {
            if (type == POINT_MOTION_TYPE && id == 1)
                me->DespawnOrUnsummon();
        }

        void Reset()
        {
            me->SetSpeed(MOVE_WALK, 7.0f, true);
            me->SetSpeed(MOVE_RUN, 7.0f, true);
            me->SetSpeed(MOVE_FLIGHT, 7.0f, true);

            if (!instance)
                return;

            if (Creature* boss = me->GetCreature(*me, instance->GetData64(DATA_ALAKIR)))
                me->GetMotionMaster()->MovePoint(1,
                    me->GetPositionX() + (me->GetPositionX() - boss->GetPositionX()),
                    me->GetPositionY() + (me->GetPositionY() - boss->GetPositionY()),
                    me->GetPositionZ() + 80.0f);
        }
    };
};

// Ring storm: carries a straggler around the ring and releases him inside it
class npc_relentless_storm : public CreatureScript
{
public:
    npc_relentless_storm() : CreatureScript("npc_relentless_storm") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_relentless_stormAI(creature);
    }

    struct npc_relentless_stormAI : public ScriptedAI
    {
        npc_relentless_stormAI(Creature* creature) : ScriptedAI(creature), direction(1.0f), radius(0.0f), moveTimer(1)
        {
            me->SetReactState(REACT_PASSIVE);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
            me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, true);
        }

        float direction;
        float radius;
        uint32 moveTimer;

        void Reset()
        {
            me->SetSpeed(MOVE_WALK, 5.0f, true);
            me->SetSpeed(MOVE_RUN, 5.0f, true);
            me->SetSpeed(MOVE_FLIGHT, 5.0f, true);

            moveTimer = 1;
            radius = me->GetDistance2d(CenterPoint.GetPositionX(), CenterPoint.GetPositionY());
            direction = urand(0, 1) ? 1.0f : -1.0f;
        }

        void UpdateAI(uint32 const diff)
        {
            if (moveTimer <= diff)
            {
                float x, y;
                AlakirCirclePoint(me, radius, direction * 1.0f, x, y);
                me->GetMotionMaster()->Clear(true);
                me->GetMotionMaster()->MovePoint(0, x, y, me->GetPositionZ());
                moveTimer = 1000;
            }
            else moveTimer -= diff;
        }
    };
};

// ---------------------------------------------------------------------------
//  Lightning Clouds (Phase 3)
// ---------------------------------------------------------------------------
class npc_lightning_coulds : public CreatureScript   // (sic) script name kept for DB compatibility
{
public:
    npc_lightning_coulds() : CreatureScript("npc_lightning_coulds") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_lightning_couldsAI(creature);
    }

    struct npc_lightning_couldsAI : public ScriptedAI
    {
        npc_lightning_couldsAI(Creature* creature) : ScriptedAI(creature), lightningVisual(3000),
            readyDealDamageTimer(LIGHTNING_CLOUD_ARM_TIME), readyDealDamage(false)
        {
            AlakirMakeUntouchable(me, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_INTERRUPT, false);
        }

        uint32 lightningVisual;
        uint32 readyDealDamageTimer;
        bool readyDealDamage;

        void Reset()
        {
            me->SetSpeed(MOVE_WALK, 0.2f, true);
            me->SetSpeed(MOVE_RUN, 0.2f, true);
            lightningVisual = 3000;
            readyDealDamage = false;
            readyDealDamageTimer = LIGHTNING_CLOUD_ARM_TIME;
        }

        void SetData(uint32 /*type*/, uint32 value)
        {
            if (value == DATA_CLOUDS_DEAL_DMG)
                readyDealDamage = true;
        }

        void UpdateAI(uint32 const diff)
        {
            if (lightningVisual <= diff)
            {
                lightningVisual = urand(1000, 6000);
            }
            else lightningVisual -= diff;

            if (readyDealDamage)
            {
                if (readyDealDamageTimer <= diff)
                {
                    readyDealDamage = false;
                    me->CastSpell(me, SPELL_LIGHTNING_CLOUDS_DMG, true);
                }
                else readyDealDamageTimer -= diff;
            }
        }
    };
};

// ---------------------------------------------------------------------------
//  Spell scripts
// ---------------------------------------------------------------------------

// Electrocute 88427: damage ramps up the longer the channel lasts
class spell_electrocute : public SpellScriptLoader
{
public:
    spell_electrocute() : SpellScriptLoader("spell_electrocute") { }

    class spell_electrocute_AuraScript : public AuraScript
    {
        PrepareAuraScript(spell_electrocute_AuraScript)

        void OnUpdate(AuraEffect* aurEff)
        {
            uint32 dmg = urand(103950, 106050);
            // the original divisor hits 0 after 22 ticks -> division by zero = server crash
            int32 divisor = 11 - int32(aurEff->GetTickNumber() / 2);
            if (divisor < 1)
                divisor = 1;
            aurEff->SetAmount(dmg / uint32(divisor));
        }

        void Register()
        {
            OnEffectUpdatePeriodic += AuraEffectUpdatePeriodicFn(spell_electrocute_AuraScript::OnUpdate, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
        }
    };

    AuraScript* GetAuraScript() const
    {
        return new spell_electrocute_AuraScript();
    }
};

// Wind Burst 87770: every player hit remembers where he has to be put back
class spell_wind_burst : public SpellScriptLoader
{
public:
    spell_wind_burst() : SpellScriptLoader("spell_wind_burst") { }

    class spell_wind_burst_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_wind_burst_SpellScript);

        void SummonTriggerOnHit(SpellEffIndex /*effIndex*/)
        {
            Player* player = GetHitPlayer();
            if (!player)
                return;

            player->SummonCreature(NPC_WIND_BURST_TRIGGER, player->GetPositionX(), player->GetPositionY(), player->GetPositionZ(),
                0.0f, TEMPSUMMON_MANUAL_DESPAWN);
        }

        void Register()
        {
            OnEffectHitTarget += SpellEffectFn(spell_wind_burst_SpellScript::SummonTriggerOnHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        }
    };

    SpellScript* GetSpellScript() const
    {
        return new spell_wind_burst_SpellScript();
    }
};

// Lightning Clouds damage: only players at the same height as the cloud layer are hit
class AlakirCloudHeightCheck
{
    public:
        explicit AlakirCloudHeightCheck(Unit* caster) : _caster(caster) { }

        bool operator()(WorldObject* target) const
        {
            if (target->GetTypeId() != TYPEID_PLAYER)
                return false;

            float z = target->GetPositionZ();
            return !(_caster->GetPositionZ() - 10.0f < z && z < _caster->GetPositionZ() + 10.0f);
        }

    private:
        Unit* _caster;
};

class spell_lightning_clouds_damage : public SpellScriptLoader
{
    public:
        spell_lightning_clouds_damage() : SpellScriptLoader("spell_lightning_clouds_damage") { }

        class spell_lightning_clouds_damage_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_lightning_clouds_damage_SpellScript);

            void FilterTargets(std::list<WorldObject*>& unitList)
            {
                unitList.remove_if(AlakirCloudHeightCheck(GetCaster()));
            }

            void Register()
            {
                OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_lightning_clouds_damage_SpellScript::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
            }
        };

        SpellScript* GetSpellScript() const
        {
            return new spell_lightning_clouds_damage_SpellScript();
        }
};

// Lightning Strike (88214): "chains off all enemies affected causing 95764 to all other enemies
// affected". 95764 is exactly half of the main hit (SpellEffect.dbc: 18999 vs 9499), so every player
// in the cone takes the main hit + half of it for every OTHER player in the cone. Done by changing the
// hit damage - the old version re-cast spells from a spell script and recursed until the stack blew up.
class spell_lightning_strike_chain : public SpellScriptLoader
{
    public:
        spell_lightning_strike_chain() : SpellScriptLoader("spell_lightning_strike_chain") { }

        class spell_lightning_strike_chain_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_lightning_strike_chain_SpellScript);

            bool Load()
            {
                targetCount = 1;
                return true;
            }

            void FilterTargets(std::list<WorldObject*>& unitList)
            {
                targetCount = std::max<uint32>(1, uint32(unitList.size()));
            }

            void CalcDamage()
            {
                Unit* target = GetHitUnit();
                if (!target || target->GetTypeId() != TYPEID_PLAYER || targetCount < 2)
                    return;

                int32 damage = GetHitDamage();
                SetHitDamage(damage + (damage / 2) * int32(targetCount - 1));
            }

            void Register()
            {
                OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_lightning_strike_chain_SpellScript::FilterTargets, EFFECT_0, TARGET_UNIT_CONE_ENEMY_24);
                OnHit += SpellHitFn(spell_lightning_strike_chain_SpellScript::CalcDamage);
            }

        protected:
            uint32 targetCount;
        };

        SpellScript* GetSpellScript() const
        {
            return new spell_lightning_strike_chain_SpellScript();
        }
};

// ---------------------------------------------------------------------------
//  Area trigger: players leaving the storm ring in phase 3 are caught
// ---------------------------------------------------------------------------
class AreaTrigger_at_reletness_storm : public AreaTriggerScript
{
    public:
        AreaTrigger_at_reletness_storm() : AreaTriggerScript("at_reletness_storm") { }

        bool OnTrigger(Player* player, AreaTriggerEntry const* /*trigger*/)
        {
            InstanceScript* instance = player->GetInstanceScript();
            if (!instance || !player->isAlive() || player->GetVehicle())
                return true;

            if (instance->GetData(DATA_ALAKIR_FLIGHT_PHASE) != IN_PROGRESS)
                return true;

            float x, y;
            AlakirPointTowards(player, float(STORM_CATCH_RADIUS), x, y);

            if (Creature* storm = player->SummonCreature(NPC_RELENTLESS_STORM, x, y, player->GetPositionZ(), 0.0f, TEMPSUMMON_TIMED_DESPAWN, 6000))
            {
                player->EnterVehicle(storm);
            }
            return true;
        }
};

void AddSC_boss_alakir()
{
    new boss_alakir();
    new npc_squall_line();
    new npc_wind_funnel();
    new npc_ice_storm();
    new npc_ice_storm_rain();
    new npc_stormling_pre_effect();
    new npc_stormling();
    new spell_electrocute();
    new spell_wind_burst();
    new npc_wind_burst_trigger();
    new npc_relentless_storm_initial_vehicle();
    new npc_lightning_coulds();
    new npc_relentless_storm();
    new spell_lightning_clouds_damage();
    new spell_lightning_strike_chain();
    new AreaTrigger_at_reletness_storm();
}
