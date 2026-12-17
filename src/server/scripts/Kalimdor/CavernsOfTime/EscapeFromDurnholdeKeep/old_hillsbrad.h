/*
 * Old Hillsbrad Foothills (map 560) - shared definitions.
 * Rewritten for the WoWSource434 / DeathCore (4.3.4) script API.
 */

#ifndef DEF_OLD_HILLSBRAD_H
#define DEF_OLD_HILLSBRAD_H

// ---- Instance data ids (kept identical to the old header so other files keep compiling)
#define TYPE_BARREL_DIVERSION 1
#define TYPE_THRALL_EVENT     2
#define TYPE_THRALL_PART1     3   // Durnholde -> Skarloc
#define TYPE_THRALL_PART2     4   // Skarloc -> Tarren Mill
#define TYPE_THRALL_PART3     5   // Tarren Mill -> Inn (Taretha)
#define TYPE_THRALL_PART4     6   // Epoch Hunter
#define DATA_THRALL           7
#define DATA_TARETHA          8
#define DATA_EPOCH            9
// ---- new
#define DATA_DRAKE            10
#define DATA_SKARLOC          11
#define TYPE_DRAKE            12  // Lieutenant Drake state
#define DATA_BARREL_BURN      13  // SetData64: GUID of the barrel that was just lit
#define DATA_EVENT_RESET      14  // SetData: despawns every event spawn (called on fail)

#define WORLD_STATE_OH        2436

enum OHCreatures
{
    NPC_DRAKE           = 17848,
    NPC_SKARLOC         = 17862,
    NPC_THRALL          = 17876,
    NPC_EPOCH           = 18096,
    NPC_EROZION         = 18723,
    NPC_ARMORER         = 18764,
    NPC_TARETHA         = 18887,
    NPC_SKARLOC_MOUNT   = 18798
};

enum OHGameObjects
{
    GO_BARREL           = 182589,
    GO_ROARING_FLAME    = 182592,
    GO_THRALL_CELL_DOOR = 184393
};

enum OHQuests
{
    QUEST_OLD_HILLSBRAD     = 10282,
    QUEST_DIVERSION         = 29598,   // old (disabled) id 10283
    QUEST_DIVERSION_OLD     = 10283,
    QUEST_ESCAPE            = 29599,   // old (disabled) id 10284
    QUEST_ESCAPE_OLD        = 10284,
    NPC_CREDIT_BARRELS      = 20155,
    NPC_CREDIT_ESCAPE       = 20156,
    ITEM_INCENDIARY_BOMBS   = 25853
};

// API-casing independent helper (isAlive / IsAlive differ between 4.3.4 forks)
#include "Unit.h"
inline bool OH_IsAlive(Unit const* unit)
{
    return unit && unit->GetHealth() > 0 && !unit->HasUnitState(UNIT_STATE_DIED);
}

#endif
