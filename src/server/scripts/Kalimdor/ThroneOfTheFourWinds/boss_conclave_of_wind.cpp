/*
 * Conclave of Wind - Anshal / Nezir / Rohash  (Throne of the Four Winds, 4.3.4)
 *
 * Tuned against the Wowhead Cataclysm Classic guide:
 *   https://www.wowhead.com/cata/guide/raids/throne-of-the-four-winds/conclave-of-wind-strategy
 *
 *   - Energy 0..100 (as in the design document), +1 every 0.9 s for ALL three lords, so
 *     they reach 100 together every 90 s (1.5 min). Each lord then teleports to the centre
 *     of his platform and channels his ultimate for 15 s (Zephyr / Sleet Storm / Hurricane);
 *     during the ultimate the bar drains 1 point every 150 ms, i.e. empty after exactly 15 s.
 *   - Gather Strength: a Wind Lord can't die on his own. At lethal damage he drops
 *     to 1 HP, becomes untargetable and channels Gather Strength. If the other lords
 *     are not brought down within 60 s he returns at full health. When all three are
 *     gathering at once the instance kills all three (shared loot / credit).
 *   - "Winds" debuff (Withering / Chilling / Deafening) is applied to a lord while
 *     no player is in range of him.
 *
 *   Anshal : Soothing Breeze 15 s after the pull, then every 30 s. Nurture (5 Ravenous
 *            Creepers on top of him) 30 s after the pull and 30 s after every ultimate.
 *   Nezir  : Wind Chill every 10 s, Permafrost on the tank every 10 s, Ice Patch every 15 s.
 *   Rohash : no aggro / no melee. Slicing Gale every 3-5 s. 3 Tornados that stay for the
 *            whole fight. Wind Blast 30 s after the pull, then every 60 s, rotating for
 *            6 s. Heroic: Storm Shield 30 s after the pull and 30 s after every ultimate.
 *
 * All helper creatures keep their ORIGINAL entries (see throne_of_the_four_winds.h).
 *
 * Values marked [VERIFY] come from the Wowhead spell/NPC pages and should be checked
 * against your Spell.dbc after the first test pull.
 */

#include "ScriptPCH.h"
#include "SpellScript.h"
#include "SpellAuraEffects.h"
#include "throne_of_the_four_winds.h"

enum ConclaveSpells
{
    // Anshal
    // 86205 is the BOSS spell: FORCE_CAST on an ally -> 86204 SUMMONS another Soothing Breeze npc.
    // Casting it from the breeze npc itself summoned an endless chain of breezes = stack overflow = crash.
    // The npc only carries the three auras below (SpellEffect.dbc):
    SPELL_SOOTHING_BREEZE_HEAL      = 86206,   // periodic 95218: heals allies in the area
    SPELL_SOOTHING_BREEZE_SILENCE   = 86207,   // periodic 95217: silences + pacifies enemies in the area
    SPELL_SOOTHING_BREEZE_VISUAL    = 86208,
    SPELL_ZEPHYR_ULTIMATE           = 84638,
    SPELL_WITHERING_WIND            = 85576,
    SPELL_TOXIC_SPORE               = 86281,

    // Nezir
    SPELL_ICE_PATCH_VISUAL          = 86107,
    SPELL_ICE_PATCH_AURA            = 86111,
    SPELL_PERMAFROST                = 86082,
    SPELL_WIND_CHILL                = 84645,
    SPELL_CHILLING_WINDS            = 85578,
    SPELL_SLEET_STORM_ULTIMATE      = 84644,

    // Rohash
    SPELL_SLICING_GALE              = 86182,
    // 86193 / 85480 use TARGET_UNIT_NEARBY_ENTRY (needs a `conditions` row) -> not cast any more.
    // 85483 is the real hit: cone knock back + nature damage, fired every 500 ms by the aura 85480.
    SPELL_WIND_BLAST_HIT            = 85483,
    SPELL_HURRICANE_ULTIMATE        = 84643,
    SPELL_STORM_SHIELD              = 93059,   // verified on Wowhead: absorb 150k (10) / 450k (25), ticks every 1 s
    SPELL_TORNADO_DMG               = 86134,
    SPELL_DEAFING_WINDS             = 85573,

    // Shared
    SPELL_GATHER_STORMS             = 86307,
};

enum ConclaveEvents
{
    // Anshal
    EVENT_SOOTHING_BREEZE = 1,
    EVENT_NURTURE,
    EVENT_NURTURE_SPAWN,

    // Nezir
    EVENT_ICE_PATCH,
    EVENT_PERMAFROST,
    EVENT_WIND_CHILL,

    // Rohash
    EVENT_SLICING_GALE,
    EVENT_WIND_BLAST,
    EVENT_WIND_BLAST_END,
    EVENT_TORNADO,
    EVENT_STORM_SHIELD,
};

enum ConclaveMisc
{
    ENERGY_MAX                  = 100,
    ENERGY_DRAIN_PER_TICK       = 1,       // 100 x 150 ms = 15 s ultimate
    ENERGY_TICK                 = 900,     // 100 x 900 ms = 90 s to fill the bar
    ULTIMATE_DRAIN_TICK         = 150,

    RANGE_CHECK_TIMER           = 5000,
    RANGE_CHECK_DISTANCE        = 90,

    GATHER_STRENGTH_WINDOW      = 60000,   // ms until a gathering lord returns at full health

    SOOTHING_BREEZE_FIRST       = 15000,
    SOOTHING_BREEZE_REPEAT      = 30000,
    SOOTHING_BREEZE_LIFETIME    = 30000,
    NURTURE_FIRST               = 30000,
    NURTURE_AFTER_ULTIMATE      = 30000,
    NURTURE_CREEPER_COUNT       = 5,        // Nurture: one Ravenous Creeper per second for 5 s
    NURTURE_SPAWN_INTERVAL      = 1000,
    WIND_BLAST_HIT_INTERVAL     = 500,
    WINDS_ZONE_TICK             = 1000,
    WINDS_ZONE_DAMAGE           = 500,      // bp of the periodic dummy of 85573 / 85576 / 85578, +500 per tick

    ICE_PATCH_INTERVAL          = 15000,
    ICE_PATCH_LIFETIME          = 30000,
    PERMAFROST_INTERVAL         = 10000,
    WIND_CHILL_INTERVAL         = 10000,

    TORNADO_COUNT               = 3,

    SLICING_GALE_MIN            = 3000,
    SLICING_GALE_MAX            = 5000,
    WIND_BLAST_FIRST            = 30000,
    WIND_BLAST_COOLDOWN         = 60000,
    WIND_BLAST_DURATION         = 6000,
    WIND_BLAST_STEP_TIMER       = 100,
    STORM_SHIELD_DELAY          = 30000,
};

// Rohash tornado waypoints (walkable area of one outer platform, used as offsets - see below).
Position const TornadoWaypoints[] =
{
    {-4.0624f, 604.63f, 198.49f, 0},  {-16.88f, 614.48f, 199.49f, 0},
    {-31.12f, 620.74f, 197.69f, 0},   {-19.41f, 599.69f, 199.49f, 0},
    {-26.89f, 605.23f, 199.49f, 0},   {-40.16f, 609.25f, 199.48f, 0},
    {-22.98f, 587.98f, 199.49f, 0},   {-44.01f, 600.01f, 199.49f, 0},
    {-53.95f, 608.68f, 199.48f, 0},   {-67.92f, 619.45f, 197.06f, 0},
    {-77.55f, 618.57f, 199.49f, 0},   {-85.30f, 607.88f, 199.49f, 0},
    {-68.97f, 602.52f, 199.48f, 0},   {-74.77f, 592.49f, 199.48f, 0},
    {-76.74f, 578.68f, 199.48f, 0},   {-62.66f, 590.42f, 199.48f, 0},
    {-47.44f, 590.97f, 199.46f, 0},   {-75.72f, 564.73f, 199.48f, 0},
    {-64.95f, 554.41f, 199.48f, 0},   {-68.06f, 547.86f, 199.48f, 0},
    {-49.25f, 552.65f, 199.48f, 0},   {-26.08f, 558.72f, 199.48f, 0},
    {-42.69f, 545.89f, 199.48f, 0},   {-37.36f, 558.31f, 199.48f, 0},
    {-24.81f, 572.06f, 199.48f, 0},
};
#define TORNADO_WAYPOINT_COUNT (sizeof(TornadoWaypoints) / sizeof(TornadoWaypoints[0]))

// The waypoint list above was measured on another platform. It is used as OFFSETS from this
// reference point and re-based on Rohash's own spawn point, so the tornadoes always move on the
// platform Rohash really stands on (EAST platform).
float const TORNADO_REF_X = -44.0f;
float const TORNADO_REF_Y = 583.0f;
float const TORNADO_REF_Z = 199.0f;

static void ConclaveTornadoPoint(Unit* rohash, Position const& wp, float& x, float& y, float& z)
{
    float hx, hy, hz, ho;
    rohash->ToCreature()->GetHomePosition(hx, hy, hz, ho);
    x = hx + (wp.GetPositionX() - TORNADO_REF_X);
    y = hy + (wp.GetPositionY() - TORNADO_REF_Y);
    z = hz + (wp.GetPositionZ() - TORNADO_REF_Z);
}

static float ConclaveNormalizeOrientation(float o)
{
    const float twoPi = 2.0f * float(M_PI);
    while (o < 0.0f)   o += twoPi;
    while (o >= twoPi) o -= twoPi;
    return o;
}

// ---------------------------------------------------------------------------
//  Shared Wind Lord logic
// ---------------------------------------------------------------------------
struct boss_conclave_baseAI : public BossAI
{
    boss_conclave_baseAI(Creature* creature, uint32 startEnergy) : BossAI(creature, DATA_CONCLAVE_OF_WIND_EVENT),
        _startEnergy(startEnergy), _energyTimer(ENERGY_TICK), _rangeTimer(RANGE_CHECK_TIMER),
        _gatherTimer(0), _ultimateActive(false), _gathering(false),
        _needPreAura(true), _zoneTimer(WINDS_ZONE_TICK), _zoneTicks(0)
    {
        me->setPowerType(POWER_ENERGY);
        me->SetMaxPower(POWER_ENERGY, ENERGY_MAX);
    }

    // ---- hooks ----
    virtual uint32 GetRangeDebuffSpell() const = 0;
    virtual uint32 GetPreCombatSpell() const = 0;
    virtual void   ScheduleCombatEvents() = 0;
    virtual void   ExecuteBossEvent(uint32 eventId) = 0;
    virtual void   OnUltimateBegin() = 0;
    virtual void   OnUltimateEnd() {}
    virtual bool   CanBeginUltimate() const { return true; }
    virtual void   OnResetExtra() {}
    virtual bool   UsesMelee() const { return true; }
    // Rohash has no aggro table / victim, so he needs his own "am I still fighting" check
    virtual bool   CheckCombat() { return UpdateVictim(); }

    // centre of the platform: where the lord stands while he channels his ultimate
    virtual void   GetUltimateCenter(float& x, float& y, float& z, float& o) const
    {
        me->GetHomePosition(x, y, z, o);
    }

    // ---- state ----
    uint32 _startEnergy;
    uint32 _energyTimer;
    uint32 _rangeTimer;
    uint32 _gatherTimer;
    bool   _ultimateActive;
    bool   _gathering;
    bool   _needPreAura;
    uint32 _zoneTimer;
    uint32 _zoneTicks;

    void Reset()
    {
        _Reset();

        _ultimateActive = false;
        _gathering = false;
        _gatherTimer = 0;
        _energyTimer = ENERGY_TICK;
        _rangeTimer = RANGE_CHECK_TIMER;

        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        me->RemoveAurasDueToSpell(GetRangeDebuffSpell());
        me->SetPower(POWER_ENERGY, _startEnergy);
        me->SetReactState(REACT_PASSIVE);

        _needPreAura = true;      // cast from UpdateAI, never from inside Reset()
        _zoneTimer = WINDS_ZONE_TICK;
        _zoneTicks = 0;

        if (instance)
        {
            instance->SetData(DATA_CONCLAVE_OF_WIND_EVENT, NOT_STARTED);
            instance->SetData(DATA_GATHERING_STRENGTH, 0);
            instance->SetData(DATA_ULTIMATE_ACTIVE, 2);      // reset the ultimate counter
        }

        OnResetExtra();
    }

    void EnterEvadeMode()
    {
        _EnterEvadeMode();
        summons.DespawnAll();

        // Only the first lord to evade tells the instance; the instance then
        // respawns all three (which calls Reset on each).
        if (instance && instance->GetData(DATA_CONCLAVE_OF_WIND_EVENT) == IN_PROGRESS)
        {
            instance->SetData(DATA_CONCLAVE_OF_WIND_EVENT, FAIL);
            instance->SetData(DATA_GATHERING_STRENGTH, 0);
            instance->SetData(DATA_ULTIMATE_ACTIVE, 2);
        }
    }

    void EnterCombat(Unit* /*who*/)
    {
        _EnterCombat();

        me->SetReactState(REACT_AGGRESSIVE);
        me->SetInCombatWithZone();

        if (instance && instance->GetData(DATA_CONCLAVE_OF_WIND_EVENT) != IN_PROGRESS)
            instance->SetData(DATA_CONCLAVE_OF_WIND_EVENT, IN_PROGRESS);

        ScheduleCombatEvents();
    }

    void JustSummoned(Creature* summon)
    {
        summons.Summon(summon);
        if (summon->GetEntry() == NPC_RAVENOUS_CREEPER)
            summon->AI()->DoZoneInCombat();
    }

    void SummonedCreatureDespawn(Creature* summon)
    {
        summons.Despawn(summon);
    }

    void JustDied(Unit* /*killer*/)
    {
        _JustDied();
        summons.DespawnAll();
        me->RemoveAurasDueToSpell(GetRangeDebuffSpell());

        if (instance)
        {
            instance->SetData(DATA_ULTIMATE_ACTIVE, 2);
            instance->SetData(DATA_GATHERING_STRENGTH, 0);
            instance->DoUpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_BE_SPELL_TARGET, 88835);
        }
    }

    // ---- Gather Strength ----------------------------------------------------
    void DamageTaken(Unit* /*attacker*/, uint32& damage)
    {
        if (!instance || instance->GetData(DATA_CONCLAVE_OF_WIND_EVENT) == DONE)
            return;                         // the instance is finishing us off

        if (damage < me->GetHealth())
            return;

        // lethal: never let a single Wind Lord die on his own
        damage = me->GetHealth() > 1 ? me->GetHealth() - 1 : 0;

        if (!_gathering)
            BeginGatherStrength();
    }

    void BeginGatherStrength()
    {
        _gathering = true;
        _gatherTimer = GATHER_STRENGTH_WINDOW;

        if (_ultimateActive)
            EndUltimate();

        events.Reset();
        me->InterruptNonMeleeSpells(true);
        me->RemoveAurasDueToSpell(GetRangeDebuffSpell());
        me->RemoveAurasDueToSpell(SPELL_STORM_SHIELD);
        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        me->SetHealth(1);
        // 86307 = HEAL_PCT 1000 % on completion. It must be a normal cast (60 s): a triggered cast is
        // instant and healed the lord to full HP the very moment it started.
        DoCast(me, SPELL_GATHER_STORMS);

        instance->SetData(DATA_GATHERING_STRENGTH, instance->GetData(DATA_GATHERING_STRENGTH) + 1);
    }

    void DoAction(const int32 action)
    {
        if (action == ACTION_END_GATHER_STRENGTH && _gathering && instance &&
            instance->GetData(DATA_CONCLAVE_OF_WIND_EVENT) == IN_PROGRESS)
            EndGatherStrength();
    }

    void EndGatherStrength()
    {
        _gathering = false;
        me->InterruptNonMeleeSpells(true);
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        me->RemoveAurasDueToSpell(SPELL_GATHER_STORMS);
        me->SetHealth(me->GetMaxHealth());
        me->SetPower(POWER_ENERGY, GetSyncedEnergy());
        me->SetReactState(REACT_AGGRESSIVE);
        me->SetInCombatWithZone();

        uint32 count = instance->GetData(DATA_GATHERING_STRENGTH);
        instance->SetData(DATA_GATHERING_STRENGTH, count ? count - 1 : 0);

        ScheduleCombatEvents();
    }

    // ---- Ultimate -----------------------------------------------------------
    void BeginUltimate()
    {
        _ultimateActive = true;
        _energyTimer = ULTIMATE_DRAIN_TICK;
        instance->SetData(DATA_ULTIMATE_ACTIVE, 1);      // wind bridges go down

        // Wowhead: every djinn teleports to the centre of his platform for his ultimate
        float x, y, z, o;
        GetUltimateCenter(x, y, z, o);
        me->NearTeleportTo(x, y, z, o);

        OnUltimateBegin();
    }

    void EndUltimate()
    {
        _ultimateActive = false;
        me->SetPower(POWER_ENERGY, 0);
        instance->SetData(DATA_ULTIMATE_ACTIVE, 0);      // bridges come back after the LAST ultimate
        me->InterruptNonMeleeSpells(false);
        OnUltimateEnd();
    }

    // All three lords gain energy together, so a lord that comes back from
    // Gather Strength takes the energy of a lord that is still fighting.
    uint32 GetSyncedEnergy()
    {
        uint64 guids[3] = { instance->GetData64(DATA_ANSHAL), instance->GetData64(DATA_NEZIR), instance->GetData64(DATA_ROHASH) };
        for (uint8 i = 0; i < 3; ++i)
        {
            if (guids[i] == me->GetGUID())
                continue;

            Creature* lord = ObjectAccessor::GetCreature(*me, guids[i]);
            if (lord && lord->isAlive() && !lord->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE))
                return lord->GetPower(POWER_ENERGY);
        }
        return 0;
    }

    void UpdateEnergy(uint32 diff)
    {
        if (_energyTimer > diff)
        {
            _energyTimer -= diff;
            return;
        }
        _energyTimer = _ultimateActive ? ULTIMATE_DRAIN_TICK : ENERGY_TICK;

        uint32 power = me->GetPower(POWER_ENERGY);

        if (_ultimateActive)
        {
            power = power > ENERGY_DRAIN_PER_TICK ? power - ENERGY_DRAIN_PER_TICK : 0;
            me->SetPower(POWER_ENERGY, power);
            if (!power)
                EndUltimate();
            return;
        }

        if (power >= ENERGY_MAX)
        {
            if (CanBeginUltimate())
                BeginUltimate();
            return;
        }

        me->SetPower(POWER_ENERGY, power + 1);
    }

    // ---- "Winds" debuff when nobody is in range -----------------------------
    void UpdateRangeCheck(uint32 diff)
    {
        if (_rangeTimer > diff)
        {
            _rangeTimer -= diff;
            return;
        }
        _rangeTimer = RANGE_CHECK_TIMER;

        uint32 spell = GetRangeDebuffSpell();

        if (!SelectTarget(SELECT_TARGET_NEAREST, 0, RANGE_CHECK_DISTANCE, true))
        {
            if (!me->HasAura(spell))
                DoCast(me, spell, true);
        }
        else if (me->HasAura(spell))
            me->RemoveAurasDueToSpell(spell);

        // victim ran far away: pick somebody who is actually in range
        if (me->GetVictim() && me->GetDistance2d(me->GetVictim()) > RANGE_CHECK_DISTANCE)
            if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, float(RANGE_CHECK_DISTANCE), true))
            {
                me->getThreatManager().resetAllAggro();
                me->AddThreat(target, 10.0f);
            }
    }

    // Zone-wide damage of Deafening / Withering / Chilling Winds. In the DBC these are periodic DUMMY
    // auras (500 base, increasing) with no damage effect of their own, so the core cannot do it.
    void UpdateWindsZone(uint32 diff)
    {
        if (!me->HasAura(GetRangeDebuffSpell()))
        {
            _zoneTicks = 0;
            _zoneTimer = WINDS_ZONE_TICK;
            return;
        }

        if (_zoneTimer > diff)
        {
            _zoneTimer -= diff;
            return;
        }
        _zoneTimer = WINDS_ZONE_TICK;
        ++_zoneTicks;

        uint32 spell = GetRangeDebuffSpell();
        SpellSchoolMask school = SPELL_SCHOOL_MASK_NATURE;               // Deafening Winds
        if (spell == SPELL_WITHERING_WIND)
            school = SPELL_SCHOOL_MASK_SHADOW;
        else if (spell == SPELL_CHILLING_WINDS)
            school = SPELL_SCHOOL_MASK_FROST;

        uint32 damage = WINDS_ZONE_DAMAGE * _zoneTicks;

        Map::PlayerList const& players = me->GetMap()->GetPlayers();
        for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
            if (Player* player = itr->getSource())
                if (player->isAlive() && !player->isGameMaster())
                    me->DealDamage(player, damage, NULL, DIRECT_DAMAGE, school);
    }

    // ---- main loop ------------------------------------------------------------
    void UpdateAI(uint32 const diff)
    {
        if (!instance)
            return;

        // pre-fight visual aura (cast here and not in Reset(), see above)
        if (_needPreAura)
        {
            _needPreAura = false;
            if (me->isAlive() && !me->isInCombat() && !me->HasAura(GetPreCombatSpell()) &&
                instance->GetData(DATA_CONCLAVE_OF_WIND_EVENT) != IN_PROGRESS)
                me->CastSpell(me, GetPreCombatSpell(), true);
        }

        if (_gathering)
        {
            // all three lords are gathering -> finish the encounter
            if (instance->GetData(DATA_CONCLAVE_OF_WIND_EVENT) == IN_PROGRESS &&
                instance->GetData(DATA_GATHERING_STRENGTH) >= 3)
            {
                instance->SetData(DATA_CONCLAVE_OF_WIND_EVENT, DONE);
                return;
            }

            // the 60 s window is shared and owned by the instance (DoAction below ends it)
            return;
        }

        if (!CheckCombat())
            return;

        UpdateEnergy(diff);
        UpdateRangeCheck(diff);
        UpdateWindsZone(diff);
        UpdateExtra(diff);

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
            ExecuteBossEvent(eventId);

        if (UsesMelee())
            DoMeleeAttackIfReady();
    }

    virtual void UpdateExtra(uint32 /*diff*/) {}
};

// ---------------------------------------------------------------------------
//  Anshal - Lord of the West
// ---------------------------------------------------------------------------
class boss_anshal : public CreatureScript
{
public:
    boss_anshal() : CreatureScript("boss_anshal") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new boss_anshalAI(creature);
    }

    struct boss_anshalAI : public boss_conclave_baseAI
    {
        boss_anshalAI(Creature* creature) : boss_conclave_baseAI(creature, 0), _nurtureLeft(0) { }

        uint8 _nurtureLeft;

        void OnResetExtra() { _nurtureLeft = 0; }

        uint32 GetRangeDebuffSpell() const { return SPELL_WITHERING_WIND; }
        uint32 GetPreCombatSpell() const { return SPELL_PRE_COMBAT_EFFECT_ANSHAL; }

        void ScheduleCombatEvents()
        {
            _nurtureLeft = 0;
            events.ScheduleEvent(EVENT_SOOTHING_BREEZE, SOOTHING_BREEZE_FIRST);
            events.ScheduleEvent(EVENT_NURTURE, NURTURE_FIRST);
        }

        // Ultimate centre = Anshal's spawn point on the WEST platform (the base class uses the home
        // position). The old script teleported him to fixed coordinates of the NORTH platform.

        void OnUltimateBegin()
        {
            DoCast(me, SPELL_ZEPHYR_ULTIMATE);
        }

        // Wowhead: a new group of Ravenous Creepers 30 s after each ultimate
        void OnUltimateEnd()
        {
            events.RescheduleEvent(EVENT_SOOTHING_BREEZE, SOOTHING_BREEZE_FIRST);
            events.RescheduleEvent(EVENT_NURTURE, NURTURE_AFTER_ULTIMATE);
        }

        // Nurture (85422): "Summons a Ravenous Creeper nearby every second for 5 sec"
        void SummonOneCreeper()
        {
            float x, y;
            me->GetNearPoint2D(x, y, frand(2.0f, 10.0f), frand(0.0f, 2.0f * float(M_PI)));
            me->SummonCreature(NPC_RAVENOUS_CREEPER, x, y, me->GetPositionZ(), 0.0f, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10000);

            if (_nurtureLeft)
                --_nurtureLeft;
            if (_nurtureLeft)
                events.ScheduleEvent(EVENT_NURTURE_SPAWN, NURTURE_SPAWN_INTERVAL);
        }

        void ExecuteBossEvent(uint32 eventId)
        {
            switch (eventId)
            {
                case EVENT_SOOTHING_BREEZE:
                {
                    // "Summons an area of calm winds on a random friendly target": Anshal
                    // himself or one of his creepers.
                    float x = me->GetPositionX(), y = me->GetPositionY(), z = me->GetPositionZ();

                    std::list<Creature*> creepers;
                    GetCreatureListWithEntryInGrid(creepers, me, NPC_RAVENOUS_CREEPER, 50.0f);

                    // Wowhead: the breeze appears at a random Ravenous Creeper; Anshal only if none is alive
                    uint32 pick = creepers.empty() ? 0 : urand(1, uint32(creepers.size()));      // 0 = Anshal
                    if (pick > 0)
                    {
                        std::list<Creature*>::iterator itr = creepers.begin();
                        std::advance(itr, pick - 1);
                        if (*itr)
                            (*itr)->GetPosition(x, y, z);
                    }

                    // JustSummoned() registers it in the summon list
                    me->SummonCreature(NPC_SOOTHING_BREEZE, x, y, z, 0.0f, TEMPSUMMON_TIMED_DESPAWN, SOOTHING_BREEZE_LIFETIME);

                    events.ScheduleEvent(EVENT_SOOTHING_BREEZE, SOOTHING_BREEZE_REPEAT);
                    break;
                }
                case EVENT_NURTURE:
                    // not repeated: the next group comes 30 s after the next ultimate
                    _nurtureLeft = NURTURE_CREEPER_COUNT;
                    SummonOneCreeper();
                    break;
                case EVENT_NURTURE_SPAWN:
                    SummonOneCreeper();
                    break;
            }
        }
    };
};

class npc_ravenous_creeper : public CreatureScript
{
public:
    npc_ravenous_creeper() : CreatureScript("npc_ravenous_creeper") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_ravenous_creeperAI(creature);
    }

    struct npc_ravenous_creeperAI : public ScriptedAI
    {
        npc_ravenous_creeperAI(Creature* creature) : ScriptedAI(creature), _toxicTimer(10000), _leashTimer(5000) { }

        uint32 _toxicTimer;
        uint32 _leashTimer;

        void Reset()
        {
            _toxicTimer = 10000;
            _leashTimer = 5000;
        }

        void UpdateAI(uint32 const diff)
        {
            if (!UpdateVictim())
                return;

            if (_toxicTimer <= diff)
            {
                DoCast(me, SPELL_TOXIC_SPORE);
                _toxicTimer = 21000;
            }
            else _toxicTimer -= diff;

            if (_leashTimer <= diff)
            {
                if (me->GetVictim() && me->GetDistance2d(me->GetVictim()) > RANGE_CHECK_DISTANCE)
                    if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 200.0f, true))
                    {
                        me->getThreatManager().resetAllAggro();
                        me->AddThreat(target, 10.0f);
                    }
                _leashTimer = 5000;
            }
            else _leashTimer -= diff;

            DoMeleeAttackIfReady();
        }
    };
};

// Kept as a (harmless) script for the new trigger template so old DB rows that
// still reference it do not break; creepers are summoned directly by Anshal now.
class npc_ravenous_creeper_trigger : public CreatureScript
{
public:
    npc_ravenous_creeper_trigger() : CreatureScript("npc_ravenous_creeper_trigger") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_ravenous_creeper_triggerAI(creature);
    }

    struct npc_ravenous_creeper_triggerAI : public Scripted_NoMovementAI
    {
        npc_ravenous_creeper_triggerAI(Creature* creature) : Scripted_NoMovementAI(creature)
        {
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_PACIFIED);
            me->SetReactState(REACT_PASSIVE);
        }

        void UpdateAI(uint32 const /*diff*/) { }
    };
};

class npc_soothing_breeze : public CreatureScript
{
public:
    npc_soothing_breeze() : CreatureScript("npc_soothing_breeze") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_soothing_breezeAI(creature);
    }

    struct npc_soothing_breezeAI : public Scripted_NoMovementAI
    {
        npc_soothing_breezeAI(Creature* creature) : Scripted_NoMovementAI(creature)
        {
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_PACIFIED);
            me->SetReactState(REACT_PASSIVE);
        }

        void Reset()
        {
            if (!me->HasAura(SPELL_SOOTHING_BREEZE_VISUAL))
                DoCast(me, SPELL_SOOTHING_BREEZE_VISUAL, true);
            if (!me->HasAura(SPELL_SOOTHING_BREEZE_HEAL))
                DoCast(me, SPELL_SOOTHING_BREEZE_HEAL, true);
            if (!me->HasAura(SPELL_SOOTHING_BREEZE_SILENCE))
                DoCast(me, SPELL_SOOTHING_BREEZE_SILENCE, true);
        }

        void UpdateAI(uint32 const /*diff*/) { }
    };
};

// ---------------------------------------------------------------------------
//  Nezir - Lord of the North
// ---------------------------------------------------------------------------
class boss_nezir : public CreatureScript
{
public:
    boss_nezir() : CreatureScript("boss_nezir") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new boss_nezirAI(creature);
    }

    struct boss_nezirAI : public boss_conclave_baseAI
    {
        boss_nezirAI(Creature* creature) : boss_conclave_baseAI(creature, 0) { }

        uint32 GetRangeDebuffSpell() const { return SPELL_CHILLING_WINDS; }
        uint32 GetPreCombatSpell() const { return SPELL_PRE_COMBAT_EFFECT_NEZIR; }

        void ScheduleCombatEvents()
        {
            events.ScheduleEvent(EVENT_ICE_PATCH, ICE_PATCH_INTERVAL);
            events.ScheduleEvent(EVENT_PERMAFROST, PERMAFROST_INTERVAL);
            events.ScheduleEvent(EVENT_WIND_CHILL, WIND_CHILL_INTERVAL);
        }

        void OnResetExtra()
        {
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);
        }

        void OnUltimateBegin()
        {
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);

            if (Unit* victim = me->GetVictim())
                DoCast(victim, SPELL_SLEET_STORM_ULTIMATE);
            else
                DoCast(me, SPELL_SLEET_STORM_ULTIMATE);
        }

        void OnUltimateEnd()
        {
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);
        }

        void ExecuteBossEvent(uint32 eventId)
        {
            switch (eventId)
            {
                case EVENT_ICE_PATCH:
                    if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 30.0f, true))
                        me->SummonCreature(NPC_ICE_PATCH, target->GetPositionX(), target->GetPositionY(),
                            target->GetPositionZ(), 0.0f, TEMPSUMMON_TIMED_DESPAWN, ICE_PATCH_LIFETIME);
                    events.ScheduleEvent(EVENT_ICE_PATCH, ICE_PATCH_INTERVAL);
                    break;

                case EVENT_PERMAFROST:
                    DoCastVictim(SPELL_PERMAFROST);
                    events.ScheduleEvent(EVENT_PERMAFROST, PERMAFROST_INTERVAL);
                    break;

                case EVENT_WIND_CHILL:
                    DoCastAOE(SPELL_WIND_CHILL);
                    events.ScheduleEvent(EVENT_WIND_CHILL, WIND_CHILL_INTERVAL);
                    break;
            }
        }
    };
};

class npc_ice_patch : public CreatureScript
{
public:
    npc_ice_patch() : CreatureScript("npc_ice_patch") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_ice_patchAI(creature);
    }

    struct npc_ice_patchAI : public Scripted_NoMovementAI
    {
        npc_ice_patchAI(Creature* creature) : Scripted_NoMovementAI(creature)
        {
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_PACIFIED);
            me->SetReactState(REACT_PASSIVE);
        }

        void Reset()
        {
            if (!me->HasAura(SPELL_ICE_PATCH_VISUAL))
                DoCast(me, SPELL_ICE_PATCH_VISUAL, true);
        }

        void UpdateAI(uint32 const /*diff*/) { }   // despawn is handled by TEMPSUMMON_TIMED_DESPAWN
    };
};

// ---------------------------------------------------------------------------
//  Rohash - Lord of the East
// ---------------------------------------------------------------------------
class boss_rohash : public CreatureScript
{
public:
    boss_rohash() : CreatureScript("boss_rohash") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new boss_rohashAI(creature);
    }

    struct boss_rohashAI : public boss_conclave_baseAI
    {
        boss_rohashAI(Creature* creature) : boss_conclave_baseAI(creature, 0),
            _windBlastActive(false), _blastStepTimer(WIND_BLAST_STEP_TIMER), _blastDirection(1.0f),
            _blastHitTimer(0)
        {
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);   // Rohash never leaves his spot
        }

        bool  _windBlastActive;
        uint32 _blastStepTimer;
        float _blastDirection;
        uint32 _blastHitTimer;

        uint32 GetRangeDebuffSpell() const { return SPELL_DEAFING_WINDS; }
        uint32 GetPreCombatSpell() const { return SPELL_PRE_COMBAT_EFFECT_ROHASH; }

        // Rohash has no aggro table and never melees
        bool UsesMelee() const { return false; }

        bool CanBeginUltimate() const { return !_windBlastActive; }

        bool CheckCombat()
        {
            if (!me->isInCombat())
                return false;

            // nobody left to fight -> evade (UpdateVictim() cannot be used: Rohash is passive)
            if (!SelectTarget(SELECT_TARGET_RANDOM, 0, 300.0f, true))
            {
                EnterEvadeMode();
                return false;
            }
            return true;
        }

        void OnResetExtra()
        {
            _windBlastActive = false;
            _blastStepTimer = WIND_BLAST_STEP_TIMER;
            me->RemoveAurasDueToSpell(SPELL_STORM_SHIELD);
        }

        void ScheduleCombatEvents()
        {
            events.ScheduleEvent(EVENT_SLICING_GALE, urand(SLICING_GALE_MIN, SLICING_GALE_MAX));
            events.ScheduleEvent(EVENT_TORNADO, 1000);                  // the 3 tornados are summoned once
            events.ScheduleEvent(EVENT_WIND_BLAST, WIND_BLAST_FIRST);

            // Heroic: Storm Shield 30 s after the pull
            if (TotfwIsHeroic(me->GetMap()))
                events.ScheduleEvent(EVENT_STORM_SHIELD, STORM_SHIELD_DELAY);
        }

        void OnUltimateBegin()
        {
            me->RemoveAurasDueToSpell(SPELL_STORM_SHIELD);
            events.CancelEvent(EVENT_STORM_SHIELD);

            me->SetReactState(REACT_PASSIVE);
            me->SummonCreature(NPC_HURRICANE_VISUAL, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ() + 25.0f,
                me->GetOrientation(), TEMPSUMMON_TIMED_DESPAWN, 16000);

            DoCast(me, SPELL_HURRICANE_ULTIMATE);
        }

        void OnUltimateEnd()
        {
            me->SetReactState(REACT_AGGRESSIVE);

            // Heroic: a new Storm Shield 30 s after each ultimate
            if (TotfwIsHeroic(me->GetMap()))
                events.RescheduleEvent(EVENT_STORM_SHIELD, STORM_SHIELD_DELAY);
        }

        // 3 tornados that stay for the whole fight (they are re-created if a Gather
        // Strength reset schedules the event again)
        void SummonTornadoes()
        {
            summons.DespawnEntry(NPC_TORNADO);

            for (uint8 i = 0; i < TORNADO_COUNT; ++i)
            {
                float tx, ty, tz;
                ConclaveTornadoPoint(me, TornadoWaypoints[urand(0, TORNADO_WAYPOINT_COUNT - 1)], tx, ty, tz);
                me->SummonCreature(NPC_TORNADO, tx, ty, tz, 0.0f, TEMPSUMMON_MANUAL_DESPAWN);
            }
        }

        void UpdateExtra(uint32 diff)
        {
            if (!_windBlastActive)
                return;

            // the actual blast: 85483 every 500 ms in the direction Rohash faces
            if (_blastHitTimer > diff)
                _blastHitTimer -= diff;
            else
            {
                _blastHitTimer = WIND_BLAST_HIT_INTERVAL;
                me->CastSpell(me, SPELL_WIND_BLAST_HIT, true);
            }

            if (_blastStepTimer > diff)
            {
                _blastStepTimer -= diff;
                return;
            }
            _blastStepTimer = WIND_BLAST_STEP_TIMER;

            // 360 degrees over the 6 s of the channel
            float step = _blastDirection * (2.0f * float(M_PI) / (WIND_BLAST_DURATION / float(WIND_BLAST_STEP_TIMER)));
            float o = ConclaveNormalizeOrientation(me->GetOrientation() + step);
            me->SetOrientation(o);
            me->SetFacingTo(o);
        }

        void ExecuteBossEvent(uint32 eventId)
        {
            switch (eventId)
            {
                case EVENT_SLICING_GALE:
                    if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 90.0f, true))
                        DoCast(target, SPELL_SLICING_GALE);
                    else
                        DoCastVictim(SPELL_SLICING_GALE);
                    events.ScheduleEvent(EVENT_SLICING_GALE, urand(SLICING_GALE_MIN, SLICING_GALE_MAX));
                    break;

                case EVENT_TORNADO:
                    SummonTornadoes();
                    break;

                case EVENT_STORM_SHIELD:
                    DoCast(me, SPELL_STORM_SHIELD, true);
                    break;

                case EVENT_WIND_BLAST:
                    if (_ultimateActive)
                    {
                        events.ScheduleEvent(EVENT_WIND_BLAST, 5000);
                        break;
                    }
                    _windBlastActive = true;
                    _blastDirection = urand(0, 1) ? 1.0f : -1.0f;
                    _blastStepTimer = WIND_BLAST_STEP_TIMER;
                    me->SetReactState(REACT_PASSIVE);
                    _blastHitTimer = 0;
                    events.ScheduleEvent(EVENT_WIND_BLAST_END, WIND_BLAST_DURATION);
                    events.ScheduleEvent(EVENT_WIND_BLAST, WIND_BLAST_COOLDOWN);
                    break;

                case EVENT_WIND_BLAST_END:
                    _windBlastActive = false;
                    if (!_ultimateActive)
                        me->SetReactState(REACT_AGGRESSIVE);
                    break;
            }
        }
    };
};

class npc_tornado_rohash : public CreatureScript
{
public:
    npc_tornado_rohash() : CreatureScript("npc_tornado_rohash") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_tornado_rohashAI(creature);
    }

    struct npc_tornado_rohashAI : public ScriptedAI
    {
        npc_tornado_rohashAI(Creature* creature) : ScriptedAI(creature), _pathTimer(2000)
        {
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);
            me->SetReactState(REACT_PASSIVE);
        }

        uint32 _pathTimer;

        void Reset()
        {
            _pathTimer = 2000;
            if (!me->HasAura(SPELL_TORNADO_DMG))
                DoCast(me, SPELL_TORNADO_DMG, true);
        }

        void UpdateAI(uint32 const diff)
        {
            if (_pathTimer <= diff)
            {
                TempSummon* summon = me->ToTempSummon();
                Unit* owner = summon ? summon->GetSummoner() : NULL;
                if (owner && owner->ToCreature())
                {
                    float tx, ty, tz;
                    ConclaveTornadoPoint(owner, TornadoWaypoints[urand(0, TORNADO_WAYPOINT_COUNT - 1)], tx, ty, tz);
                    me->GetMotionMaster()->MovePoint(0, tx, ty, tz);
                }
                _pathTimer = 5000;
            }
            else _pathTimer -= diff;
        }
    };
};

// ---------------------------------------------------------------------------
//  Spell scripts
// ---------------------------------------------------------------------------

// Sleet Storm (Nezir ultimate): the damage is split between everybody it hits.
class spell_nezir_sleet_storm : public SpellScriptLoader
{
    public:
        spell_nezir_sleet_storm() : SpellScriptLoader("spell_nezir_sleet_storm") { }

        class spell_nezir_sleet_storm_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_nezir_sleet_storm_SpellScript);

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
                SetHitDamage(int32(GetHitDamage() / targetCount));
            }

            void Register()
            {
                OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_nezir_sleet_storm_SpellScript::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
                OnHit += SpellHitFn(spell_nezir_sleet_storm_SpellScript::CalcDamage);
            }

        protected:
            uint32 targetCount;
        };

        SpellScript* GetSpellScript() const
        {
            return new spell_nezir_sleet_storm_SpellScript();
        }
};

void AddSC_boss_conclave_of_wind()
{
    new boss_anshal();
    new npc_ravenous_creeper();
    new npc_ravenous_creeper_trigger();
    new npc_soothing_breeze();
    new boss_nezir();
    new npc_ice_patch();
    new boss_rohash();
    new npc_tornado_rohash();
    new spell_nezir_sleet_storm();
}
