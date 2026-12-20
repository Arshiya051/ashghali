#include "ScriptPCH.h"
#include "Keystone/KeystoneDebugLog.h"

#include "DatabaseEnv.h"
#include "Item.h"
#include "Player.h"
#include "WorldSession.h"

namespace
{
    uint32 const KEYSTONE_ITEM_ENTRY = 1007000;
    uint32 const KEYSTONE_NPC_ACTION_BRC = GOSSIP_ACTION_INFO_DEF + 1;
    uint32 const KEYSTONE_NPC_ACTION_STONECORE = GOSSIP_ACTION_INFO_DEF + 2;

    bool GrantPilotKeystone(Player* player, uint16 mapId)
    {
    KeystoneDebugLog("steward", "GrantPilotKeystone player=%u map=%u", player ? player->GetGUIDLow() : 0, mapId);

        if (!player || (mapId != 645 && mapId != 725))
        {
            KeystoneDebugLog("steward", "GrantPilotKeystone rejected at line %d", __LINE__);
            return false;
        }

        // One physical key per character. A depleted, unlocked key can be
        // reforged by the steward; an active or healthy key cannot be replaced.
        if (player->GetItemCount(KEYSTONE_ITEM_ENTRY, true))
        {
            Item* existingKey = player->GetItemByEntry(KEYSTONE_ITEM_ENTRY);
            if (!existingKey)
            {
                player->GetSession()->SendNotification("Move your Keystone from the bank into your inventory before requesting a replacement.");
                KeystoneDebugLog("steward", "GrantPilotKeystone rejected at line %d", __LINE__);
            return false;
            }

            QueryResult existingRecord = CharacterDatabase.PQuery(
                "SELECT is_depleted, active_run_id FROM character_keystone "
                "WHERE guid = %u AND item_guid = %u",
                player->GetGUIDLow(), existingKey->GetGUIDLow());
            if (!existingRecord)
            {
                // A physical Keystone may already exist from a GM grant, an earlier
                // test, or a previous script version. Adopt it only when its item GUID
                // is not registered to another character, and never overwrite an
                // active run reservation.
                QueryResult itemOwnerRecord = CharacterDatabase.PQuery(
                    "SELECT guid FROM character_keystone WHERE item_guid = %u",
                    existingKey->GetGUIDLow());

                if (itemOwnerRecord)
                {
                    player->GetSession()->SendNotification("This Keystone item GUID is already registered to another character record. Please contact a Game Master.");
                    KeystoneDebugLog("steward", "GrantPilotKeystone rejected at line %d", __LINE__);
            return false;
                }

                CharacterDatabase.DirectPExecute(
                    "INSERT INTO character_keystone "
                    "(guid, item_guid, map_id, keystone_level, is_depleted, active_run_id) "
                    "VALUES (%u, %u, %u, 2, 0, NULL) "
                    "ON DUPLICATE KEY UPDATE "
                    "item_guid = IF(active_run_id IS NULL, VALUES(item_guid), item_guid), "
                    "map_id = IF(active_run_id IS NULL, VALUES(map_id), map_id), "
                    "keystone_level = IF(active_run_id IS NULL, 2, keystone_level), "
                    "is_depleted = IF(active_run_id IS NULL, 0, is_depleted)",
                    player->GetGUIDLow(), existingKey->GetGUIDLow(), uint32(mapId));

                QueryResult adoptedRecord = CharacterDatabase.PQuery(
                    "SELECT item_guid FROM character_keystone "
                    "WHERE guid = %u AND item_guid = %u AND map_id = %u "
                    "AND keystone_level = 2 AND is_depleted = 0 AND active_run_id IS NULL",
                    player->GetGUIDLow(), existingKey->GetGUIDLow(), uint32(mapId));

                if (!adoptedRecord)
                {
                    player->GetSession()->SendNotification("The existing Keystone could not be safely registered. Please contact a Game Master.");
                    KeystoneDebugLog("steward", "GrantPilotKeystone rejected at line %d", __LINE__);
            return false;
                }

                player->GetSession()->SendNotification(
                    mapId == 645
                        ? "Your existing Keystone has been registered as +2 for Blackrock Caverns."
                        : "Your existing Keystone has been registered as +2 for The Stonecore.");
                KeystoneDebugLog("steward", "GrantPilotKeystone succeeded at line %d", __LINE__);
                return true;
            }

            Field* existingFields = existingRecord->Fetch();
            if (!existingFields[1].IsNull())
            {
                player->GetSession()->SendNotification("Your Keystone is reserved by an active run and cannot be replaced.");
                KeystoneDebugLog("steward", "GrantPilotKeystone rejected at line %d", __LINE__);
            return false;
            }

            if (!existingFields[0].GetUInt8())
            {
                player->GetSession()->SendNotification("Your current Keystone is still valid. Complete or deplete it before requesting a new +2 key.");
                KeystoneDebugLog("steward", "GrantPilotKeystone rejected at line %d", __LINE__);
            return false;
            }

            CharacterDatabase.DirectPExecute(
                "UPDATE character_keystone SET map_id = %u, keystone_level = 2, is_depleted = 0 "
                "WHERE guid = %u AND item_guid = %u AND is_depleted = 1 AND active_run_id IS NULL",
                uint32(mapId), player->GetGUIDLow(), existingKey->GetGUIDLow());

            QueryResult verifyReset = CharacterDatabase.PQuery(
                "SELECT item_guid FROM character_keystone "
                "WHERE guid = %u AND item_guid = %u AND map_id = %u "
                "AND keystone_level = 2 AND is_depleted = 0 AND active_run_id IS NULL",
                player->GetGUIDLow(), existingKey->GetGUIDLow(), uint32(mapId));

            if (!verifyReset)
            {
                player->GetSession()->SendNotification("The depleted Keystone could not be reforged. Please contact a Game Master.");
                KeystoneDebugLog("steward", "GrantPilotKeystone rejected at line %d", __LINE__);
            return false;
            }

            player->GetSession()->SendNotification(
                mapId == 645
                    ? "Your depleted Keystone has been reforged to +2 for Blackrock Caverns."
                    : "Your depleted Keystone has been reforged to +2 for The Stonecore.");
            KeystoneDebugLog("steward", "GrantPilotKeystone succeeded at line %d", __LINE__);
                return true;
        }

        if (!player->AddItem(KEYSTONE_ITEM_ENTRY, 1))
        {
            player->GetSession()->SendNotification("Your inventory cannot hold the Keystone, or the client item data is unavailable.");
            KeystoneDebugLog("steward", "GrantPilotKeystone rejected at line %d", __LINE__);
            return false;
        }

        Item* keyItem = player->GetItemByEntry(KEYSTONE_ITEM_ENTRY);
        if (!keyItem || keyItem->GetOwnerGUID() != player->GetGUID())
        {
            player->DestroyItemCount(KEYSTONE_ITEM_ENTRY, 1, true);
            player->SaveToDB();
            player->GetSession()->SendNotification("The Keystone item could not be created. Please contact a Game Master.");
            KeystoneDebugLog("steward", "GrantPilotKeystone rejected at line %d", __LINE__);
            return false;
        }

        // Persist the physical item first. The repository later verifies that
        // item_instance contains this exact GUID and owner before activation.
        player->SaveToDB();

        // Register the exact physical item GUID. A stale, unlocked character row
        // may be refreshed; an active-run reservation is never overwritten.
        CharacterDatabase.DirectPExecute(
            "INSERT INTO character_keystone "
            "(guid, item_guid, map_id, keystone_level, is_depleted, active_run_id) "
            "VALUES (%u, %u, %u, 2, 0, NULL) "
            "ON DUPLICATE KEY UPDATE "
            "item_guid = IF(active_run_id IS NULL, VALUES(item_guid), item_guid), "
            "map_id = IF(active_run_id IS NULL, VALUES(map_id), map_id), "
            "keystone_level = IF(active_run_id IS NULL, 2, keystone_level), "
            "is_depleted = IF(active_run_id IS NULL, 0, is_depleted)",
            player->GetGUIDLow(), keyItem->GetGUIDLow(), uint32(mapId));

        QueryResult verifyRecord = CharacterDatabase.PQuery(
            "SELECT item_guid FROM character_keystone "
            "WHERE guid = %u AND item_guid = %u AND map_id = %u AND active_run_id IS NULL",
            player->GetGUIDLow(), keyItem->GetGUIDLow(), uint32(mapId));

        if (!verifyRecord)
        {
            player->DestroyItemCount(KEYSTONE_ITEM_ENTRY, 1, true);
            player->SaveToDB();
            player->GetSession()->SendNotification("The Keystone could not be registered in the character database. No key was issued.");
            KeystoneDebugLog("steward", "GrantPilotKeystone rejected at line %d", __LINE__);
            return false;
        }

        player->GetSession()->SendNotification(
            mapId == 645
                ? "Keystone +2 for Blackrock Caverns received. Enter Heroic Blackrock Caverns with a party of five and use the item."
                : "Keystone +2 for The Stonecore received. Enter Heroic The Stonecore with a party of five and use the item.");

        KeystoneDebugLog("steward", "GrantPilotKeystone succeeded at line %d", __LINE__);
                return true;
    }
}


    uint32 const KEYSTONE_NPC_ACTION_RESTORE = GOSSIP_ACTION_INFO_DEF + 3;

    bool RestoreStoredKeystone(Player* player)
    {
        if (!player || player->GetItemCount(KEYSTONE_ITEM_ENTRY, true))
            return false;

        QueryResult stored = CharacterDatabase.PQuery(
            "SELECT item_guid, map_id, keystone_level, is_depleted, active_run_id "
            "FROM character_keystone WHERE guid = %u",
            player->GetGUIDLow());
        if (!stored)
            return false;

        Field* fields = stored->Fetch();
        uint32 const oldItemGuid = fields[0].GetUInt32();
        uint16 const mapId = fields[1].GetUInt16();
        uint8 const level = fields[2].GetUInt8();
        bool const depleted = fields[3].GetUInt8() != 0;

        if (!fields[4].IsNull())
        {
            player->GetSession()->SendNotification("Your Keystone is reserved by an active run and cannot be restored yet.");
            return true;
        }

        if ((mapId != 645 && mapId != 725) || level < 2 || level > 20)
        {
            player->GetSession()->SendNotification("Your saved Keystone data is invalid. Please contact a Game Master.");
            return true;
        }

        if (!player->AddItem(KEYSTONE_ITEM_ENTRY, 1))
        {
            player->GetSession()->SendNotification("Your inventory cannot hold the restored Keystone.");
            return true;
        }

        Item* restored = player->GetItemByEntry(KEYSTONE_ITEM_ENTRY);
        if (!restored || restored->GetOwnerGUID() != player->GetGUID())
        {
            player->DestroyItemCount(KEYSTONE_ITEM_ENTRY, 1, true);
            return true;
        }

        player->SaveToDB();
        CharacterDatabase.DirectPExecute(
            "UPDATE character_keystone SET item_guid = %u "
            "WHERE guid = %u AND item_guid = %u AND active_run_id IS NULL",
            restored->GetGUIDLow(), player->GetGUIDLow(), oldItemGuid);

        QueryResult verify = CharacterDatabase.PQuery(
            "SELECT item_guid FROM character_keystone "
            "WHERE guid = %u AND item_guid = %u AND map_id = %u "
            "AND keystone_level = %u AND is_depleted = %u AND active_run_id IS NULL",
            player->GetGUIDLow(), restored->GetGUIDLow(), uint32(mapId),
            uint32(level), depleted ? 1 : 0);

        if (!verify)
        {
            player->DestroyItemCount(KEYSTONE_ITEM_ENTRY, 1, true);
            player->SaveToDB();
            player->GetSession()->SendNotification("The saved Keystone could not be safely restored. Please contact a Game Master.");
            return true;
        }

        player->GetSession()->SendNotification(
            "Your saved Keystone +%u for %s has been restored%s.",
            uint32(level), mapId == 645 ? "Blackrock Caverns" : "The Stonecore",
            depleted ? " (depleted)" : "");
        return true;
    }

class npc_keystone_steward : public CreatureScript
{
public:
    npc_keystone_steward() : CreatureScript("npc_keystone_steward") { }

    bool OnGossipHello(Player* player, Creature* creature)
    {
    KeystoneDebugLog("steward", "OnGossipHello player=%u npc=%u", player ? player->GetGUIDLow() : 0, creature ? creature->GetEntry() : 0);

        if (!player || !creature)
            return false;

        QueryResult currentKey = CharacterDatabase.PQuery(
            "SELECT map_id, keystone_level, is_depleted, active_run_id "
            "FROM character_keystone WHERE guid = %u",
            player->GetGUIDLow());

        if (currentKey)
        {
            Field* keyFields = currentKey->Fetch();
            uint16 mapId = keyFields[0].GetUInt16();
            uint8 level = keyFields[1].GetUInt8();
            bool depleted = keyFields[2].GetUInt8() != 0;
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT,
                "Current Keystone: +" + std::to_string(uint32(level)) + " - " +
                (mapId == 645 ? "Blackrock Caverns" : "The Stonecore") +
                (depleted ? " (Depleted)" : ""),
                GOSSIP_SENDER_MAIN, KEYSTONE_NPC_ACTION_RESTORE);
            if (!player->GetItemCount(KEYSTONE_ITEM_ENTRY, true))
                player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT,
                    "Restore my saved Keystone",
                    GOSSIP_SENDER_MAIN, KEYSTONE_NPC_ACTION_RESTORE);
        }
        else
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
    KeystoneDebugLog("steward", "OnGossipSelect player=%u npc=%u sender=%u action=%u", player ? player->GetGUIDLow() : 0, creature ? creature->GetEntry() : 0, sender, action);

        if (!player || !creature)
            return false;

        player->PlayerTalkClass->ClearMenus();
        player->CLOSE_GOSSIP_MENU();

        if (sender != GOSSIP_SENDER_MAIN)
            return true;

        if (action == KEYSTONE_NPC_ACTION_RESTORE)
        {
            if (!player->GetItemCount(KEYSTONE_ITEM_ENTRY, true))
                RestoreStoredKeystone(player);
        }
        else if (action == KEYSTONE_NPC_ACTION_BRC)
            GrantPilotKeystone(player, 645);
        else if (action == KEYSTONE_NPC_ACTION_STONECORE)
            GrantPilotKeystone(player, 725);

        return true;
    }
};

void AddSC_keystone_steward()
{
    KeystoneDebugLog("steward", "Registering npc_keystone_steward script");
    new npc_keystone_steward();
}
