#include "ScriptPCH.h"
#include "Keystone/KeystoneDebugLog.h"
#include "Keystone/KeystoneItemCatalog.h"

#include "DatabaseEnv.h"
#include "LFGMgr.h"
#include "Item.h"
#include "Player.h"
#include "WorldSession.h"
#include "Util.h"

#include <sstream>
#include <vector>

namespace
{
    uint32 const KEYSTONE_NPC_ACTION_DUNGEON_BASE = 300000;
    uint32 const KEYSTONE_NPC_ACTION_RESTORE = GOSSIP_ACTION_INFO_DEF + 3;
    uint32 const KEYSTONE_NPC_ACTION_CLAIM = GOSSIP_ACTION_INFO_DEF + 4;
    uint32 const KEYSTONE_NPC_ACTION_REROLL = GOSSIP_ACTION_INFO_DEF + 5;
    uint32 const KEYSTONE_NPC_ACTION_DELEVEL = GOSSIP_ACTION_INFO_DEF + 6;

    struct KeystoneStewardDungeon
    {
        uint16 mapId;
        char const* name;
    };

    // The three excluded/problematic dungeons (859, 938, 940) deliberately
    // remain out of the player-facing selection list.
    KeystoneStewardDungeon const KeystoneStewardDungeons[] =
    {
        { 645, "Blackrock Caverns" },
        { 725, "The Stonecore" },
        { 657, "The Vortex Pinnacle" },
        { 33,  "Shadowfang Keep" },
        { 36,  "The Deadmines" },
        { 568, "Zul'Aman" },
        { 643, "Throne of the Tides" },
        { 644, "Halls of Origination" },
        { 670, "Grim Batol" },
        { 755, "Lost City of the Tol'vir" },
        { 939, "Well of Eternity" }
    };

    bool IsKeystoneStewardDungeon(uint16 mapId)
    {
        for (uint32 i = 0; i < sizeof(KeystoneStewardDungeons) / sizeof(KeystoneStewardDungeons[0]); ++i)
            if (KeystoneStewardDungeons[i].mapId == mapId)
                return true;

        return false;
    }

    Item* FindRegisteredKeystoneItem(Player* player, uint32 itemGuid)
    {
        if (!player || !itemGuid)
            return NULL;

        return player->GetItemByGuid(MAKE_NEW_GUID(itemGuid, 0, HIGHGUID_ITEM));
    }

    Item* FindAnyKeystoneItem(Player* player)
    {
        if (!player)
            return NULL;

        for (uint32 entry = KEYSTONE_FIRST_CATALOG_ITEM_ENTRY;
            entry < KEYSTONE_FIRST_CATALOG_ITEM_ENTRY + KEYSTONE_CATALOG_ITEM_COUNT; ++entry)
        {
            if (!player->GetItemCount(entry, true))
                continue;

            Item* item = player->GetItemByEntry(entry);
            if (item && KeystoneIsCatalogItem(entry))
                return item;
        }

        if (player->GetItemCount(KEYSTONE_LEGACY_ITEM_ENTRY, true))
            return player->GetItemByEntry(KEYSTONE_LEGACY_ITEM_ENTRY);

        return NULL;
    }

    bool CreateOrRestoreKeystone(Player* player, uint16 mapId, uint8 level,
        uint32 oldItemGuid, bool depleted)
    {
        if (!player)
            return false;

        uint32 const entry = KeystoneGetItemEntry(mapId, level);
        if (!entry)
            return false;

        Item* keyItem = FindRegisteredKeystoneItem(player, oldItemGuid);
        if (keyItem)
        {
            keyItem->SetEntry(entry);
            keyItem->SetState(ITEM_CHANGED, player);
            player->SaveToDB();
            return true;
        }

        if (!player->AddItem(entry, 1))
        {
            player->GetSession()->SendNotification("Your inventory cannot hold the restored Keystone.");
            return false;
        }

        keyItem = player->GetItemByEntry(entry);
        if (!keyItem || keyItem->GetOwnerGUID() != player->GetGUID())
        {
            player->DestroyItemCount(entry, 1, true);
            player->SaveToDB();
            player->GetSession()->SendNotification("The Keystone item could not be created.");
            return false;
        }

        player->SaveToDB();

        CharacterDatabase.DirectPExecute(
            "UPDATE character_keystone SET item_guid = %u "
            "WHERE guid = %u AND item_guid = %u AND map_id = %u "
            "AND keystone_level = %u AND is_depleted = %u AND active_run_id IS NULL",
            keyItem->GetGUIDLow(), player->GetGUIDLow(), oldItemGuid,
            uint32(mapId), uint32(level), depleted ? 1 : 0);

        QueryResult verify = CharacterDatabase.PQuery(
            "SELECT item_guid FROM character_keystone "
            "WHERE guid = %u AND item_guid = %u AND map_id = %u "
            "AND keystone_level = %u AND is_depleted = %u AND active_run_id IS NULL",
            player->GetGUIDLow(), keyItem->GetGUIDLow(),
            uint32(mapId), uint32(level), depleted ? 1 : 0);

        if (!verify)
        {
            player->DestroyItemCount(entry, 1, true);
            player->SaveToDB();
            player->GetSession()->SendNotification("The saved Keystone could not be safely restored.");
            return false;
        }

        return true;
    }

    void ClearRecoveredKeystoneLockout(Player* player, uint16 mapId)
    {
        if (!player || !mapId)
            return;

        // Clear this character's in-memory bind for this map at every
        // difficulty. Never touch another dungeon's bind or group-wide saves.
        for (uint8 difficultyIndex = 0; difficultyIndex < MAX_DIFFICULTY; ++difficultyIndex)
        {
            Difficulty const difficulty = Difficulty(difficultyIndex);
            Player::BoundInstancesMap& binds = player->GetBoundInstances(difficulty);
            if (binds.find(mapId) != binds.end())
                player->UnbindInstance(mapId, difficulty, false);
        }

        // Also remove an offline/stale database row for this character and
        // map, but only when its instance record identifies the same dungeon.
        CharacterDatabase.DirectPExecute(
            "DELETE ci FROM character_instance ci "
            "INNER JOIN instance i ON i.id = ci.instance "
            "WHERE ci.guid = %u AND i.map = %u",
            player->GetGUIDLow(), uint32(mapId));
    }

    bool GrantInitialKeystone(Player* player, uint16 requestedMap)
    {
        uint32 const selectedEntry = KeystoneGetItemEntry(requestedMap, KEYSTONE_LEVEL_MIN);
        if (!player || !IsKeystoneStewardDungeon(requestedMap) || !selectedEntry)
            return false;

        QueryResult existing = CharacterDatabase.PQuery(
            "SELECT item_guid FROM character_keystone WHERE guid = %u", player->GetGUIDLow());
        if (existing)
        {
            player->GetSession()->SendNotification("You already have a Keystone. Use restore or the daily random change option.");
            return false;
        }

        QueryResult itemReady = WorldDatabase.PQuery(
            "SELECT i.entry FROM item_template i "
            "INNER JOIN item_script_names s ON s.Id = i.entry "
            "WHERE i.entry = %u AND s.ScriptName = 'item_keystone_pilot'",
            selectedEntry);

        if (!itemReady)
        {
            player->GetSession()->SendNotification(
                "The Keystone +2 item or its script binding is missing for this dungeon. Please contact a Game Master.");
            return false;
        }

        QueryResult enabled = CharacterDatabase.PQuery(
            "SELECT map_id FROM keystone_dungeon_config WHERE map_id = %u AND enabled = 1",
            uint32(requestedMap));

        if (!enabled)
        {
            player->GetSession()->SendNotification("This Keystone dungeon is not currently enabled.");
            return false;
        }

        uint16 mapId = requestedMap;
        uint8 level = KEYSTONE_LEVEL_MIN;
        Item* keyItem = FindAnyKeystoneItem(player);

        if (!keyItem)
        {
            uint32 const entry = selectedEntry;
            if (!player->AddItem(entry, 1))
            {
                player->GetSession()->SendNotification("Your inventory cannot hold a Keystone.");
                return false;
            }
            keyItem = player->GetItemByEntry(entry);
        }
        else
        {
            uint32 const entry = selectedEntry;
            keyItem->SetEntry(entry);
            keyItem->SetState(ITEM_CHANGED, player);
        }

        if (!keyItem || keyItem->GetOwnerGUID() != player->GetGUID())
            return false;

        player->SaveToDB();
        CharacterDatabase.DirectPExecute(
            "INSERT INTO character_keystone "
            "(guid, item_guid, map_id, keystone_level, is_depleted, active_run_id) "
            "VALUES (%u, %u, %u, %u, 0, NULL)",
            player->GetGUIDLow(), keyItem->GetGUIDLow(), uint32(mapId), uint32(level));

        QueryResult verify = CharacterDatabase.PQuery(
            "SELECT item_guid FROM character_keystone "
            "WHERE guid = %u AND item_guid = %u AND map_id = %u AND keystone_level = %u",
            player->GetGUIDLow(), keyItem->GetGUIDLow(), uint32(mapId), uint32(level));

        if (!verify)
        {
            player->GetSession()->SendNotification("The Keystone could not be registered. Please contact a Game Master.");
            return false;
        }

        player->GetSession()->SendNotification(
            "Keystone +%u for %s (Pars-WoW) received. Enter the matching Heroic dungeon with a party of five and use it.",
            uint32(level), KeystoneGetDungeonName(mapId));
        return true;
    }
}


    uint32 GetKeystoneRerollCountToday(uint32 guid)
    {
        QueryResult count = CharacterDatabase.PQuery(
            "SELECT IF(last_reroll_date = CURDATE(), rerolls_today, 0) "
            "FROM character_keystone_daily_actions WHERE guid = %u", guid);
        return count ? count->Fetch()[0].GetUInt32() : 0;
    }

    uint32 GetKeystoneRerollCost(uint32 guid)
    {
        uint32 const used = GetKeystoneRerollCountToday(guid);
        if (used == 0)
            return 0;
        if (used == 1)
            return 1000;
        if (used == 2)
            return 5000;
        return 10000;
    }

    bool RerollKeystoneDungeon(Player* player)
    {
        if (!player)
            return false;

        QueryResult stored = CharacterDatabase.PQuery(
            "SELECT item_guid, map_id, keystone_level, is_depleted, active_run_id "
            "FROM character_keystone WHERE guid = %u", player->GetGUIDLow());
        if (!stored)
        {
            player->GetSession()->SendNotification("Choose your first Keystone +2 before using the dungeon change.");
            return false;
        }

        Field* fields = stored->Fetch();
        uint32 const itemGuid = fields[0].GetUInt32();
        uint16 const currentMap = fields[1].GetUInt16();
        uint8 const level = fields[2].GetUInt8();
        uint8 const depleted = fields[3].GetUInt8();
        if (!fields[4].IsNull())
        {
            player->GetSession()->SendNotification("Your Keystone is reserved by an active run and cannot be changed.");
            return false;
        }

        Item* keyItem = FindRegisteredKeystoneItem(player, itemGuid);
        if (!keyItem)
        {
            player->GetSession()->SendNotification("Your saved Keystone is not in your bags. Restore it first.");
            return false;
        }

        uint32 const cost = GetKeystoneRerollCost(player->GetGUIDLow());
        uint32 const copperCost = cost * 10000;
        if (player->GetMoney() < copperCost)
        {
            player->GetSession()->SendNotification(
                "Changing your Keystone costs %u gold. You do not have enough gold.", cost);
            return false;
        }

        QueryResult candidates = CharacterDatabase.PQuery(
            "SELECT map_id FROM keystone_dungeon_config "
            "WHERE enabled = 1 AND map_id IN (645, 725, 657, 33, 36, 568, 643, 644, 670, 755, 939) "
            "AND map_id <> %u ORDER BY map_id", uint32(currentMap));

        std::vector<uint16> maps;
        if (candidates)
            do
            {
                uint16 mapId = candidates->Fetch()[0].GetUInt16();
                if (IsKeystoneStewardDungeon(mapId) && KeystoneGetItemEntry(mapId, level))
                    maps.push_back(mapId);
            }
            while (candidates->NextRow());

        if (maps.empty())
        {
            player->GetSession()->SendNotification("No other enabled dungeon is available for a random Keystone change.");
            return false;
        }

        uint16 const newMap = maps[urand(0, uint32(maps.size() - 1))];
        uint32 const newEntry = KeystoneGetItemEntry(newMap, level);
        QueryResult itemReady = WorldDatabase.PQuery(
            "SELECT i.entry FROM item_template i "
            "INNER JOIN item_script_names s ON s.Id = i.entry "
            "WHERE i.entry = %u AND s.ScriptName = 'item_keystone_pilot'",
            newEntry);
        if (!itemReady)
        {
            player->GetSession()->SendNotification("The random Keystone item or script binding is missing. No change was made.");
            return false;
        }

        uint32 const oldEntry = keyItem->GetEntry();
        keyItem->SetEntry(newEntry);
        keyItem->SetState(ITEM_CHANGED, player);
        player->SaveToDB();

        CharacterDatabase.DirectPExecute(
            "UPDATE character_keystone SET map_id = %u, is_depleted = %u "
            "WHERE guid = %u AND item_guid = %u AND active_run_id IS NULL",
            uint32(newMap), uint32(depleted), player->GetGUIDLow(), itemGuid);

        QueryResult verify = CharacterDatabase.PQuery(
            "SELECT item_guid FROM character_keystone "
            "WHERE guid = %u AND item_guid = %u AND map_id = %u "
            "AND keystone_level = %u AND is_depleted = %u AND active_run_id IS NULL",
            player->GetGUIDLow(), itemGuid, uint32(newMap), uint32(level), uint32(depleted));
        if (!verify)
        {
            keyItem->SetEntry(oldEntry);
            keyItem->SetState(ITEM_CHANGED, player);
            player->SaveToDB();
            player->GetSession()->SendNotification("The random change could not be saved. Your previous Keystone was restored.");
            return false;
        }

        if (copperCost)
            player->ModifyMoney(-int32(copperCost));

        CharacterDatabase.DirectPExecute(
            "INSERT INTO character_keystone_daily_actions (guid, last_reroll_date, rerolls_today) "
            "VALUES (%u, CURDATE(), 1) "
            "ON DUPLICATE KEY UPDATE "
            "rerolls_today = IF(last_reroll_date = CURDATE(), rerolls_today + 1, 1), "
            "last_reroll_date = CURDATE()",
            player->GetGUIDLow());

        player->GetSession()->SendNotification(
            "Your Keystone was changed to %s +%u. Cost: %u gold. Daily changes: %u.",
            KeystoneGetDungeonName(newMap), uint32(level), cost,
            GetKeystoneRerollCountToday(player->GetGUIDLow()));
        return true;
    }

    bool LowerKeystoneLevel(Player* player)
    {
        if (!player)
            return false;

        QueryResult stored = CharacterDatabase.PQuery(
            "SELECT item_guid, map_id, keystone_level, active_run_id "
            "FROM character_keystone WHERE guid = %u", player->GetGUIDLow());
        if (!stored)
        {
            player->GetSession()->SendNotification("You do not have a registered Keystone.");
            return false;
        }

        Field* fields = stored->Fetch();
        uint32 const itemGuid = fields[0].GetUInt32();
        uint16 const mapId = fields[1].GetUInt16();
        uint8 const oldLevel = fields[2].GetUInt8();
        if (!fields[3].IsNull())
        {
            player->GetSession()->SendNotification("You cannot lower a Keystone while its run is active.");
            return false;
        }
        if (oldLevel <= KEYSTONE_LEVEL_MIN)
        {
            player->GetSession()->SendNotification("Keystone +2 is the minimum level.");
            return false;
        }

        Item* keyItem = FindRegisteredKeystoneItem(player, itemGuid);
        if (!keyItem)
        {
            player->GetSession()->SendNotification("Your Keystone item is missing. Restore it before lowering its level.");
            return false;
        }

        uint8 const newLevel = uint8(oldLevel - 1);
        uint32 const newEntry = KeystoneGetItemEntry(mapId, newLevel);
        if (!newEntry)
        {
            player->GetSession()->SendNotification("The lower Keystone item is not configured for this dungeon.");
            return false;
        }

        QueryResult itemReady = WorldDatabase.PQuery(
            "SELECT i.entry FROM item_template i "
            "INNER JOIN item_script_names s ON s.Id = i.entry "
            "WHERE i.entry = %u AND s.ScriptName = 'item_keystone_pilot'", newEntry);
        if (!itemReady)
        {
            player->GetSession()->SendNotification("The lower Keystone item template is missing. No change was made.");
            return false;
        }

        uint32 const oldEntry = keyItem->GetEntry();
        keyItem->SetEntry(newEntry);
        keyItem->SetState(ITEM_CHANGED, player);
        player->SaveToDB();

        CharacterDatabase.DirectPExecute(
            "UPDATE character_keystone SET keystone_level = %u, is_depleted = 0 "
            "WHERE guid = %u AND item_guid = %u AND keystone_level = %u "
            "AND active_run_id IS NULL",
            uint32(newLevel), player->GetGUIDLow(), itemGuid, uint32(oldLevel));

        QueryResult verify = CharacterDatabase.PQuery(
            "SELECT item_guid FROM character_keystone "
            "WHERE guid = %u AND item_guid = %u AND map_id = %u "
            "AND keystone_level = %u AND is_depleted = 0 AND active_run_id IS NULL",
            player->GetGUIDLow(), itemGuid, uint32(mapId), uint32(newLevel));
        if (!verify)
        {
            keyItem->SetEntry(oldEntry);
            keyItem->SetState(ITEM_CHANGED, player);
            player->SaveToDB();
            player->GetSession()->SendNotification("Keystone downgrade failed; your previous item was restored.");
            return false;
        }

        player->GetSession()->SendNotification(
            "Your Keystone has been lowered by one level: %s +%u. It is ready to use.",
            KeystoneGetDungeonName(mapId), uint32(newLevel));
        return true;
    }

void AddKeystoneDungeonOptions(Player* player)
{
    if (!player)
        return;

    QueryResult enabledDungeons = CharacterDatabase.PQuery(
        "SELECT map_id FROM keystone_dungeon_config "
        "WHERE enabled = 1 AND map_id IN (645, 725, 657, 33, 36, 568, 643, 644, 670, 755, 939) "
        "ORDER BY FIELD(map_id, 645, 725, 657, 33, 36, 568, 643, 644, 670, 755, 939)");

    uint32 shown = 0;
    if (enabledDungeons)
    {
        do
        {
            uint16 mapId = enabledDungeons->Fetch()[0].GetUInt16();
            if (!IsKeystoneStewardDungeon(mapId))
                continue;

            std::ostringstream label;
            label << "Choose " << KeystoneGetDungeonName(mapId) << " - Keystone +2";
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, label.str(),
                GOSSIP_SENDER_MAIN, KEYSTONE_NPC_ACTION_DUNGEON_BASE + uint32(mapId));
            ++shown;
        }
        while (enabledDungeons->NextRow());
    }

    if (!shown)
        player->GetSession()->SendNotification(
            "No Keystone +2 dungeons are currently enabled. Please contact a Game Master.");
}

class npc_keystone_steward : public CreatureScript
{
public:
    npc_keystone_steward() : CreatureScript("npc_keystone_steward") { }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        KeystoneDebugLog("steward", "OnGossipHello player=%u npc=%u",
            player ? player->GetGUIDLow() : 0, creature ? creature->GetEntry() : 0);

        if (!player || !creature)
            return false;

        QueryResult pendingReward = CharacterDatabase.PQuery(
            "SELECT map_id, keystone_level, is_depleted "
            "FROM keystone_pending_rewards WHERE character_guid = %u",
            player->GetGUIDLow());

        if (pendingReward)
        {
            Field* pendingFields = pendingReward->Fetch();
            uint16 pendingMap = pendingFields[0].GetUInt16();
            uint8 pendingLevel = pendingFields[1].GetUInt8();
            player->GetSession()->SendNotification(
                "You have a pending Keystone reward: %s +%u.",
                KeystoneGetDungeonName(pendingMap),
                uint32(pendingLevel));
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT,
                "Claim my pending Keystone reward",
                GOSSIP_SENDER_MAIN, KEYSTONE_NPC_ACTION_CLAIM);
        }

        QueryResult currentKey = CharacterDatabase.PQuery(
            "SELECT item_guid, map_id, keystone_level, is_depleted, active_run_id "
            "FROM character_keystone WHERE guid = %u", player->GetGUIDLow());

        if (currentKey)
        {
            Field* fields = currentKey->Fetch();
            uint32 itemGuid = fields[0].GetUInt32();
            uint16 mapId = fields[1].GetUInt16();
            uint8 level = fields[2].GetUInt8();
            bool depleted = fields[3].GetUInt8() != 0;
            bool active = !fields[4].IsNull();

            player->GetSession()->SendNotification(
                "Your current Keystone: %s +%u (Pars-WoW)%s.",
                KeystoneGetDungeonName(mapId),
                uint32(level), depleted ? " (Depleted)" : "");

            Item* item = FindRegisteredKeystoneItem(player, itemGuid);
            if (!active)
            {
                player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT,
                    depleted ? "Recover / reforge my current Keystone" : "Recover my saved Keystone",
                    GOSSIP_SENDER_MAIN, KEYSTONE_NPC_ACTION_RESTORE);

                if (!pendingReward)
                {
                    uint32 const rerollCost = GetKeystoneRerollCost(player->GetGUIDLow());
                    std::ostringstream rerollLabel;
                    rerollLabel << "Randomly change Keystone dungeon - ";
                    if (rerollCost)
                        rerollLabel << rerollCost << " gold";
                    else
                        rerollLabel << "FREE (first change today)";
                    player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, rerollLabel.str(),
                        GOSSIP_SENDER_MAIN, KEYSTONE_NPC_ACTION_REROLL);

                    if (level > KEYSTONE_LEVEL_MIN)
                    {
                        std::ostringstream lowerLabel;
                        lowerLabel << "Lower my Keystone by one level (+"
                            << uint32(level) << " to +" << uint32(level - 1) << ")";
                        player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, lowerLabel.str(),
                            GOSSIP_SENDER_MAIN, KEYSTONE_NPC_ACTION_DELEVEL);
                    }
                }
            }
        }
        else if (!pendingReward)
            AddKeystoneDungeonOptions(player);

        player->SEND_GOSSIP_MENU(DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action)
    {
        KeystoneDebugLog("steward", "OnGossipSelect player=%u npc=%u sender=%u action=%u",
            player ? player->GetGUIDLow() : 0, creature ? creature->GetEntry() : 0,
            sender, action);

        if (!player || !creature)
            return false;

        player->PlayerTalkClass->ClearMenus();
        player->CLOSE_GOSSIP_MENU();

        if (sender != GOSSIP_SENDER_MAIN)
            return true;

        if (action >= KEYSTONE_NPC_ACTION_DUNGEON_BASE &&
            action < KEYSTONE_NPC_ACTION_DUNGEON_BASE + 1000)
        {
            uint16 mapId = uint16(action - KEYSTONE_NPC_ACTION_DUNGEON_BASE);
            if (!IsKeystoneStewardDungeon(mapId))
                player->GetSession()->SendNotification("Invalid Keystone dungeon selection.");
            else
                GrantInitialKeystone(player, mapId);
        }
        else if (action == KEYSTONE_NPC_ACTION_CLAIM)
        {
            QueryResult pending = CharacterDatabase.PQuery(
                "SELECT map_id, keystone_level, is_depleted "
                "FROM keystone_pending_rewards WHERE character_guid = %u",
                player->GetGUIDLow());
            if (!pending)
            {
                player->GetSession()->SendNotification("You have no pending Keystone reward.");
                return true;
            }

            Field* pendingFields = pending->Fetch();
            uint16 mapId = pendingFields[0].GetUInt16();
            uint8 level = pendingFields[1].GetUInt8();
            bool depleted = pendingFields[2].GetUInt8() != 0;
            uint32 entry = KeystoneGetItemEntry(mapId, level);
            if (!entry)
            {
                player->GetSession()->SendNotification("Your pending Keystone reward has invalid data.");
                return true;
            }

            QueryResult current = CharacterDatabase.PQuery(
                "SELECT item_guid, active_run_id FROM character_keystone WHERE guid = %u",
                player->GetGUIDLow());
            bool claimed = false;
            if (current)
            {
                Field* currentFields = current->Fetch();
                uint32 oldItemGuid = currentFields[0].GetUInt32();
                if (!currentFields[1].IsNull())
                {
                    player->GetSession()->SendNotification("Your current Keystone is reserved by an active run.");
                    return true;
                }

                CharacterDatabase.DirectPExecute(
                    "UPDATE character_keystone SET map_id = %u, keystone_level = %u, "
                    "is_depleted = %u WHERE guid = %u AND active_run_id IS NULL",
                    uint32(mapId), uint32(level), depleted ? 1 : 0, player->GetGUIDLow());
                claimed = CreateOrRestoreKeystone(player, mapId, level, oldItemGuid, depleted);
            }
            else
            {
                Item* rewardItem = FindAnyKeystoneItem(player);
                if (!rewardItem && player->AddItem(entry, 1))
                    rewardItem = player->GetItemByEntry(entry);

                if (rewardItem && rewardItem->GetOwnerGUID() == player->GetGUID())
                {
                    rewardItem->SetEntry(entry);
                    rewardItem->SetState(ITEM_CHANGED, player);
                    player->SaveToDB();
                    CharacterDatabase.DirectPExecute(
                        "INSERT INTO character_keystone "
                        "(guid, item_guid, map_id, keystone_level, is_depleted, active_run_id) "
                        "VALUES (%u, %u, %u, %u, %u, NULL)",
                        player->GetGUIDLow(), rewardItem->GetGUIDLow(),
                        uint32(mapId), uint32(level), depleted ? 1 : 0);
                    QueryResult verify = CharacterDatabase.PQuery(
                        "SELECT item_guid FROM character_keystone "
                        "WHERE guid = %u AND item_guid = %u AND map_id = %u "
                        "AND keystone_level = %u AND is_depleted = %u",
                        player->GetGUIDLow(), rewardItem->GetGUIDLow(),
                        uint32(mapId), uint32(level), depleted ? 1 : 0);
                    if (verify)
                        claimed = true;
                }
            }

            if (claimed)
            {
                CharacterDatabase.DirectPExecute(
                    "DELETE FROM keystone_pending_rewards WHERE character_guid = %u",
                    player->GetGUIDLow());
                player->GetSession()->SendNotification(
                    "Keystone reward claimed: %s +%u (Pars-WoW).",
                    KeystoneGetDungeonName(mapId),
                    uint32(level));
            }
            else
                player->GetSession()->SendNotification("The Keystone reward is still pending. Make room in your bags and try again.");
        }
        else if (action == KEYSTONE_NPC_ACTION_REROLL)
        {
            RerollKeystoneDungeon(player);
        }
        else if (action == KEYSTONE_NPC_ACTION_DELEVEL)
        {
            LowerKeystoneLevel(player);
        }
        else if (action == KEYSTONE_NPC_ACTION_RESTORE)
        {
            QueryResult stored = CharacterDatabase.PQuery(
                "SELECT item_guid, map_id, keystone_level, is_depleted, active_run_id "
                "FROM character_keystone WHERE guid = %u", player->GetGUIDLow());

            if (!stored)
            {
                player->GetSession()->SendNotification("You do not have a saved Keystone. Choose an initial +2 key first.");
                return true;
            }

            Field* fields = stored->Fetch();
            uint32 itemGuid = fields[0].GetUInt32();
            uint16 mapId = fields[1].GetUInt16();
            uint8 level = fields[2].GetUInt8();
            bool depleted = fields[3].GetUInt8() != 0;

            if (!fields[4].IsNull())
            {
                player->GetSession()->SendNotification("Your Keystone is reserved by an active run and cannot be restored yet.");
                return true;
            }

            if (!KeystoneGetItemEntry(mapId, level))
            {
                player->GetSession()->SendNotification("Your saved Keystone data is invalid. Please contact a Game Master.");
                return true;
            }

            if (depleted)
            {
                CharacterDatabase.DirectPExecute(
                    "UPDATE character_keystone SET is_depleted = 0 "
                    "WHERE guid = %u AND item_guid = %u AND is_depleted = 1 "
                    "AND active_run_id IS NULL",
                    player->GetGUIDLow(), itemGuid);

                QueryResult reforged = CharacterDatabase.PQuery(
                    "SELECT item_guid FROM character_keystone "
                    "WHERE guid = %u AND item_guid = %u AND is_depleted = 0 "
                    "AND active_run_id IS NULL",
                    player->GetGUIDLow(), itemGuid);
                if (!reforged)
                {
                    player->GetSession()->SendNotification("The depleted Keystone could not be reforged.");
                    return true;
                }
            }

            if (CreateOrRestoreKeystone(player, mapId, level, itemGuid, false))
            {
                if (depleted)
                {
                    player->RemoveAurasDueToSpell(LFG_SPELL_DUNGEON_DESERTER);
                    ClearRecoveredKeystoneLockout(player, mapId);
                }

                player->GetSession()->SendNotification(
                    "Your Keystone +%u for %s is ready again.",
                    uint32(level), KeystoneGetDungeonName(mapId));
            }
        }

        return true;
    }
};


namespace
{
    uint32 const KEYSTONE_TESTER_ACTION_MAP_BASE = 100000;
    uint32 const KEYSTONE_TESTER_ACTION_PAGE_BASE = 200000;
    uint32 const KEYSTONE_TESTER_ACTION_ITEM_BASE = 1000000;
    uint32 const KEYSTONE_TESTER_PAGE_SIZE = 10;

    struct KeystoneTesterDungeon
    {
        uint16 mapId;
        char const* name;
    };

    KeystoneTesterDungeon const KeystoneTesterDungeons[] =
    {
        { 33,  "Shadowfang Keep" },
        { 36,  "The Deadmines" },
        { 568, "Zul'Aman" },
        { 643, "Throne of the Tides" },
        { 644, "Halls of Origination" },
        { 645, "Blackrock Caverns" },
        { 657, "The Vortex Pinnacle" },
        { 670, "Grim Batol" },
        { 725, "The Stonecore" },
        { 755, "Lost City of the Tol'vir" },
        { 939, "Well of Eternity" }
    };
}

class npc_keystone_item_tester : public CreatureScript
{
public:
    npc_keystone_item_tester() : CreatureScript("npc_keystone_item_tester") { }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        if (!player || !creature)
            return false;

        ShowRootMenu(player, creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action)
    {
        if (!player || !creature)
            return false;

        player->PlayerTalkClass->ClearMenus();

        if (sender != GOSSIP_SENDER_MAIN)
        {
            player->CLOSE_GOSSIP_MENU();
            return true;
        }

        if (action >= KEYSTONE_TESTER_ACTION_MAP_BASE &&
            action < KEYSTONE_TESTER_ACTION_PAGE_BASE)
        {
            uint16 mapId = uint16(action - KEYSTONE_TESTER_ACTION_MAP_BASE);
            ShowItemPage(player, creature, mapId, 0);
            return true;
        }

        if (action >= KEYSTONE_TESTER_ACTION_PAGE_BASE &&
            action < KEYSTONE_TESTER_ACTION_ITEM_BASE)
        {
            uint32 packed = action - KEYSTONE_TESTER_ACTION_PAGE_BASE;
            uint16 mapId = uint16(packed / 100);
            uint32 page = packed % 100;
            ShowItemPage(player, creature, mapId, page);
            return true;
        }

        if (action >= KEYSTONE_TESTER_ACTION_ITEM_BASE)
        {
            uint32 entry = action - KEYSTONE_TESTER_ACTION_ITEM_BASE;
            QueryResult exists = WorldDatabase.PQuery(
                "SELECT entry FROM item_template WHERE entry = %u", entry);

            if (!exists)
            {
                player->GetSession()->SendNotification("This test item does not exist in item_template.");
                ShowRootMenu(player, creature);
                return true;
            }

            if (!player->AddItem(entry, 1))
            {
                player->GetSession()->SendNotification("Your inventory is full. Free a bag slot and try again.");
                ShowRootMenu(player, creature);
                return true;
            }

            player->SaveToDB();
            player->GetSession()->SendNotification(
                "Keystone +2 test item %u added to your inventory.", entry);
            ShowRootMenu(player, creature);
            return true;
        }

        ShowRootMenu(player, creature);
        return true;
    }

private:
    void ShowRootMenu(Player* player, Creature* creature)
    {
        player->PlayerTalkClass->ClearMenus();

        for (uint32 i = 0; i < sizeof(KeystoneTesterDungeons) / sizeof(KeystoneTesterDungeons[0]); ++i)
        {
            std::string label = std::string(KeystoneTesterDungeons[i].name) + " - browse items";
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, label,
                GOSSIP_SENDER_MAIN,
                KEYSTONE_TESTER_ACTION_MAP_BASE + KeystoneTesterDungeons[i].mapId);
        }

        player->SEND_GOSSIP_MENU(DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
    }

    void ShowItemPage(Player* player, Creature* creature, uint16 mapId, uint32 page)
    {
        char const* dungeonName = NULL;
        for (uint32 i = 0; i < sizeof(KeystoneTesterDungeons) / sizeof(KeystoneTesterDungeons[0]); ++i)
            if (KeystoneTesterDungeons[i].mapId == mapId)
                dungeonName = KeystoneTesterDungeons[i].name;

        if (!dungeonName || page > 99)
        {
            ShowRootMenu(player, creature);
            return;
        }

        uint32 offset = page * KEYSTONE_TESTER_PAGE_SIZE;
        QueryResult countResult = WorldDatabase.PQuery(
            "SELECT COUNT(*) FROM keystone_dungeon_item_catalog "
            "WHERE map_id = %u AND keystone_level = 2", uint32(mapId));

        if (!countResult)
        {
            player->GetSession()->SendNotification("The Keystone +2 item catalog is not installed yet.");
            ShowRootMenu(player, creature);
            return;
        }

        uint32 total = countResult->Fetch()[0].GetUInt32();
        if (!total)
        {
            player->GetSession()->SendNotification("No +2 items are registered for this dungeon yet.");
            ShowRootMenu(player, creature);
            return;
        }

        QueryResult items = WorldDatabase.PQuery(
            "SELECT c.new_entry, i.name "
            "FROM keystone_dungeon_item_catalog c "
            "INNER JOIN item_template i ON i.entry = c.new_entry "
            "WHERE c.map_id = %u AND c.keystone_level = 2 "
            "ORDER BY c.new_entry LIMIT %u, %u",
            uint32(mapId), offset, KEYSTONE_TESTER_PAGE_SIZE);

        if (!items)
        {
            player->GetSession()->SendNotification("No item rows were found for this page.");
            ShowRootMenu(player, creature);
            return;
        }

        player->PlayerTalkClass->ClearMenus();

        std::ostringstream header;
        header << dungeonName << " - Keystone +2 items (page " << (page + 1) << ")";
        player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, header.str(), GOSSIP_SENDER_MAIN, 1);

        do
        {
            Field* fields = items->Fetch();
            uint32 entry = fields[0].GetUInt32();
            std::string itemName = fields[1].GetString();
            std::ostringstream label;
            label << itemName << " [Entry: " << entry << "] - receive item";
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_VENDOR, label.str(),
                GOSSIP_SENDER_MAIN, KEYSTONE_TESTER_ACTION_ITEM_BASE + entry);
        }
        while (items->NextRow());

        if (page > 0)
        {
            std::ostringstream previous;
            previous << "Previous page (" << page << ")";
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, previous.str(),
                GOSSIP_SENDER_MAIN,
                KEYSTONE_TESTER_ACTION_PAGE_BASE + uint32(mapId) * 100 + (page - 1));
        }

        if (offset + KEYSTONE_TESTER_PAGE_SIZE < total)
        {
            std::ostringstream next;
            next << "Next page (" << (page + 2) << ")";
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, next.str(),
                GOSSIP_SENDER_MAIN,
                KEYSTONE_TESTER_ACTION_PAGE_BASE + uint32(mapId) * 100 + (page + 1));
        }

        player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "Back to dungeon list",
            GOSSIP_SENDER_MAIN, 1);
        player->SEND_GOSSIP_MENU(DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
    }
};

void AddSC_keystone_steward()
{
    KeystoneDebugLog("steward", "Registering npc_keystone_steward script");
    new npc_keystone_steward();
    new npc_keystone_item_tester();
}
