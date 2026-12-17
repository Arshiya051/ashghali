#include "ScriptedGossip.h"
#include "ScriptMgr.h"
#include "InstanceScript.h"
#include "end_time.h"
#include "Spell.h"
#include "GameObjectAI.h"

enum InstanceTeleporter
{
    START_TELEPORT          = 1,
    JAINA_TELEPORT          = 2,
    SYLVANAS_TELEPORT       = 3,
    TYRANDE_TELEPORT        = 4,
    BAINE_TELEPORT          = 5,
    MUROZOND_TELEPORT       = 6
};

class end_time_teleport : public GameObjectScript
{
public:
    end_time_teleport() : GameObjectScript("end_time_teleport") { }

    struct end_time_teleportAI : public GameObjectAI
    {
        explicit end_time_teleportAI(GameObject* go) : GameObjectAI(go) { }

        bool GossipHello(Player* player)
        {
            // Clear previous gossip entries to prevent duplicate destinations.
            player->PlayerTalkClass->ClearMenus();
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "Back to Nozdormu",
                GOSSIP_SENDER_MAIN, START_TELEPORT);

            InstanceScript* instance = go->GetInstanceScript();
            if (instance)
            {
                // The first four bosses are always available.
                // No boss-kill condition is required for these teleports.
                player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "Azure Dragonshrine",
                    GOSSIP_SENDER_MAIN, JAINA_TELEPORT);

                player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "Obsidian Dragonshrine",
                    GOSSIP_SENDER_MAIN, BAINE_TELEPORT);

                player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "Emerald Dragonshrine",
                    GOSSIP_SENDER_MAIN, TYRANDE_TELEPORT);

                player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "Ruby Dragonshrine",
                    GOSSIP_SENDER_MAIN, SYLVANAS_TELEPORT);

                // Only the final boss requires all four previous bosses to be DONE.
                if (instance->GetBossState(BOSS_ECHO_OF_JAINA) == DONE &&
                    instance->GetBossState(BOSS_ECHO_OF_BAINE) == DONE &&
                    instance->GetBossState(BOSS_ECHO_OF_TYRANDE) == DONE &&
                    instance->GetBossState(BOSS_ECHO_OF_SYLVANAS) == DONE &&
                    instance->GetBossState(BOSS_MUROZOND) != DONE &&
                    instance->GetBossState(BOSS_MUROZOND) != IN_PROGRESS)
                {
                    player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "Bronze Dragonshrine",
                        GOSSIP_SENDER_MAIN, MUROZOND_TELEPORT);
                }
            }

            player->SEND_GOSSIP_MENU(player->GetGossipTextId(go), go->GetGUID());
            return true;
        }

        void UpdateAI(uint32 /*diff*/) { }
    };

    bool OnGossipSelect(Player* player, GameObject* go, uint32 /*sender*/, uint32 action)
    {
        if (!player->getAttackers().empty())
        {
            player->CLOSE_GOSSIP_MENU();
            return true;
        }

        InstanceScript* instance = go->GetInstanceScript();
        if (!instance)
        {
            player->CLOSE_GOSSIP_MENU();
            return true;
        }

        // Validate again when selected so stale menus cannot send a player
        // to an encounter that is already in progress or completed.
        switch (action)
        {
            case START_TELEPORT:
                player->TeleportTo(938, 3711.591064f, -375.388763f, 113.064049f, 2.235886f);
                break;

            case JAINA_TELEPORT:
                player->TeleportTo(938, 2997.370850f, 570.221863f, 25.307350f, 5.543086f);
                break;

            case BAINE_TELEPORT:
                player->TeleportTo(938, 4343.328613f, 1294.588135f, 147.503693f, 0.765022f);
                break;

            case TYRANDE_TELEPORT:
                player->TeleportTo(938, 2948.708740f, 68.523956f, 9.076958f, 3.289821f);
                break;

            case SYLVANAS_TELEPORT:
                player->TeleportTo(938, 3833.332520f, 1101.351929f, 83.412987f, 3.786126f);
                break;

            case MUROZOND_TELEPORT:
                if (instance->GetBossState(BOSS_ECHO_OF_JAINA) != DONE ||
                    instance->GetBossState(BOSS_ECHO_OF_BAINE) != DONE ||
                    instance->GetBossState(BOSS_ECHO_OF_TYRANDE) != DONE ||
                    instance->GetBossState(BOSS_ECHO_OF_SYLVANAS) != DONE ||
                    instance->GetBossState(BOSS_MUROZOND) == DONE ||
                    instance->GetBossState(BOSS_MUROZOND) == IN_PROGRESS)
                    break;
                player->TeleportTo(938, 4034.731689f, -565.322571f, 204.115982f, 0.900728f);
                break;

            default:
                break;
        }

        player->CLOSE_GOSSIP_MENU();
        return true;
    }

    GameObjectAI* GetAI(GameObject* go) const
    {
        return new end_time_teleportAI(go);
    }
};

void AddSC_end_time_teleport()
{
    new end_time_teleport();
}
