#ifndef KEYSTONE_ITEM_CATALOG_H
#define KEYSTONE_ITEM_CATALOG_H

#include "Common.h"

// Server-side Cataclysm 4.3.4 Keystone catalogue.
// 1007000 is the legacy generic pilot key; new keys use one entry per map/level.
static uint32 const KEYSTONE_LEGACY_ITEM_ENTRY = 1007000;
static uint32 const KEYSTONE_FIRST_CATALOG_ITEM_ENTRY = 1007001;
static uint8 const KEYSTONE_LEVEL_MIN = 2;
static uint8 const KEYSTONE_LEVEL_MAX = 20;
static uint16 const KEYSTONE_MAP_BLACKROCK_CAVERNS = 645;
static uint16 const KEYSTONE_MAP_STONECORE = 725;
static uint16 const KEYSTONE_MAP_VORTEX_PINNACLE = 657;

inline uint32 KeystoneGetItemEntry(uint16 mapId, uint8 level)
{
    if (level < KEYSTONE_LEVEL_MIN || level > KEYSTONE_LEVEL_MAX)
        return 0;

    uint32 dungeonOffset = 0;
    if (mapId == KEYSTONE_MAP_BLACKROCK_CAVERNS)
        dungeonOffset = 0;
    else if (mapId == KEYSTONE_MAP_STONECORE)
        dungeonOffset = 19;
    else if (mapId == KEYSTONE_MAP_VORTEX_PINNACLE)
        dungeonOffset = 38;
    else
        return 0;

    return KEYSTONE_FIRST_CATALOG_ITEM_ENTRY + dungeonOffset + uint32(level - KEYSTONE_LEVEL_MIN);
}

inline bool KeystoneDecodeItemEntry(uint32 entry, uint16& mapId, uint8& level)
{
    if (entry < KEYSTONE_FIRST_CATALOG_ITEM_ENTRY ||
        entry >= KEYSTONE_FIRST_CATALOG_ITEM_ENTRY + 57)
        return false;

    uint32 const offset = entry - KEYSTONE_FIRST_CATALOG_ITEM_ENTRY;
    if (offset < 19)
        mapId = KEYSTONE_MAP_BLACKROCK_CAVERNS;
    else if (offset < 38)
        mapId = KEYSTONE_MAP_STONECORE;
    else
        mapId = KEYSTONE_MAP_VORTEX_PINNACLE;
    level = uint8(KEYSTONE_LEVEL_MIN + (offset % 19));
    return true;
}

inline char const* KeystoneGetDungeonName(uint16 mapId)
{
    if (mapId == KEYSTONE_MAP_BLACKROCK_CAVERNS)
        return "Blackrock Caverns";
    if (mapId == KEYSTONE_MAP_STONECORE)
        return "The Stonecore";
    if (mapId == KEYSTONE_MAP_VORTEX_PINNACLE)
        return "The Vortex Pinnacle";
    return "Unknown Dungeon";
}

inline bool KeystoneIsCatalogItem(uint32 entry)
{
    uint16 mapId = 0;
    uint8 level = 0;
    return KeystoneDecodeItemEntry(entry, mapId, level);
}

#endif
