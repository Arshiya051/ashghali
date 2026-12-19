#include "ScriptPCH.h"
#include "Keystone/KeystoneDebugLog.h"

#include "DatabaseEnv.h"
#include "Group.h"
#include "Item.h"
#include "InstanceScript.h"
#include "Keystone/KeystoneRunController.h"
#include "Keystone/KeystoneRunRepository.h"
#include "Keystone/KeystoneRunRoster.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "WorldSession.h"

class item_keystone_pilot : public ItemScript
{
public:
    item_keystone_pilot() : ItemScript("item_keystone_pilot") { }

    bool OnUse(Player* player, Item* item, SpellCastTargets const& /*targets*/)
    {
    KeystoneDebugLog("item", "OnUse player=%u itemGuid=%u entry=%u map=%u instance=%u", player ? player->GetGUIDLow() : 0, item ? item->GetGUIDLow() : 0, item ? item->GetEntry() : 0, player && player->GetMap() ? player->GetMap()->GetId() : 0, player ? player->GetInstanceId() : 0);

        if (!player || !item)
            return false;

        if (item->GetOwnerGUID() != player->GetGUID())
        {
            player->GetSession()->SendNotification("This Keystone does not belong to you.");
            KeystoneDebugLog("item", "OnUse handled/aborted at line %d", __LINE__);
            return true;
        }

        InstanceMap* instanceMap = player->GetMap() ? player->GetMap()->ToInstanceMap() : NULL;
        if (!instanceMap || !instanceMap->IsDungeon() || !instanceMap->IsHeroic())
        {
            player->GetSession()->SendNotification("Keystones can only be activated inside a supported Heroic dungeon.");
            KeystoneDebugLog("item", "OnUse handled/aborted at line %d", __LINE__);
            return true;
        }

        InstanceScript* instanceScript = instanceMap->GetInstanceScript();
        if (!instanceScript || !instanceScript->GetKeystoneRunController() ||
            instanceScript->GetKeystoneRunController()->IsActive())
        {
            player->GetSession()->SendNotification("A Keystone run is already active here, or this instance is not supported.");
            KeystoneDebugLog("item", "OnUse handled/aborted at line %d", __LINE__);
            return true;
        }

        Group* group = player->GetGroup();
        if (!group || group->isRaidGroup() || group->GetMembersCount() != KeystoneRunRoster::MAX_MEMBERS)
        {
            player->GetSession()->SendNotification("A Keystone run requires a party of exactly five players.");
            KeystoneDebugLog("item", "OnUse handled/aborted at line %d", __LINE__);
            return true;
        }

        KeystoneItemRecord keyRecord;
        if (!KeystoneRunRepository::LoadKeystoneForItem(
            player->GetGUIDLow(), item->GetGUIDLow(), keyRecord))
        {
            // A GM-granted or manually restored physical key may not yet have a
            // character_keystone row. Adopt this exact item GUID once, but only
            // when neither this character nor another character already owns a
            // Keystone registration. The current supported Heroic map determines
            // the key's destination; never rewrite an existing registration.
            uint16 const mapId = uint16(instanceMap->GetId());
            if (item->GetEntry() != 1007000 || (mapId != 645 && mapId != 725))
            {
                player->GetSession()->SendNotification("This item is not registered as a Keystone.");
                KeystoneDebugLog("item", "OnUse handled/aborted at line %d", __LINE__);
            return true;
            }

            QueryResult characterKey = CharacterDatabase.PQuery(
                "SELECT item_guid FROM character_keystone WHERE guid = %u",
                player->GetGUIDLow());
            if (characterKey)
            {
                player->GetSession()->SendNotification("Your character already has a different Keystone registration. Visit the Keystone Steward.");
                KeystoneDebugLog("item", "OnUse handled/aborted at line %d", __LINE__);
            return true;
            }

            QueryResult itemKey = CharacterDatabase.PQuery(
                "SELECT guid FROM character_keystone WHERE item_guid = %u",
                item->GetGUIDLow());
            if (itemKey)
            {
                player->GetSession()->SendNotification("This physical Keystone is already registered to another character.");
                KeystoneDebugLog("item", "OnUse handled/aborted at line %d", __LINE__);
            return true;
            }

            CharacterDatabase.DirectPExecute(
                "INSERT INTO character_keystone "
                "(guid, item_guid, map_id, keystone_level, is_depleted, active_run_id) "
                "VALUES (%u, %u, %u, 2, 0, NULL)",
                player->GetGUIDLow(), item->GetGUIDLow(), uint32(mapId));

            if (!KeystoneRunRepository::LoadKeystoneForItem(
                player->GetGUIDLow(), item->GetGUIDLow(), keyRecord))
            {
                player->GetSession()->SendNotification("The Keystone could not be registered. Please contact a Game Master.");
                KeystoneDebugLog("item", "OnUse handled/aborted at line %d", __LINE__);
            return true;
            }

            player->GetSession()->SendNotification("Unregistered Mythic Keystone adopted as a +2 key for this dungeon.");
        }

        if (keyRecord.IsDepleted)
        {
            player->GetSession()->SendNotification("This Keystone is depleted. Visit the Keystone Steward to reforge it.");
            KeystoneDebugLog("item", "OnUse handled/aborted at line %d", __LINE__);
            return true;
        }

        if (keyRecord.MapId != instanceMap->GetId())
        {
            player->GetSession()->SendNotification("This Keystone belongs to a different dungeon.");
            KeystoneDebugLog("item", "OnUse handled/aborted at line %d", __LINE__);
            return true;
        }

        if (keyRecord.ActiveRunId)
        {
            player->GetSession()->SendNotification("This Keystone is already reserved by another run.");
            KeystoneDebugLog("item", "OnUse handled/aborted at line %d", __LINE__);
            return true;
        }

        KeystoneRunRoster roster;
        Group::MemberSlotList const& members = group->GetMemberSlots();
        for (Group::MemberSlotList::const_iterator itr = members.begin(); itr != members.end(); ++itr)
        {
            Player* member = ObjectAccessor::FindPlayer(itr->guid);
            if (!member || member->GetGroup() != group ||
                member->GetMap() != instanceMap ||
                member->GetInstanceId() != instanceMap->GetInstanceId() ||
                !member->GetSession() || !member->isAlive() || member->isInCombat() ||
                member->GetSession()->GetSecurity() > SEC_PLAYER ||
                !roster.AddMember(member->GetGUIDLow()))
            {
                player->GetSession()->SendNotification("All five party members must be online, alive, out of combat, and inside this exact dungeon instance. Game Masters cannot join the reward roster.");
                KeystoneDebugLog("item", "OnUse handled/aborted at line %d", __LINE__);
            return true;
            }
        }

        if (!roster.Freeze())
        {
            player->GetSession()->SendNotification("The Keystone party roster could not be locked.");
            KeystoneDebugLog("item", "OnUse handled/aborted at line %d", __LINE__);
            return true;
        }

        // Do not start a run while an outsider or GM is already inside.
        Map::PlayerList const& instancePlayers = instanceMap->GetPlayers();
        for (Map::PlayerList::const_iterator itr = instancePlayers.begin(); itr != instancePlayers.end(); ++itr)
            if (Player* instancePlayer = itr->getSource())
                if (!instancePlayer->isGameMaster() && !roster.CanEnter(instancePlayer->GetGUIDLow()))
                {
                    player->GetSession()->SendNotification("Only the five registered party members may be present when the Keystone starts.");
                    KeystoneDebugLog("item", "OnUse handled/aborted at line %d", __LINE__);
            return true;
                }

        uint8 const difficultyMask = instanceMap->IsHeroic() ? 2 : 1;
        if (!instanceScript->GetKeystoneRunController()->Start(
            instanceMap->GetId(), instanceMap->GetInstanceId(),
            uint8(instanceMap->GetDifficulty()), difficultyMask,
            keyRecord.Level, player->GetGUIDLow(), item->GetGUIDLow(), roster))
        {
            KeystoneDebugLog("item", "Controller Start returned false player=%u item=%u map=%u instance=%u level=%u partyMembers=%u", player->GetGUIDLow(), item->GetGUIDLow(), instanceMap->GetId(), instanceMap->GetInstanceId(), keyRecord.Level, uint32(group->GetMembersCount()));
            player->GetSession()->SendNotification("Keystone activation failed. Check the dungeon configuration and try again.");
            KeystoneDebugLog("item", "OnUse handled/aborted at line %d", __LINE__);
            return true;
        }

        KeystoneDebugLog("item", "OnUse handled/aborted at line %d", __LINE__);
            return true;
    }
};

void AddSC_keystone_pilot()
{
    KeystoneDebugLog("item", "Registering item_keystone_pilot script");
    new item_keystone_pilot();
}
