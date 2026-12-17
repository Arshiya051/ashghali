#ifndef DRAGON_SOUL_H_
#define DRAGON_SOUL_H_

#include "SpellScript.h"
#include "Map.h"
#include "Creature.h"

#define DSScriptName "instance_dragon_soul"

enum Bosses
{
    BOSS_MORCHOK            = 0,
    BOSS_WARLORD            = 1,
    BOSS_UNSLEEPING         = 2,
    BOSS_HAGARA             = 3,
    BOSS_ULTRAXION          = 4,
    BOSS_WARMASTER          = 5,
    BOSS_DEATHWING          = 6,
    DATA_PORTALS_ON_OFF     = 7,
    DATA_WAVE               = 8,
    DATA_TRALL_VS_ULTRAXION = 9,
    BOSS_SPINE_OF_DEATHWING = 10,

    MAX_ENCOUNTER           = 11,
};

enum Data
{
    DATA_MORCHOK,
	DATA_ULTRAXION,
    DATA_BLOOD,
    DATA_DAMAGE_DEATHWING,
    DATA_ATTACK_DEATHWING,
    DATA_KOHCROM_JUMP,
    DATA_MORCHOK_JUMP,
    // Was 7 == DATA_PORTALS_ON_OFF: Morchok's SetData(DATA_KOHCROM_HEALTH, hp)
    // was routed into the instance's portal state. Moved out of the boss-index range.
    DATA_KOHCROM_HEALTH     = 1002,
    DATA_ULTRAXION_SUMMONED = 1000,
    DATA_ULTRAXION_GAUNTLET_KILLS = 1001,
	DATA_LESSER_CACHE_10N = 210160,
    DATA_LESSER_CACHE_25N = 210161,
    DATA_LESSER_CACHE_10H = 210162,
    DATA_LESSER_CACHE_25H = 210163,
};

enum GameObject_
{
    GO_ULTRAXION_LOOT_10N = 210160,
    GO_ULTRAXION_LOOT_25N = 210161,
    GO_ULTRAXION_LOOT_10H = 210162,
    GO_ULTRAXION_LOOT_25H = 210163,
    GO_DEATHWING_LOOT_10N = 209894,
    GO_DEATHWING_LOOT_25N = 209895,
    GO_DEATHWING_LOOT_10H = 209896,
    GO_DEATHWING_LOOT_25H = 209897,
    // Spine of Deathwing loot chests (custom ids)
    GO_SPINE_LOOT_10N     = 912101,
    GO_SPINE_LOOT_25N     = 912102,
    GO_SPINE_LOOT_10H     = 912103,
    GO_SPINE_LOOT_25H     = 912104,
};

enum Spell_aspect
{
    LAST_DEFENDER_OF_AZEROTH = 106080,
    TIMELOOP                 = 105984,
    SOURCE_OF_MAGIC          = 105903,
    ESSENCE_OF_DREAMS        = 105900,
    GIFT_OF_LIFE             = 105896,
};

enum Creatures
{
    NPC_MORCHOK      = 55265,
    NPC_WARLORD      = 55308,
    NPC_UNSLEEPING   = 55312,
    NPC_HAGARA       = 55689,
    NPC_ULTRAXION    = 55294,
    NPC_WARMASTER    = 56427,
    NPC_DEATHWING_1  = 56173,
    NPC_DEATHWING_2  = 0,

    NPC_MAELSTROM_ALEXSTRASZA = 56099,
    NPC_MAELSTROM_TRALL       = 56103,
    NPC_MAELSTROM_KALECGOS    = 56101,
    NPC_MAELSTROM_YSERA       = 56100,
    NPC_MAELSTROM_NOZDORMY    = 56102,

    NPC_ARM_TENTACLE_1     = 56167,
    NPC_ARM_TENTACLE_2     = 56846,
    NPC_WING_TENTACLE_1    = 56168,
    NPC_WING_TENTACLE_2    = 57972,
    NPC_MYTATED_CORRUPTION = 56471,

    NPC_EIENDORMI                 = 57288,
    NPC_SPHERE                    = 55334,
    NPC_EYE_1                     = 55416,
    NPC_EYE_2                     = 57875,
    NPC_SCOURGE_1                 = 55417,
    NPC_SCOURGE_2                 = 57877,
    NPC_CLAW_1                    = 55418,
    NPC_CLAW_2                    = 57890,
    NPC_TENTACLE_TOSS             = 57836,

    NPC_FORZEN_BINDIG_CRYSTAL     = 56136,
    NPC_CRYSTAL_CONDUCTOR         = 56165,
    NPC_BOUND_LIGHTNING_ELEMENTAL = 56700,
    NPC_ICE_WAVE                  = 56104,
    NPC_ICICLE                    = 48916,
    NPC_TWILIGHT_ELITE_SLAYER     = 56848,
    NPC_TWILIGHT_ELITE_DREADBLADE = 56854,

    NPC_TRALL_VS_ULTRAXION = 56667,
    NPC_ALEXSTRASZA        = 56630,
    NPC_YSERA              = 56665,
    NPC_NOZDORMU           = 56666,
    NPC_ASPECT_OF_MAGIC    = 56664,

    NPC_PORTAL                            = 57328,

    NPC_CORRUPTION_PARASITE = 57479,
    NPC_CONGEALING_BLOOD    = 57798,
    NPC_ELEMENTIUM_FRAGMENT = 56724,
    NPC_ELEMENTIUM_TERROR   = 56710,
    NPC_KOHCROM             = 57773,
	
	NPC_THRALL_1                         = 56667,
	NPC_YSERA_THE_AWAKENED               = 56665,
	NPC_ALEXTRASZA_THE_LIFE_BINDER       = 56630,
	NPC_NOZDORMU_THE_TIMELESS_ONE        = 56666,
	NPC_KALECGOS                         = 56664,

    // Skyfire / progression
    NPC_SKY_CAPTAIN_SWAYZE        = 55870, // [R] unverified - the SQL patch matches by name as well

    // Spine of Deathwing
    NPC_SPINE_DEATHWING           = 53879, // controller
    NPC_CORRUPTION                = 56161, // was 53891; run spine_phases_v4.sql (it clones the template to 56161)
    NPC_HIDEOUS_AMALGAMATION      = 53890,
    NPC_CORRUPTED_BLOOD           = 53889,
    NPC_BURNING_TENDONS_LEFT      = 56341,
    NPC_BURNING_TENDONS_RIGHT     = 56575,
    NPC_CORRUPTED_BLOOD_RESIDUE   = 912061, // custom
    NPC_NUCLEAR_BLAST_TRIGGER     = 912062, // custom

	NPC_PORTAL_WYRMREST_BASE             = 57882, // Portal - Travel to Wyrmrest Base
	NPC_PORTAL_ETERNITY                  = 57377, // Portal - Travel to the Eye of Eternity
	NPC_PORTAL_SKYFIRE                   = 57378, // Portal - Travel to the deck of The Skyfire
    NPC_PORTAL_WYRMREST_SUMMIT           = 57379, // Portal - Travel to Wyrmrest Summit
    NPC_PORTAL_MAELSTROM                 = 57443, // Portal - Travel to The Maelstrom

};

template<class AI>
CreatureAI* GetDragonSoulAI(Creature* creature)
{
    // Lenient on purpose: the strict ScriptId comparison returned NULL (= default AI, boss does
    // nothing) whenever instance_template.script of map 967 was not spelled exactly like
    // DSScriptName. Being inside a live instance with an instance script is enough.
    if (creature->GetInstanceScript())
        return new AI(creature);

    return NULL;
}


// =============================================================================================
//  THE MAELSTROM LANDING POINT  (one place for every script - edit ONLY here, then rebuild)
//  Landing point = the .gps position inside The Maelstrom (map 967, area 5893). To change it use
//  .gps in-game and paste X / Y / Z / O below.
// =============================================================================================
#define DS_MAELSTROM_X  (-12133.248f)
#define DS_MAELSTROM_Y  (12245.5625f)
#define DS_MAELSTROM_Z  (0.5f)
#define DS_MAELSTROM_O  (4.967f)

// --- progression helpers (defined in dragon_soul_teleport_and_transport.cpp) -------------
enum DragonSoulActions
{
    DS_ACTION_START_BLACKHORN = 1001,
};

class Player;
// teleports the player and every living group member within 150 yd to the same spot
bool DragonSoul_TeleportGroup(Player* player, float x, float y, float z, float o);
// single player long-range jump: loads the destination grid first, resets the phase, then teleports
bool DragonSoul_TeleportPlayer(Player* player, float x, float y, float z, float o);

// =============================================================================================
//  ENCOUNTER RESET SYSTEM (shared by every boss script)
//  instance->SetData(DATA_DS_RESET_ENCOUNTER, <boss id>) resets one encounter completely:
//  every summoned add / helper is removed, the boss is reset to full health at its post,
//  players lose the fight auras, the gossip NPC that starts the fight (Thrall, Swayze ...)
//  is reset and the boss state goes back to NOT_STARTED. The instance script also calls this
//  by itself when the whole raid is dead / released (wipe watchdog).
// =============================================================================================
enum DragonSoulReset
{
    DATA_DS_RESET_ENCOUNTER   = 1100,
    DS_ACTION_RESET_THRALL_GAUNTLET = 12,   // == ACTION_RESET_ULTRAXION_GAUNTLET in boss_ultraxion.cpp
    DS_NPC_ULTRAXION_GAUNTLET = 56305,      // == NPC_ULTRAXION_GAUNTLET in boss_ultraxion.cpp
    DS_WIPE_GRACE_MS          = 6000,       // everybody dead / released for this long = wipe
};

// Time portals (and every other portal) that appear after a boss kill stay until the instance is
// reset. TEMPSUMMON_MANUAL_DESPAWN = never expires. The instance script also re-creates them
// when the instance is loaded again after a restart.
#define DS_PORTAL_SUMMON_TYPE TEMPSUMMON_MANUAL_DESPAWN

#endif // DRAGON_SOUL_H_
