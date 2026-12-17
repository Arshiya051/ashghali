/*
 * WoWSource434_V10 - Rated 1v1 Arena commands
 */

#include "Arena1v1Mgr.h"
#include "Battleground.h"

#include "Chat.h"
#include "Player.h"
#include "PlayerBotMgr.h"
#include "ScriptMgr.h"

class arena1v1_commandscript : public CommandScript
{
public:
    arena1v1_commandscript() : CommandScript("arena1v1_commandscript") { }

    ChatCommand* GetCommands() const
    {
        static ChatCommand arena1v1CommandTable[] =
        {
            { "join",   SEC_PLAYER, false, &HandleJoin,   "", NULL },
            { "leave",  SEC_PLAYER, false, &HandleLeave,  "", NULL },
            { "status", SEC_PLAYER, false, &HandleStatus, "", NULL },
            { "rating", SEC_PLAYER, false, &HandleRating, "", NULL },
            { NULL,     0,          false, NULL,          "", NULL }
        };

        static ChatCommand commandTable[] =
        {
            { "1v1", SEC_PLAYER, false, NULL, "", arena1v1CommandTable },
            { NULL,  0,          false, NULL, "", NULL }
        };

        return commandTable;
    }

private:
    static bool HandleJoin(ChatHandler* handler, char const* /*args*/)
    {
        Player* player = handler->GetSession()->GetPlayer();

        if (player->InBattleground())
        {
            handler->SendSysMessage("You are already in a Battleground/Arena.");
            return true;
        }

        if (sArena1v1Mgr->IsQueued(player->GetGUID()))
        {
            handler->SendSysMessage("You are already queued for 1v1 Rated Arena.");
            return true;
        }

        if (player->InBattlegroundQueue())
        {
            handler->SendSysMessage("Leave your other Battleground/Arena queue first.");
            return true;
        }

        if (player->duel)
        {
            handler->SendSysMessage("You cannot queue while in a duel.");
            return true;
        }

        if (sArena1v1Mgr->Join(player))
        {
            if (sArena1v1Mgr->IsQueued(player->GetGUID()))
            {
                handler->SendSysMessage("You joined the 1v1 Rated Arena queue. If nobody joins in time, a bot opponent is added.");
                sPlayerBotMgr->Arena1v1Watch(player);
            }
            else
                handler->SendSysMessage("A 1v1 Rated Arena match was created for you.");
        }
        else
            handler->SendSysMessage("Unable to join the 1v1 Rated Arena queue.");

        return true;
    }

    static bool HandleLeave(ChatHandler* handler, char const* /*args*/)
    {
        Player* player = handler->GetSession()->GetPlayer();

        if (!sArena1v1Mgr->Leave(player))
            handler->SendSysMessage("You are not queued for or playing a 1v1 Rated Arena.");
        else
            handler->SendSysMessage("You left the 1v1 Rated Arena.");

        return true;
    }

    static bool HandleStatus(ChatHandler* handler, char const* /*args*/)
    {
        Player* player = handler->GetSession()->GetPlayer();
        Arena1v1Rating rating = sArena1v1Mgr->GetRating(player->GetGUID());

        if (player->InBattleground() && player->GetBattleground() &&
            player->GetBattleground()->isArena() &&
            player->GetBattleground()->isRated() &&
            player->GetBattleground()->GetArenaType() == 1)
        {
            handler->PSendSysMessage(
                "1v1 Rated Arena: IN MATCH. Rating: %u, MMR: %u.",
                rating.Rating, rating.MatchmakerRating);
        }
        else if (sArena1v1Mgr->IsQueued(player->GetGUID()))
        {
            handler->PSendSysMessage(
                "1v1 Rated Arena: QUEUED. Queue size: %u. Rating: %u, MMR: %u.",
                sArena1v1Mgr->GetQueueSize(), rating.Rating, rating.MatchmakerRating);
        }
        else
        {
            handler->PSendSysMessage(
                "1v1 Rated Arena: IDLE. Rating: %u, MMR: %u. Season: %u games / %u wins.",
                rating.Rating, rating.MatchmakerRating,
                rating.SeasonGames, rating.SeasonWins);
        }

        return true;
    }

    static bool HandleRating(ChatHandler* handler, char const* /*args*/)
    {
        Player* player = handler->GetSession()->GetPlayer();
        Arena1v1Rating rating = sArena1v1Mgr->GetRating(player->GetGUID());

        handler->PSendSysMessage(
            "1v1 Rating: %u | MMR: %u | Week: %u/%u | Season: %u/%u.",
            rating.Rating, rating.MatchmakerRating,
            rating.WeekWins, rating.WeekGames,
            rating.SeasonWins, rating.SeasonGames);

        return true;
    }
};

void AddSC_arena1v1_commandscript()
{
    new arena1v1_commandscript();
}
