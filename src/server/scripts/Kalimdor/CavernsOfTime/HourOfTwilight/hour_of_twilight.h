#ifndef DEF_HOUR_OF_TWILIGHT_H
#define DEF_HOUR_OF_TWILIGHT_H

// ---------------------------------------------------------------------------
//  Hour of Twilight (map 940) - rewritten shared header
//  FIX: the old header had Data / Data64 enums that BOTH started at 0, so
//  SetData(DATA_ARCURION_EVENT) hit "case DATA_ASIRA" and Arcurion's state was
//  stored in Asira's slot. Every id below is now unique.
// ---------------------------------------------------------------------------

#define HOT_MAP_ID 940

enum HoTData
{
    // encounter state (SetData / GetData)
    DATA_ARCURION_EVENT      = 0,
    DATA_ASIRA_EVENT         = 1,
    DATA_ARCHBISHOP_EVENT    = 2,
    MAX_ENCOUNTER            = 3,

    // progress / misc counters (SetData / GetData)
    DATA_ESCORT_STAGE        = 10,   // current Thrall escort stage (HoTEscortStage)
    DATA_TWILIGHT_SPARKS     = 11,   // "Eclipse" achievement counter
    DATA_GAUNTLET_KILLS      = 12,
    DATA_TEAM_IN_INSTANCE    = 13,

    // guids (GetData64)
    DATA_ARCURION            = 20,
    DATA_ASIRA               = 21,
    DATA_ARCHBISHOP          = 22,
    DATA_THRALL              = 23,
    DATA_ICE_WALL            = 24
};

enum HoTCreatures
{
    // bosses
    BOSS_ARCURION            = 54590,
    BOSS_ASIRA               = 54968,
    BOSS_ARCHBISHOP          = 54938,

    // Thrall variants (one per stage, see SQL)
    NPC_THRALL_ENTRY         = 54548,  // start, before Arcurion
    NPC_THRALL_ARCURION      = 54634,  // Arcurion fight (hostile/neutral faction toggled by script)
    NPC_THRALL_ASIRA         = 54972,
    NPC_THRALL               = 54971,  // Benedictus fight
    NPC_THRALL_END           = 55779,  // quest turn in

    // Arcurion
    NPC_FROZEN_SERVITOR      = 54555,
    NPC_FROZEN_SERVITOR_ADD  = 54600,
    NPC_ICY_TOMB_TARGET      = 55445,  // reused as Earthen Shell Target stalker for Thrall's tomb
    NPC_SERVITOR_SPAWN_STALKER = 54598,

    // Asira
    NPC_LIFE_WARDEN_1        = 55415,
    NPC_LIFE_WARDEN_2        = 55549,
    NPC_LIFE_WARDEN_3        = 56139,

    // Benedictus
    NPC_HOLY_SHIELD          = 54955,
    NPC_PURIFYING_LIGHT      = 2000001,  // custom orb entries, created by the SQL
    NPC_CORRUPTING_TWILIGHT  = 2000002,
    NPC_WATER_SHELL_STALKER  = 2000004,
    NPC_TWILIGHT_SPARK       = 2000003,  // for Eclipse

    // trash
    NPC_CRYSTALLINE_ELEMENTAL = 55559,
    NPC_FACELESS_BRUTE        = 54632,
    NPC_FACELESS_SHADOW_WEAVER= 54633,
    NPC_TWILIGHT_ASSASSIN     = 55106,
    NPC_TWILIGHT_RANGER       = 55107,
    NPC_TWILIGHT_SHADOWWALKER = 55109,
    NPC_TWILIGHT_THUG         = 55111,
    NPC_TWILIGHT_BRUISER      = 55112,
    NPC_TWILIGHT_DRAKE        = 55636,
    NPC_SHADOW_BORER          = 54686,
    NPC_FLAILING_TENTACLE     = 54696
};

enum HoTGameObjects
{
    GO_ICEWALL_DOOR          = 210049,   // "Icewall" (displayId 11048) - REAL entry from the DB dump.
                                         // The old script summoned 210048, which does not exist in the DB.
    GO_TIME_TRANSIT_DEVICE   = 210026,   // teleporter GO, ScriptName Hourtwilight_teleport
    GO_PORTAL_STORMWIND      = 2000010,  // custom entries created by the SQL (spell 10059)
    GO_PORTAL_ORGRIMMAR      = 2000011   // custom entries created by the SQL (spell 11417)
};

// Thrall escort stages. "TO_*" stages are transient (walking); they are never saved: on load they fall back to the
// previous waiting stage so a saved instance can never leave Thrall stuck without a gossip option.
enum HoTEscortStage
{
    ESCORT_NONE              = 0,
    ESCORT_INTRO             = 1,   // at the start, waiting for the first talk
    ESCORT_TO_ARCURION       = 2,   // walking (transient)
    ESCORT_AT_ARCURION       = 3,   // standing in the arena, boss not dead
    ESCORT_ARCURION_DONE     = 4,   // Arcurion dead, waiting to continue
    ESCORT_TO_ASIRA          = 5,   // walking (transient)
    ESCORT_AT_ASIRA          = 6,
    ESCORT_ASIRA_DONE        = 7,
    ESCORT_AT_BENEDICTUS_START = 8, // waiting next to the last Time Transit Device
    ESCORT_TO_BENEDICTUS     = 9,   // walking (transient)
    ESCORT_AT_BENEDICTUS     = 10,
    ESCORT_BENEDICTUS_DONE   = 11
};

enum HoTSpells
{
    // Thrall (shared)
    SPELL_THRALL_LAVA_BURST      = 107980,
    SPELL_THRALL_HEALING_WAVE    = 104088,
    SPELL_THRALL_RISING_FIRE_TOTEM = 108374,
    SPELL_THRALL_CLEANSE_SPIRIT  = 103550,
    SPELL_THRALL_CHAIN_LIGHTNING = 103637,
    SPELL_THRALL_WATER_SHELL     = 103688
};

// Cross-script actions (CreatureAI::DoAction)
enum HoTActions
{
    ACTION_THRALL_WATER_SHELL   = 1,   // Benedictus -> Thrall: cast Water Shell before Wave of Virtue
    ACTION_THRALL_BURN_SERVITORS= 2,   // Arcurion   -> Thrall: start Lava Bursting servitors
    ACTION_THRALL_STOP_COMBAT   = 3,
    ACTION_THRALL_PHASE2        = 4,   // Benedictus -> Thrall: switch to Cleanse Spirit / Chain Lightning set
    ACTION_THRALL_ESCORT_START  = 5,
    ACTION_BLAST_ORB_RELEASE    = 6,
    ACTION_THRALL_TOMB          = 7,   // Arcurion -> Thrall: encased in Icy Tomb (no support while it lasts)
    ACTION_THRALL_FREE          = 8
};

// Portable helper: avoids isAlive/IsAlive and isGameMaster/IsGameMaster naming differences between core revisions
inline bool HoTIsValidPlayer(Player* p)
{
    return p && p->GetHealth() > 0 && !p->HasFlag(PLAYER_FLAGS, PLAYER_FLAGS_GM);
}

#endif
