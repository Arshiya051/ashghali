#include "ScriptPCH.h"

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
        if (!player || !item)
            return false;

        if (item->GetOwnerGUID() != player->GetGUID())
        {
            player->GetSession()->SendNotification("This Keystone does not belong to you.");
            return true;
        }

        InstanceMap* instanceMap = player->GetMap() ? player->GetMap()->ToInstanceMap() : NULL;
        if (!instanceMap || !instanceMap->IsDungeon() || !instanceMap->IsHeroic())
        {
            player->GetSession()->SendNotification("Keystones can only be activated inside a supported Heroic dungeon.");
            return true;
        }

        InstanceScript* instanceScript = instanceMap->GetInstanceScript();
        if (!instanceScript || !instanceScript->GetKeystoneRunController() ||
            instanceScript->GetKeystoneRunController()->IsActive())
        {
            player->GetSession()->SendNotification("A Keystone run is already active here, or this instance is not supported.");
            return true;
        }

        Group* group = player->GetGroup();
        if (!group || group->isRaidGroup() || group->GetMembersCount() != KeystoneRunRoster::MAX_MEMBERS)
        {
            player->GetSession()->SendNotification("A Keystone run requires a party of exactly five players.");
            return true;
        }

        KeystoneItemRecord keyRecord;
        if (!KeystoneRunRepository::LoadKeystoneForItem(
            player->GetGUIDLow(), item->GetGUIDLow(), keyRecord))
        {
            player->GetSession()->SendNotification("This item is not registered as a Keystone.");
            return true;
        }

        if (keyRecord.IsDepleted)
        {
            player->GetSession()->SendNotification("This Keystone is depleted. Visit the Keystone Steward to reforge it.");
            return true;
        }

        if (keyRecord.MapId != instanceMap->GetId())
        {
            player->GetSession()->SendNotification("This Keystone belongs to a different dungeon.");
            return true;
        }

        if (keyRecord.ActiveRunId)
        {
            player->GetSession()->SendNotification("This Keystone is already reserved by another run.");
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
                return true;
            }
        }

        if (!roster.Freeze())
        {
            player->GetSession()->SendNotification("The Keystone party roster could not be locked.");
            return true;
        }

        // Do not start a run while an outsider or GM is already inside.
        Map::PlayerList const& instancePlayers = instanceMap->GetPlayers();
        for (Map::PlayerList::const_iterator itr = instancePlayers.begin(); itr != instancePlayers.end(); ++itr)
            if (Player* instancePlayer = itr->getSource())
                if (!roster.CanEnter(instancePlayer->GetGUIDLow()))
                {
                    player->GetSession()->SendNotification("Only the five registered party members may be present when the Keystone starts.");
                    return true;
                }

        uint8 const difficultyMask = instanceMap->IsHeroic() ? 2 : 1;
        if (!instanceScript->GetKeystoneRunController()->Start(
            instanceMap->GetId(), instanceMap->GetInstanceId(),
            uint8(instanceMap->GetDifficulty()), difficultyMask,
            keyRecord.Level, player->GetGUIDLow(), item->GetGUIDLow(), roster))
        {
            player->GetSession()->SendNotification("Keystone activation failed. Check the dungeon configuration and try again.");
            return true;
        }

        return true;
    }
};

void AddSC_keystone_pilot()
{
    new item_keystone_pilot();
}
