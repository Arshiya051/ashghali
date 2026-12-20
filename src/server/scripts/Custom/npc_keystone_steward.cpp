#include "ScriptPCH.h"
#include "Keystone/KeystoneDebugLog.h"
#include "Keystone/KeystoneItemCatalog.h"

#include "DatabaseEnv.h"
#include "Item.h"
#include "Player.h"
#include "WorldSession.h"

namespace
{
    uint32 const KEYSTONE_NPC_ACTION_BRC = GOSSIP_ACTION_INFO_DEF + 1;
    uint32 const KEYSTONE_NPC_ACTION_STONECORE = GOSSIP_ACTION_INFO_DEF + 2;
    uint32 const KEYSTONE_NPC_ACTION_RESTORE = GOSSIP_ACTION_INFO_DEF + 3;
    uint32 const KEYSTONE_NPC_ACTION_CLAIM = GOSSIP_ACTION_INFO_DEF + 4;

    Item* FindRegisteredKeystoneItem(Player* player, uint32 itemGuid)
    {
        if (!player || !itemGuid)
            return NULL;

        return player->GetItemByGuid(MAKE_NEW_GUID(itemGuid, 0, HIGHGUID_ITEM));
    }

    Item* FindAnyKeystoneItem(Player* player, uint16& mapId, uint8& level)
    {
        if (!player)
            return NULL;

        for (uint32 entry = KEYSTONE_FIRST_CATALOG_ITEM_ENTRY;
            entry < KEYSTONE_FIRST_CATALOG_ITEM_ENTRY + 38; ++entry)
        {
            if (!player->GetItemCount(entry, true))
                continue;

            Item* item = player->GetItemByEntry(entry);
            if (item && KeystoneDecodeItemEntry(entry, mapId, level))
                return item;
        }

        if (player->GetItemCount(KEYSTONE_LEGACY_ITEM_ENTRY, true))
        {
            Item* legacy = player->GetItemByEntry(KEYSTONE_LEGACY_ITEM_ENTRY);
            if (legacy)
            {
                mapId = 0;
                level = 2;
                return legacy;
            }
        }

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

    bool GrantInitialKeystone(Player* player, uint16 requestedMap)
    {
        if (!player || (requestedMap != KEYSTONE_MAP_BLACKROCK_CAVERNS &&
            requestedMap != KEYSTONE_MAP_STONECORE))
            return false;

        QueryResult existing = CharacterDatabase.PQuery(
            "SELECT item_guid, map_id, keystone_level, is_depleted, active_run_id "
            "FROM character_keystone WHERE guid = %u", player->GetGUIDLow());

        if (existing)
        {
            player->GetSession()->SendNotification("You already have a saved Keystone. Use Restore my Keystone if the item is missing.");
            return true;
        }

        uint16 mapId = requestedMap;
        uint8 level = 2;
        Item* keyItem = FindAnyKeystoneItem(player, mapId, level);

        if (!keyItem)
        {
            uint32 const entry = KeystoneGetItemEntry(mapId, level);
            if (!player->AddItem(entry, 1))
            {
                player->GetSession()->SendNotification("Your inventory cannot hold a Keystone.");
                return false;
            }
            keyItem = player->GetItemByEntry(entry);
        }
        else
        {
            if (!mapId)
            {
                mapId = requestedMap;
                level = 2;
            }
            uint32 const entry = KeystoneGetItemEntry(mapId, level);
            if (!entry)
                return false;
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
            uint32(level), mapId == KEYSTONE_MAP_BLACKROCK_CAVERNS
                ? "Blackrock Caverns" : "The Stonecore");
        return true;
    }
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
                pendingMap == KEYSTONE_MAP_BLACKROCK_CAVERNS
                    ? "Blackrock Caverns" : "The Stonecore",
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
                mapId == KEYSTONE_MAP_BLACKROCK_CAVERNS
                    ? "Blackrock Caverns" : "The Stonecore",
                uint32(level), depleted ? " (Depleted)" : "");

            Item* item = FindRegisteredKeystoneItem(player, itemGuid);
            if (!active && (depleted || !item ||
                item->GetEntry() != KeystoneGetItemEntry(mapId, level)))
                player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT,
                    depleted ? "Reforge my depleted Keystone" : "Restore my saved Keystone",
                    GOSSIP_SENDER_MAIN, KEYSTONE_NPC_ACTION_RESTORE);
        }
        else if (!pendingReward)
        {
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT,
                "Receive a Keystone +2 for Blackrock Caverns",
                GOSSIP_SENDER_MAIN, KEYSTONE_NPC_ACTION_BRC);
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT,
                "Receive a Keystone +2 for The Stonecore",
                GOSSIP_SENDER_MAIN, KEYSTONE_NPC_ACTION_STONECORE);
        }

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

        if (action == KEYSTONE_NPC_ACTION_BRC)
            GrantInitialKeystone(player, KEYSTONE_MAP_BLACKROCK_CAVERNS);
        else if (action == KEYSTONE_NPC_ACTION_STONECORE)
            GrantInitialKeystone(player, KEYSTONE_MAP_STONECORE);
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
                uint16 orphanMap = 0;
                uint8 orphanLevel = 0;
                Item* rewardItem = FindAnyKeystoneItem(player, orphanMap, orphanLevel);
                (void)orphanMap;
                (void)orphanLevel;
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
                    mapId == KEYSTONE_MAP_BLACKROCK_CAVERNS
                        ? "Blackrock Caverns" : "The Stonecore",
                    uint32(level));
            }
            else
                player->GetSession()->SendNotification("The Keystone reward is still pending. Make room in your bags and try again.");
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

            if ((mapId != KEYSTONE_MAP_BLACKROCK_CAVERNS &&
                mapId != KEYSTONE_MAP_STONECORE) ||
                level < KEYSTONE_LEVEL_MIN || level > KEYSTONE_LEVEL_MAX)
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
                player->GetSession()->SendNotification(
                    "Your Keystone +%u for %s is ready again.",
                    uint32(level), mapId == KEYSTONE_MAP_BLACKROCK_CAVERNS
                        ? "Blackrock Caverns" : "The Stonecore");
        }

        return true;
    }
};

void AddSC_keystone_steward()
{
    KeystoneDebugLog("steward", "Registering npc_keystone_steward script");
    new npc_keystone_steward();
}
