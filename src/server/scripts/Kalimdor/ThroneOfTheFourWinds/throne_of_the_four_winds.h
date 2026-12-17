/*
 * Throne of the Four Winds (map 754) - shared header
 *
 * IMPORTANT: this header uses the ORIGINAL creature / gameobject entries again.
 * Nothing is renumbered, so no spawn or template has to be changed in the database
 * (this is what made the client throw an error when entering the instance).
 *
 * Difficulty mapping (4.3.4): spawn entry (10N) -> difficulty_entry_1 = 25N, _2 = 10H, _3 = 25H
 */

#ifndef DEF_THRONE_OF_THE_FOUR_WINDS_H
#define DEF_THRONE_OF_THE_FOUR_WINDS_H

#include "ScriptPCH.h"

enum Data
{
    DATA_CONCLAVE_OF_WIND_EVENT,
    DATA_ALAKIR_EVENT,

    MAX_BOSSES,

    DATA_GATHERING_STRENGTH,    // number of Wind Lords currently "gathering strength"
    DATA_WEATHER_EVENT,         // READ ONLY: IN_PROGRESS while at least one Wind Lord ultimate is active
    DATA_ALAKIR_FLIGHT_PHASE,

    // SetData only: 1 = one more Wind Lord starts his ultimate, 0 = one Wind Lord ends it,
    // 2 = reset the counter (wipe / kill). A counter is needed because the three lords do not
    // always finish at the same moment (Rohash waits for Wind Blast) - the wind bridges must stay
    // down until the LAST ultimate is over.
    DATA_ULTIMATE_ACTIVE,
};

// DoAction() ids sent by the instance to the Wind Lords
enum ConclaveActions
{
    ACTION_END_GATHER_STRENGTH = 1,     // the shared 60 s window is over: every gathering lord returns at full health
};

enum Data64
{
    DATA_ANSHAL,
    DATA_NEZIR,
    DATA_ROHASH,
    DATA_ALAKIR,
};

enum CreatureIds
{
    // ---- Bosses (original ArkCORE/DB entries - difficulty variants come from creature_template.difficulty_entry_N) ----
    BOSS_ANSHAL                       = 45870,
    BOSS_NEZIR                        = 45871,
    BOSS_ROHASH                       = 45872,
    BOSS_ALAKIR                       = 46753,

    // ---- Conclave of Wind helpers ----
    NPC_SOOTHING_BREEZE               = 46246,
    NPC_RAVENOUS_CREEPER              = 45812,
    NPC_RAVENOUS_CREEPER_TRIGGER      = 45813,
    NPC_ICE_PATCH                     = 46186,
    NPC_TORNADO                       = 46207,
    NPC_HURRICANE_VISUAL              = 46419,

    // ---- Al'Akir helpers ----
    NPC_SLIPSTREAM_ALAKIR             = 47066,
    NPC_SQUILL_LINE_1                 = 48852,
    NPC_SQUILL_LINE_2                 = 47034,
    NPC_SQUILL_1                      = 48855,
    NPC_SQUILL_2                      = 48854,
    NPC_ICE_STORM_RAIN                = 46734,
    NPC_ICE_STORM                     = 46973,
    NPC_LIGHTNING_STRIKE_TRIGGER      = 48977,
    NPC_STORMLING                     = 47175,
    NPC_STORMLING_PRE_EFFECT          = 47177,
    NPC_LIGHTNING_CLOUD_TRIGGER       = 48190,
    NPC_RELENTLESS_STORM              = 47807,
    NPC_RELENTLESS_STORM_VEHICLE      = 47806,
    NPC_WIND_BURST_TRIGGER            = 8777000,
    NPC_RING_TRIGGER                  = 36171,
};

// Optional per-bridge trigger NPCs (script npc_wind_bridge). Only needed if you spawn them yourself,
// the default setup uses the 8 spawns of entry 47066 (see throne_of_the_four_winds.cpp).
enum WindBridgeIds
{
    NPC_WIND_BRIDGE_1                 = 470660,
    NPC_WIND_BRIDGE_2                 = 470661,
    NPC_WIND_BRIDGE_3                 = 470662,
    NPC_WIND_BRIDGE_4                 = 470663,
    NPC_WIND_BRIDGE_5                 = 470664,
    NPC_WIND_BRIDGE_6                 = 470665,
    NPC_WIND_BRIDGE_7                 = 470666,
    NPC_WIND_BRIDGE_8                 = 470667,
};

enum GobjectIds
{
    GO_SKYWALL_RAID                   = 207737,
    GO_SKYWALL_WIND                   = 223271,

    // one template per raid size (the same template is used for normal and heroic)
    GO_HEART_OF_WIND_10               = 207891,
    GO_HEART_OF_WIND_25               = 207892,
    // heroic chests (custom templates, see totfw_fix.sql): heroic needs its own loot table
    GO_HEART_OF_WIND_10H              = 8207893,
    GO_HEART_OF_WIND_25H              = 8207894,
};

enum Platforms
{
    GO_ANSHAL_PLATFORM                = 206699,
    GO_NAZIR_PLATFORM                 = 206700,
    GO_ROHASH_PLATFORM                = 206701,
};

enum InstanceSpells
{
    SPELL_PRE_COMBAT_EFFECT_ANSHAL    = 85537,
    SPELL_PRE_COMBAT_EFFECT_NEZIR     = 85532,
    SPELL_PRE_COMBAT_EFFECT_ROHASH    = 85538,
};

enum InstanceDataMisc
{
    DATA_START_HELP_PLAYER,
};

// ---- small helpers shared by all scripts of this instance ----
inline bool TotfwIs25Man(Map const* map)
{
    Difficulty d = map->GetDifficulty();
    return d == RAID_DIFFICULTY_25MAN_NORMAL || d == RAID_DIFFICULTY_25MAN_HEROIC;
}

inline bool TotfwIsHeroic(Map const* map)
{
    Difficulty d = map->GetDifficulty();
    return d == RAID_DIFFICULTY_10MAN_HEROIC || d == RAID_DIFFICULTY_25MAN_HEROIC;
}

#endif
