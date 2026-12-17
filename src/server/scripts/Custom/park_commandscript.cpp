/*
 * Custom Park Teleport / Safe Area Script
 * WoWSource434_V10 / Cataclysm 4.3.4
 *
 * Commands available to normal players:
 *   .park
 *   .p
 *
 * Destination:
 *   Map: 0
 *   Zone: 45
 *   Area: 2401
 *   Phase: 4294967295
 *   X: -1844.776978
 *   Y: -4240.014648
 *   Z: 5.635194
 *   O: 1.088205
 *
 * The park is protected as a Sanctuary for both factions.
 * Cross-faction attacks are blocked there, while normal duels remain allowed.
 */

#include "Chat.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "Language.h"
#include "MapManager.h"

namespace ParkCommand
{
    static const uint32 MAP_ID        = 0;
    static const uint32 ZONE_ID       = 45;
    static const uint32 AREA_ID       = 2401;
    static const uint32 PHASE_MASK    = 0xFFFFFFFF;

    static const float PARK_X         = -1844.776978f;
    static const float PARK_Y         = -4240.014648f;
    static const float PARK_Z         = 5.635194f;
    static const float PARK_O         = 1.088205f;

    static bool IsPark(Player* player)
    {
        return player &&
               player->GetMapId() == MAP_ID &&
               player->GetZoneId() == ZONE_ID &&
               player->GetAreaId() == AREA_ID;
    }

    static void SetParkProtection(Player* player, bool enable)
    {
        if (!player)
            return;

        uint8 flags = player->GetByteValue(UNIT_FIELD_BYTES_2, 1);

        if (enable)
        {
            // Sanctuary blocks PvP attacks in Unit::_IsValidAttackTarget().
            // The core checks the duel exception before the sanctuary check,
            // so normal duels are still allowed inside the park.
            flags |= UNIT_BYTE2_FLAG_SANCTUARY;
            player->SetByteValue(UNIT_FIELD_BYTES_2, 1, flags);

            // Keep normal PvP disabled while inside the park.
            player->SetPvP(false);
            player->ResetContestedPvP();
        }
        else
        {
            flags &= ~UNIT_BYTE2_FLAG_SANCTUARY;
            player->SetByteValue(UNIT_FIELD_BYTES_2, 1, flags);
        }
    }

    static bool HandleParkCommand(ChatHandler* handler, const char* /*args*/)
    {
        Player* player = handler->GetSession()->GetPlayer();
        if (!player)
            return false;

        if (player->isInCombat())
        {
            handler->SendSysMessage("You cannot use .park while you are in combat.");
            return true;
        }

        if (player->duel)
        {
            handler->SendSysMessage("You cannot use .park while you are in a duel.");
            return true;
        }

        MapEntry const* map = sMapStore.LookupEntry(MAP_ID);
        if (!map || map->IsBattlegroundOrArena())
        {
            handler->SendSysMessage("The park destination is invalid.");
            return false;
        }

        if (player->isInFlight())
        {
            player->GetMotionMaster()->MovementExpired();
            player->CleanupAfterTaxiFlight();
        }
        else
            player->SaveRecallPosition();

        if (!player->TeleportTo(MAP_ID, PARK_X, PARK_Y, PARK_Z, PARK_O))
        {
            handler->SendSysMessage("Teleport to the park failed.");
            return false;
        }

        // The requested destination uses the full phase mask.
        player->SetPhaseMask(PHASE_MASK, true);

        // Apply protection immediately; OnUpdateZone will also maintain it
        // whenever the player enters/leaves Area 2401.
        SetParkProtection(player, true);

        handler->SendSysMessage("You have been teleported to the Park. Cross-faction PvP is disabled; duels are allowed.");
        return true;
    }

    class park_commandscript : public CommandScript
    {
    public:
        park_commandscript() : CommandScript("park_commandscript") { }

        ChatCommand* GetCommands() const
        {
            static ChatCommand commandTable[] =
            {
                { "park", SEC_PLAYER, false, &HandleParkCommand, "", NULL },
                { "p",    SEC_PLAYER, false, &HandleParkCommand, "", NULL },
                { NULL,   0,           false, NULL,               "", NULL }
            };

            return commandTable;
        }
    };

    class park_playerscript : public PlayerScript
    {
    public:
        park_playerscript() : PlayerScript("park_playerscript") { }

        void OnLogin(Player* player)
        {
            SetParkProtection(player, IsPark(player));
        }

        void OnUpdateZone(Player* player, uint32 newZone, uint32 newArea)
        {
            bool inPark = player &&
                          player->GetMapId() == MAP_ID &&
                          newZone == ZONE_ID &&
                          newArea == AREA_ID;

            SetParkProtection(player, inPark);
        }
    };
}

void AddSC_park_commandscript()
{
    new ParkCommand::park_commandscript();
    new ParkCommand::park_playerscript();
}
