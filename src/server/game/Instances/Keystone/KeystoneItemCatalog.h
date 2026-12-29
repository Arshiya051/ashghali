#ifndef KEYSTONE_ITEM_CATALOG_H
#define KEYSTONE_ITEM_CATALOG_H

#include "Common.h"

// Cataclysm 4.3.4 five-player dungeon catalogue.
// Keep the original three pilot ranges stable: existing item IDs must not
// decode to a different dungeon after this catalogue is expanded.
static uint32 const KEYSTONE_LEGACY_ITEM_ENTRY = 1007000;
static uint32 const KEYSTONE_FIRST_CATALOG_ITEM_ENTRY = 1007001;
static uint8 const KEYSTONE_LEVEL_MIN = 2;
static uint8 const KEYSTONE_LEVEL_MAX = 25;
// Preserve the deployed +2..+20 item-entry layout. New +21..+25 keys use
// a separate appended range so existing physical items never change identity.
static uint32 const KEYSTONE_LEGACY_LEVEL_COUNT = 19;
static uint32 const KEYSTONE_EXTENDED_LEVEL_COUNT = 5;
static uint32 const KEYSTONE_SUPPORTED_DUNGEON_COUNT = 14;
static uint32 const KEYSTONE_LEGACY_ITEM_COUNT =
    KEYSTONE_LEGACY_LEVEL_COUNT * KEYSTONE_SUPPORTED_DUNGEON_COUNT;
static uint32 const KEYSTONE_CATALOG_ITEM_COUNT =
    KEYSTONE_LEGACY_ITEM_COUNT +
    KEYSTONE_EXTENDED_LEVEL_COUNT * KEYSTONE_SUPPORTED_DUNGEON_COUNT;

// Original pilot maps (645, 725, 657) retain offsets 0, 19 and 38.
// Additional Cataclysm 5-player dungeons follow those ranges.
static uint16 const KEYSTONE_MAP_BLACKROCK_CAVERNS = 645;
static uint16 const KEYSTONE_MAP_STONECORE = 725;
static uint16 const KEYSTONE_MAP_VORTEX_PINNACLE = 657;

inline uint16 KeystoneGetSupportedMap(uint32 index)
{
    static uint16 const maps[KEYSTONE_SUPPORTED_DUNGEON_COUNT] =
    {
        645, // Blackrock Caverns
        725, // The Stonecore
        657, // The Vortex Pinnacle
        33,  // Shadowfang Keep
        36,  // The Deadmines
        568, // Zul'Aman
        643, // Throne of the Tides
        644, // Halls of Origination
        670, // Grim Batol
        755, // Lost City of the Tol'vir
        859, // Zul'Gurub
        938, // End Time
        939, // Well of Eternity
        940  // Hour of Twilight
    };

    return index < KEYSTONE_SUPPORTED_DUNGEON_COUNT ? maps[index] : 0;
}

inline bool KeystoneGetDungeonOffset(uint16 mapId, uint32& offset)
{
    for (uint32 i = 0; i < KEYSTONE_SUPPORTED_DUNGEON_COUNT; ++i)
        if (KeystoneGetSupportedMap(i) == mapId)
        {
            offset = i * KEYSTONE_LEGACY_LEVEL_COUNT;
            return true;
        }

    return false;
}

inline bool KeystoneIsSupportedDungeon(uint16 mapId)
{
    uint32 offset = 0;
    return KeystoneGetDungeonOffset(mapId, offset);
}

inline uint32 KeystoneGetItemEntry(uint16 mapId, uint8 level)
{
    if (level < KEYSTONE_LEVEL_MIN || level > KEYSTONE_LEVEL_MAX)
        return 0;

    uint32 dungeonOffset = 0;
    if (!KeystoneGetDungeonOffset(mapId, dungeonOffset))
        return 0;

    if (level <= 20)
        return KEYSTONE_FIRST_CATALOG_ITEM_ENTRY + dungeonOffset +
            uint32(level - KEYSTONE_LEVEL_MIN);

    uint32 const dungeonIndex = dungeonOffset / KEYSTONE_LEGACY_LEVEL_COUNT;
    return KEYSTONE_FIRST_CATALOG_ITEM_ENTRY + KEYSTONE_LEGACY_ITEM_COUNT +
        dungeonIndex * KEYSTONE_EXTENDED_LEVEL_COUNT + uint32(level - 21);
}

inline bool KeystoneDecodeItemEntry(uint32 entry, uint16& mapId, uint8& level)
{
    if (entry < KEYSTONE_FIRST_CATALOG_ITEM_ENTRY ||
        entry >= KEYSTONE_FIRST_CATALOG_ITEM_ENTRY + KEYSTONE_CATALOG_ITEM_COUNT)
        return false;

    uint32 const offset = entry - KEYSTONE_FIRST_CATALOG_ITEM_ENTRY;
    if (offset < KEYSTONE_LEGACY_ITEM_COUNT)
    {
        uint32 const dungeonIndex = offset / KEYSTONE_LEGACY_LEVEL_COUNT;
        mapId = KeystoneGetSupportedMap(dungeonIndex);
        level = uint8(KEYSTONE_LEVEL_MIN + (offset % KEYSTONE_LEGACY_LEVEL_COUNT));
        return mapId != 0;
    }

    uint32 const extendedOffset = offset - KEYSTONE_LEGACY_ITEM_COUNT;
    uint32 const dungeonIndex = extendedOffset / KEYSTONE_EXTENDED_LEVEL_COUNT;
    if (dungeonIndex >= KEYSTONE_SUPPORTED_DUNGEON_COUNT)
        return false;

    mapId = KeystoneGetSupportedMap(dungeonIndex);
    level = uint8(21 + (extendedOffset % KEYSTONE_EXTENDED_LEVEL_COUNT));
    return mapId != 0;
}

inline char const* KeystoneGetDungeonName(uint16 mapId)
{
    switch (mapId)
    {
        case 645: return "Blackrock Caverns";
        case 725: return "The Stonecore";
        case 657: return "The Vortex Pinnacle";
        case 33:  return "Shadowfang Keep";
        case 36:  return "The Deadmines";
        case 568: return "Zul'Aman";
        case 643: return "Throne of the Tides";
        case 644: return "Halls of Origination";
        case 670: return "Grim Batol";
        case 755: return "Lost City of the Tol'vir";
        case 859: return "Zul'Gurub";
        case 938: return "End Time";
        case 939: return "Well of Eternity";
        case 940: return "Hour of Twilight";
        default:  return "Unknown Dungeon";
    }
}

inline bool KeystoneIsCatalogItem(uint32 entry)
{
    uint16 mapId = 0;
    uint8 level = 0;
    return KeystoneDecodeItemEntry(entry, mapId, level);
}

inline uint8 KeystoneGetDepletedLevel(uint8 level)
{
    return level > KEYSTONE_LEVEL_MIN
        ? uint8(level - 1) : KEYSTONE_LEVEL_MIN;
}

inline uint32 KeystoneGetRewardLootTemplateId(uint16 mapId, uint8 level)
{
    if (level < 2 || level > 25)
        return 0;

    uint32 dungeonIndex = 0;
    switch (mapId)
    {
        case 33:  dungeonIndex = 0; break;  // Shadowfang Keep
        case 36:  dungeonIndex = 1; break;  // The Deadmines
        case 568: dungeonIndex = 2; break;  // Zul'Aman
        case 643: dungeonIndex = 3; break;  // Throne of the Tides
        case 644: dungeonIndex = 4; break;  // Halls of Origination
        case 645: dungeonIndex = 5; break;  // Blackrock Caverns
        case 657: dungeonIndex = 6; break;  // The Vortex Pinnacle
        case 670: dungeonIndex = 7; break;  // Grim Batol
        case 725: dungeonIndex = 8; break;  // The Stonecore
        case 755: dungeonIndex = 9; break;  // Lost City of the Tol'vir
        case 939: dungeonIndex = 10; break; // Well of Eternity
        default: return 0;
    }

    // Keep the original +2..+5 pool IDs stable. +6..+10 use a separate
    // contiguous block of 55 pools (11 supported dungeons x 5 tiers).
    if (level <= 5)
        return 16000000 + dungeonIndex * 4 + uint32(level - 2);

    if (level <= 10)
        return 16000044 + dungeonIndex * 5 + uint32(level - 6);

    if (level <= 15)
        return 16000099 + dungeonIndex * 5 + uint32(level - 11);

    // +16..+25: 10 contiguous reward pools per supported reward dungeon.
    return 16000154 + dungeonIndex * 10 + uint32(level - 16);
}

#endif
