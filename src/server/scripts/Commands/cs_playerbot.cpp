/*
 * PlayerBots (Cataclysm 4.3.4) - chat commands.
 *
 *   .partybot add <class> [role] [level] [spec]   create a bot that joins your group
 *   .partybot clone                               bot with the gear/spec of your selected player
 *   .partybot remove [all]                        remove the selected bot / all your bots
 *   .partybot setrole <tank|healer|melee|ranged|auto> [spec 0-2]
 *   .partybot spec <0-2>
 *   .partybot pause | resume | stay | follow
 *   .partybot order <flag|capture|attack|defend|follow|stay|assist|none> [all]   orders for the bots (battleground: the bots of your team)
 *   .partybot attack | target | clear             party bots attack your selected target / stop
 *   .partybot list
 *   .partybot tactic [boss]                       what the bots know about an encounter
 *   .partybot status                              diagnostics of the selected bot (known spells, state)
 *   .partybot ccmark <0-8> / focusmark <0-8>      raid icon the bots crowd control / focus (0 = off)
 *   .battlebot add <alliance|horde> <class> [level] [role]
 *   .battlebot go <av|wsg|ab|eots|sota|ioc|tp|bfg> [perTeam] [level]
 *   .battlebot remove | list | status | restart
 */

#include "Chat.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ObjectAccessor.h"
#include "Language.h"
#include "World.h"
#include "Battleground.h"
#include "BattlegroundMgr.h"
#include "PlayerBotMgr.h"
#include "PlayerBotAI.h"
#include "PartyBotAI.h"
#include "BattleBotAI.h"
#include "BossTactics.h"
#include <algorithm>
#include "Group.h"
#include <cstdlib>
#include <cstring>
#include <string>

namespace
{
    std::string NextToken(char*& args)
    {
        if (!args)
            return "";
        while (*args == ' ')
            ++args;
        char* start = args;
        while (*args && *args != ' ')
            ++args;
        std::string token(start, args - start);
        while (*args == ' ')
            ++args;
        return token;
    }

    bool IsNumber(std::string const& s)
    {
        if (s.empty())
            return false;
        for (size_t i = 0; i < s.size(); ++i)
            if (s[i] < '0' || s[i] > '9')
                return false;
        return true;
    }

    std::string Lower(std::string s)
    {
        for (size_t i = 0; i < s.size(); ++i)
            if (s[i] >= 'A' && s[i] <= 'Z')
                s[i] = s[i] - 'A' + 'a';
        return s;
    }

    // The bot the command is about: selected target, otherwise nothing
    Player* SelectedOwnedBot(ChatHandler* handler)
    {
        Player* me = handler->GetSession()->GetPlayer();
        Player* target = handler->getSelectedPlayer();
        if (!target || !sPlayerBotMgr->IsBot(target))
        {
            handler->SendSysMessage("Select one of your bots first.");
            return NULL;
        }
        PlayerBotAI* ai = sPlayerBotMgr->GetAI(target);
        if (!ai || ai->GetOwnerGuid() != me->GetGUID())
        {
            handler->SendSysMessage("That bot does not belong to you.");
            return NULL;
        }
        return target;
    }

    uint32 BgFromString(std::string const& s)
    {
        if (s == "av")   return BATTLEGROUND_AV;
        if (s == "wsg" || s == "ws") return BATTLEGROUND_WS;
        if (s == "ab")   return BATTLEGROUND_AB;
        if (s == "eots" || s == "ey") return BATTLEGROUND_EY;
        if (s == "sota") return BATTLEGROUND_SA;
        if (s == "ioc")  return BATTLEGROUND_IC;
        if (s == "tp")   return BATTLEGROUND_TP;
        if (s == "bfg")  return BATTLEGROUND_BFG;
        return 0;
    }
}

class playerbot_commandscript : public CommandScript
{
public:
    playerbot_commandscript() : CommandScript("playerbot_commandscript") { }

    ChatCommand* GetCommands() const
    {
        static ChatCommand partybotCommandTable[] =
        {
            { "add",        SEC_PLAYER, false, &HandleAdd,        "", NULL },
            { "clone",      SEC_PLAYER, false, &HandleClone,      "", NULL },
            { "dungeon",    SEC_PLAYER, false, &HandleDungeon,    "", NULL },
            { "fill",       SEC_PLAYER, false, &HandleDungeon,    "", NULL },
            { "remove",     SEC_PLAYER, false, &HandleRemove,     "", NULL },
            { "setrole",    SEC_PLAYER, false, &HandleSetRole,    "", NULL },
            { "spec",       SEC_PLAYER, false, &HandleSpec,       "", NULL },
            { "pause",      SEC_PLAYER, false, &HandlePause,      "", NULL },
            { "resume",     SEC_PLAYER, false, &HandleResume,     "", NULL },
            { "stay",       SEC_PLAYER, false, &HandleStay,       "", NULL },
            { "follow",     SEC_PLAYER, false, &HandleFollow,     "", NULL },
            { "order",      SEC_PLAYER, false, &HandleOrder,      "", NULL },
            { "attack",     SEC_PLAYER, false, &HandleAttack,     "", NULL },
            { "target",     SEC_PLAYER, false, &HandleAttack,     "", NULL },
            { "clear",      SEC_PLAYER, false, &HandleClear,      "", NULL },
            { "list",       SEC_PLAYER, false, &HandleList,       "", NULL },
            { "status",     SEC_PLAYER, false, &HandleStatus,     "", NULL },
            { "tactic",     SEC_PLAYER, false, &HandleTactic,     "", NULL },
            { "ccmark",     SEC_PLAYER, false, &HandleCcMark,     "", NULL },
            { "focusmark",  SEC_PLAYER, false, &HandleFocusMark,  "", NULL },
            { NULL,         0,          false, NULL,              "", NULL }
        };

        static ChatCommand battlebotCommandTable[] =
        {
            { "add",        SEC_GAMEMASTER, false, &HandleBgAdd,    "", NULL },
            { "go",         SEC_GAMEMASTER, false, &HandleBgGo,     "", NULL },
            { "remove",     SEC_GAMEMASTER, false, &HandleBgRemove, "", NULL },
            { "list",       SEC_GAMEMASTER, false, &HandleBgList,   "", NULL },
            { "status",     SEC_GAMEMASTER, false, &HandleBgStatus, "", NULL },
            { "restart",    SEC_GAMEMASTER, false, &HandleBgRestart,"", NULL },
            { NULL,         0,              false, NULL,            "", NULL }
        };

        static ChatCommand bgPlayerTable[] =
        {
            { "join",   SEC_PLAYER, false, &HandleBgJoin,  "", NULL },
            { "leave",  SEC_PLAYER, false, &HandleBgLeave, "", NULL },
            { NULL,     0,          false, NULL,           "", NULL }
        };
        static ChatCommand arena2Table[] =
        {
            { "join",   SEC_PLAYER, false, &HandleArena2Join,  "", NULL },
            { "practice", SEC_PLAYER, false, &HandleArena2Practice, "", NULL },
            { "rating", SEC_PLAYER, false, &HandleArena2Rating, "", NULL },
            { "leave",  SEC_PLAYER, false, &HandleArenaLeave,  "", NULL },
            { NULL,     0,          false, NULL,               "", NULL }
        };
        static ChatCommand arena3Table[] =
        {
            { "join",   SEC_PLAYER, false, &HandleArena3Join,  "", NULL },
            { "practice", SEC_PLAYER, false, &HandleArena3Practice, "", NULL },
            { "rating", SEC_PLAYER, false, &HandleArena3Rating, "", NULL },
            { "leave",  SEC_PLAYER, false, &HandleArenaLeave,  "", NULL },
            { NULL,     0,          false, NULL,               "", NULL }
        };
        static ChatCommand arena5Table[] =
        {
            { "join",   SEC_PLAYER, false, &HandleArena5Join,  "", NULL },
            { "practice", SEC_PLAYER, false, &HandleArena5Practice, "", NULL },
            { "rating", SEC_PLAYER, false, &HandleArena5Rating, "", NULL },
            { "leave",  SEC_PLAYER, false, &HandleArenaLeave,  "", NULL },
            { NULL,     0,          false, NULL,               "", NULL }
        };

        static ChatCommand commandTable[] =
        {
            { "partybot",   SEC_PLAYER,     false, NULL, "", partybotCommandTable },
            { "battlebot",  SEC_GAMEMASTER, false, NULL, "", battlebotCommandTable },
            { "bg",         SEC_PLAYER,     false, NULL, "", bgPlayerTable },
            { "2v2",        SEC_PLAYER,     false, NULL, "", arena2Table },
            { "3v3",        SEC_PLAYER,     false, NULL, "", arena3Table },
            { "5v5",        SEC_PLAYER,     false, NULL, "", arena5Table },
            { NULL,         0,              false, NULL, "", NULL }
        };
        return commandTable;
    }

    // ---------------------------------------------------------------------------------------
    // .2v2 / .3v3 / .5v5 join | leave : missing team mates are created as bots, the opponents come from the on-demand arena bots
    // rated queue of the real arena team of the group
    static bool ArenaTeamQueue(ChatHandler* handler, uint8 type)
    {
        Player* player = handler->GetSession()->GetPlayer();
        if (!player)
            return false;
        std::string err = sPlayerBotMgr->ArenaTeamJoin(player, type);
        if (!err.empty())
            handler->SendSysMessage(err.c_str());
        return true;
    }
    static bool ArenaJoin(ChatHandler* handler, uint8 type)
    {
        Player* player = handler->GetSession()->GetPlayer();
        if (!player)
            return false;
        std::string err = sPlayerBotMgr->ArenaFillJoin(player, type);
        if (!err.empty())
            handler->SendSysMessage(err.c_str());
        else
            handler->PSendSysMessage("%ux%u arena: your team and the opponents are being prepared, the queue starts in a few seconds.", uint32(type), uint32(type));
        return true;
    }
    static bool HandleArena2Join(ChatHandler* handler, char const* /*args*/) { return ArenaTeamQueue(handler, 2); }
    static bool HandleArena2Practice(ChatHandler* handler, char const* /*args*/) { return ArenaJoin(handler, 2); }
    static bool HandleArena3Join(ChatHandler* handler, char const* /*args*/) { return ArenaTeamQueue(handler, 3); }
    static bool HandleArena3Practice(ChatHandler* handler, char const* /*args*/) { return ArenaJoin(handler, 3); }
    static bool HandleArena5Join(ChatHandler* handler, char const* /*args*/) { return ArenaTeamQueue(handler, 5); }
    static bool HandleArena5Practice(ChatHandler* handler, char const* /*args*/) { return ArenaJoin(handler, 5); }
    static bool ArenaRating(ChatHandler* handler, uint8 type)
    {
        Player* player = handler->GetSession()->GetPlayer();
        if (!player)
            return false;
        handler->SendSysMessage(sPlayerBotMgr->ArenaTeamRatingText(player, type).c_str());
        return true;
    }
    static bool HandleArena2Rating(ChatHandler* handler, char const* /*args*/) { return ArenaRating(handler, 2); }
    static bool HandleArena3Rating(ChatHandler* handler, char const* /*args*/) { return ArenaRating(handler, 3); }
    static bool HandleArena5Rating(ChatHandler* handler, char const* /*args*/) { return ArenaRating(handler, 5); }
    static bool HandleArenaLeave(ChatHandler* handler, char const* /*args*/)
    {
        Player* player = handler->GetSession()->GetPlayer();
        if (!player)
            return false;
        std::string err = sPlayerBotMgr->ArenaFillLeave(player);
        handler->SendSysMessage(err.empty() ? "You left the arena queue." : err.c_str());
        return true;
    }

    // ---------------------------------------------------------------------------------------
    static bool HandleAdd(ChatHandler* handler, char const* cargs)
    {
        Player* me = handler->GetSession()->GetPlayer();
        char* args = const_cast<char*>(cargs);
        std::string clsStr = NextToken(args);
        if (clsStr.empty())
        {
            handler->SendSysMessage("Usage: .partybot add <class> [role] [level] [spec 0-2]");
            handler->SendSysMessage("Classes: warrior paladin hunter rogue priest dk shaman mage warlock druid");
            handler->SetSentErrorMessage(true);
            return false;
        }
        uint8 cls = PlayerBotMgr::ClassFromString(clsStr);
        if (!cls)
        {
            handler->SendSysMessage("Unknown class.");
            handler->SetSentErrorMessage(true);
            return false;
        }

        BotRole role = BOT_ROLE_AUTO;
        uint32 level = 0;
        int spec = -1;
        for (std::string t = NextToken(args); !t.empty(); t = NextToken(args))
        {
            if (IsNumber(t))
            {
                uint32 n = uint32(atoi(t.c_str()));
                if (n <= 2 && level == 0 && t.size() == 1)
                    spec = int(n);
                else
                    level = n;
            }
            else
            {
                BotRole r = PlayerBotMgr::RoleFromString(Lower(t));
                if (r == BOT_ROLE_INVALID)
                {
                    handler->PSendSysMessage("Unknown role '%s' (tank, healer, melee, ranged, auto).", t.c_str());
                    handler->SetSentErrorMessage(true);
                    return false;
                }
                role = r;
            }
        }

        std::string err = sPlayerBotMgr->AddPartyBot(me, cls, 0, uint8(level > 255 ? 255 : level), role, int8(spec));
        if (!err.empty())
        {
            handler->SendSysMessage(err.c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        handler->SendSysMessage("Bot is being created, it will join your group in a moment.");
        return true;
    }

    // .partybot dungeon [5|10|25]  - fills your group with bots (1 tank, 1 healer, 3 dps for a dungeon) according to your own role
    static bool HandleDungeon(ChatHandler* handler, char const* cargs)
    {
        Player* me = handler->GetSession()->GetPlayer();
        char* args = const_cast<char*>(cargs);
        std::string t = NextToken(args);
        uint32 size = 5;
        if (!t.empty() && IsNumber(t))
            size = uint32(atoi(t.c_str()));
        uint32 added = 0;
        std::string summary;
        std::string err = sPlayerBotMgr->FillParty(me, uint8(size > 255 ? 255 : size), added, summary);
        if (!summary.empty())
            handler->SendSysMessage(summary.c_str());
        if (!err.empty())
        {
            handler->SendSysMessage(err.c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        if (added)
            handler->SendSysMessage("The bots join your group in a moment; then open the Dungeon Finder and queue as a group.");
        return true;
    }

    static bool HandleClone(ChatHandler* handler, char const* /*args*/)
    {
        Player* me = handler->GetSession()->GetPlayer();
        Player* target = handler->getSelectedPlayer();
        if (!target)
            target = me;
        std::string err = sPlayerBotMgr->CloneBot(me, target);
        if (!err.empty())
        {
            handler->SendSysMessage(err.c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        handler->SendSysMessage("Clone is being created.");
        return true;
    }

    static bool HandleRemove(ChatHandler* handler, char const* cargs)
    {
        Player* me = handler->GetSession()->GetPlayer();
        char* args = const_cast<char*>(cargs);
        if (Lower(NextToken(args)) == "all")
        {
            uint32 n = sPlayerBotMgr->RemoveAllBots(me);
            handler->PSendSysMessage("Removed %u bot(s).", n);
            return true;
        }
        Player* bot = SelectedOwnedBot(handler);
        if (!bot)
        {
            handler->SetSentErrorMessage(true);
            return false;
        }
        sPlayerBotMgr->RemoveBot(bot);
        handler->SendSysMessage("Bot removed.");
        return true;
    }

    static bool HandleSetRole(ChatHandler* handler, char const* cargs)
    {
        Player* bot = SelectedOwnedBot(handler);
        if (!bot)
        {
            handler->SetSentErrorMessage(true);
            return false;
        }
        char* args = const_cast<char*>(cargs);
        std::string r = Lower(NextToken(args));
        BotRole role = PlayerBotMgr::RoleFromString(r);
        if (role == BOT_ROLE_INVALID)
        {
            handler->SendSysMessage("Usage: .partybot setrole <tank|healer|melee|ranged|auto> [spec 0-2]");
            handler->SetSentErrorMessage(true);
            return false;
        }
        std::string s = NextToken(args);
        int spec = IsNumber(s) ? atoi(s.c_str()) : -1;
        if (spec > 2)
            spec = -1;
        sPlayerBotMgr->GetAI(bot)->SetRole(role, int8(spec));
        handler->PSendSysMessage("%s is now %s.", bot->GetName().c_str(), PlayerBotMgr::RoleName(sPlayerBotMgr->GetAI(bot)->GetRole()));
        return true;
    }

    static bool HandleSpec(ChatHandler* handler, char const* cargs)
    {
        Player* bot = SelectedOwnedBot(handler);
        if (!bot)
        {
            handler->SetSentErrorMessage(true);
            return false;
        }
        if (!cargs || !IsNumber(cargs) || atoi(cargs) > 2)
        {
            handler->SendSysMessage("Usage: .partybot spec <0-2> (0/1/2 = first/second/third talent tree)");
            handler->SetSentErrorMessage(true);
            return false;
        }
        sPlayerBotMgr->GetAI(bot)->SetRole(BOT_ROLE_AUTO, int8(atoi(cargs)));
        handler->PSendSysMessage("%s switched to tree %d (%s).", bot->GetName().c_str(), atoi(cargs), PlayerBotMgr::RoleName(sPlayerBotMgr->GetAI(bot)->GetRole()));
        return true;
    }

    static bool SetPaused(ChatHandler* handler, bool paused)
    {
        Player* me = handler->GetSession()->GetPlayer();
        Player* target = handler->getSelectedPlayer();
        std::vector<Player*> bots;
        if (target && sPlayerBotMgr->IsBot(target))
        {
            PlayerBotAI* ai = sPlayerBotMgr->GetAI(target);
            if (ai && ai->GetOwnerGuid() == me->GetGUID())
                bots.push_back(target);
        }
        else
            sPlayerBotMgr->GetOwnedBots(me->GetGUID(), bots);
        for (size_t i = 0; i < bots.size(); ++i)
            sPlayerBotMgr->GetAI(bots[i])->SetPaused(paused);
        handler->PSendSysMessage("%u bot(s) %s.", uint32(bots.size()), paused ? "paused" : "resumed");
        return true;
    }
    static bool HandlePause(ChatHandler* handler, char const*) { return SetPaused(handler, true); }
    static bool HandleResume(ChatHandler* handler, char const*) { return SetPaused(handler, false); }

    static bool SetStayAll(ChatHandler* handler, bool stay)
    {
        Player* me = handler->GetSession()->GetPlayer();
        std::vector<Player*> bots;
        sPlayerBotMgr->GetOwnedBots(me->GetGUID(), bots);
        for (size_t i = 0; i < bots.size(); ++i)
            if (PartyBotAI* ai = dynamic_cast<PartyBotAI*>(sPlayerBotMgr->GetAI(bots[i])))
                ai->SetStay(stay);
        handler->PSendSysMessage("%u bot(s) %s.", uint32(bots.size()), stay ? "will stay here" : "follow you again");
        return true;
    }
    static bool HandleStay(ChatHandler* handler, char const*) { return SetStayAll(handler, true); }
    static bool HandleFollow(ChatHandler* handler, char const*) { return SetStayAll(handler, false); }

    // ---- orders ----------------------------------------------------------------------------
    static uint32 OrderFromString(std::string const& o)
    {
        if (o == "flag")    return ORDER_FLAG;
        if (o == "capture" || o == "banner" || o == "base") return ORDER_CAPTURE;
        if (o == "attack")  return ORDER_ATTACK;
        if (o == "defend")  return ORDER_DEFEND;
        if (o == "follow")  return ORDER_FOLLOW;
        if (o == "stay")    return ORDER_STAY;
        if (o == "assist")  return ORDER_ASSIST;
        if (o == "none" || o == "clear" || o == "free") return ORDER_NONE;
        return ORDER_MAX;
    }

    // all bots of the player's own team in his battleground / arena (or only the selected one)
    static void CollectBgBots(ChatHandler* handler, bool all, std::vector<BattleBotAI*>& out)
    {
        Player* me = handler->GetSession()->GetPlayer();
        Battleground* bg = me->GetBattleground();
        if (!bg)
            return;
        Player* sel = handler->getSelectedPlayer();
        BattleBotAI* only = NULL;
        if (!all && sel && sel != me && sPlayerBotMgr->IsBot(sel) && sel->GetBattleground() == bg && sel->GetBGTeam() == me->GetBGTeam())
            only = dynamic_cast<BattleBotAI*>(sPlayerBotMgr->GetAI(sel));
        if (only)
        {
            out.push_back(only);
            return;
        }
        Battleground::BattlegroundPlayerMap const& players = bg->GetPlayers();
        for (Battleground::BattlegroundPlayerMap::const_iterator itr = players.begin(); itr != players.end(); ++itr)
        {
            if (itr->second.Team != me->GetBGTeam() || itr->first == me->GetGUID())
                continue;
            Player* p = ObjectAccessor::FindPlayer(itr->first);
            if (!p || !sPlayerBotMgr->IsBot(p))
                continue;
            if (BattleBotAI* ai = dynamic_cast<BattleBotAI*>(sPlayerBotMgr->GetAI(p)))
                out.push_back(ai);
        }
    }

    static bool DoOrder(ChatHandler* handler, std::string const& o, bool all)
    {
        Player* me = handler->GetSession()->GetPlayer();
        uint32 order = OrderFromString(o);
        if (order == ORDER_MAX)
        {
            handler->SendSysMessage("Orders: flag capture attack defend follow stay assist none");
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (me->GetBattleground())
        {
            std::vector<BattleBotAI*> bots;
            CollectBgBots(handler, all, bots);
            if (bots.empty())
            {
                handler->SendSysMessage("No bots of your team here (select one, or use the 'all' button).");
                handler->SetSentErrorMessage(true);
                return false;
            }
            uint64 tgt = 0;
            if ((order == ORDER_ATTACK || order == ORDER_ASSIST) && me->GetSelectedUnit())
            {
                Unit* su = me->GetSelectedUnit();
                if (su != me && me->IsValidAttackTarget(su))
                    tgt = su->GetGUID();
                else if (order == ORDER_ATTACK)
                {
                    handler->SendSysMessage("Select an enemy first (the bots hunt around the enemy base without one).");
                }
            }
            for (size_t i = 0; i < bots.size(); ++i)
                bots[i]->SetOrder(order, me->GetGUID(), tgt);
            handler->PSendSysMessage("%u bot(s): %s.", uint32(bots.size()), o.c_str());
            return true;
        }

        // dungeon / raid / world: the bots of the player's group
        std::vector<Player*> bots;
        Player* sel = handler->getSelectedPlayer();
        if (!all && sel && sPlayerBotMgr->IsBot(sel) && sPlayerBotMgr->GetAI(sel) && sPlayerBotMgr->GetAI(sel)->GetOwnerGuid() == me->GetGUID())
            bots.push_back(sel);
        else
        {
            sPlayerBotMgr->GetOwnedBots(me->GetGUID(), bots);
            // bots of the group that belong to another real player (dungeon finder bots) obey every real player of the group
            if (Group* grp = me->GetGroup())
                for (GroupReference* gr = grp->GetFirstMember(); gr != NULL; gr = gr->next())
                {
                    Player* m = gr->getSource();
                    if (m && m != me && sPlayerBotMgr->IsBot(m) && std::find(bots.begin(), bots.end(), m) == bots.end() && dynamic_cast<PartyBotAI*>(sPlayerBotMgr->GetAI(m)))
                        bots.push_back(m);
                }
        }
        uint64 forced = 0;
        if (order == ORDER_ATTACK || order == ORDER_ASSIST)
        {
            Unit* t = (order == ORDER_ASSIST && me->GetVictim()) ? me->GetVictim() : me->GetSelectedUnit();
            if (!t || t == me || (t->GetTypeId() == TYPEID_PLAYER && sPlayerBotMgr->IsBot(t->ToPlayer())) || !me->IsValidAttackTarget(t))
            {
                handler->SendSysMessage("Select an enemy first.");
                handler->SetSentErrorMessage(true);
                return false;
            }
            forced = t->GetGUID();
        }
        uint32 n = 0;
        for (size_t i = 0; i < bots.size(); ++i)
        {
            PartyBotAI* ai = dynamic_cast<PartyBotAI*>(sPlayerBotMgr->GetAI(bots[i]));
            if (!ai)
                continue;
            ++n;
            if (order == ORDER_ATTACK || order == ORDER_ASSIST)
            {
                ai->SetForcedTarget(forced);
                ai->SetStay(false);
            }
            else if (order == ORDER_STAY)
                ai->SetStay(true);
            else
            {
                // follow / none / defend ...: come back to the owner
                ai->SetForcedTarget(0);
                ai->SetStay(false);
            }
        }
        handler->PSendSysMessage("%u bot(s): %s.", n, o.c_str());
        return true;
    }

    static bool HandleBgJoin(ChatHandler* handler, char const* cargs)
    {
        char* args = const_cast<char*>(cargs);
        uint32 bg = BgFromString(Lower(NextToken(args)));
        Player* me = handler->GetSession()->GetPlayer();
        if (!bg)
        {
            handler->SendSysMessage("Usage: .bg join <wsg|ab|av|eots|sota|ioc|tp|bfg>");
            return true;
        }
        std::string err = sPlayerBotMgr->BgJoin(me, bg);
        if (!err.empty())
            handler->SendSysMessage(err.c_str());
        else
            handler->SendSysMessage("Queued. If not enough real players come, bots fill both teams.");
        return true;
    }
    static bool HandleBgLeave(ChatHandler* handler, char const*)
    {
        std::string err = sPlayerBotMgr->BgLeave(handler->GetSession()->GetPlayer());
        handler->SendSysMessage(err.empty() ? "You left the battleground queue." : err.c_str());
        return true;
    }

    static bool HandleOrder(ChatHandler* handler, char const* cargs)
    {
        char* args = const_cast<char*>(cargs);
        std::string o = Lower(NextToken(args));
        bool all = Lower(NextToken(args)) == "all";
        return DoOrder(handler, o, all);
    }
    static bool HandleAttack(ChatHandler* handler, char const* cargs)
    {
        char* args = const_cast<char*>(cargs);
        return DoOrder(handler, "attack", Lower(NextToken(args)) == "all");
    }
    static bool HandleClear(ChatHandler* handler, char const* cargs)
    {
        char* args = const_cast<char*>(cargs);
        return DoOrder(handler, "none", Lower(NextToken(args)) == "all");
    }

    static bool HandleList(ChatHandler* handler, char const*)
    {
        Player* me = handler->GetSession()->GetPlayer();
        std::vector<Player*> bots;
        sPlayerBotMgr->GetOwnedBots(me->GetGUID(), bots);
        handler->PSendSysMessage("Your bots: %u / %u", uint32(bots.size()), sPlayerBotMgr->Cfg().maxPerPlayer);
        for (size_t i = 0; i < bots.size(); ++i)
        {
            PlayerBotAI* ai = sPlayerBotMgr->GetAI(bots[i]);
            handler->PSendSysMessage("  %s - %s, level %u, %s, tree %u%s", bots[i]->GetName().c_str(),
                PlayerBotMgr::ClassName(bots[i]->getClass()), uint32(bots[i]->getLevel()),
                ai ? PlayerBotMgr::RoleName(ai->GetRole()) : "?", ai ? uint32(ai->GetSpecIndex()) : 0u,
                (ai && ai->IsPaused()) ? " (paused)" : "");
        }
        return true;
    }

    // Diagnostics: shows which spells of the rotation the selected bot really knows
    static bool HandleStatus(ChatHandler* handler, char const* /*args*/)
    {
        Player* bot = SelectedOwnedBot(handler);
        if (!bot)
        {
            handler->SetSentErrorMessage(true);
            return false;
        }
        PartyBotAI* ai = dynamic_cast<PartyBotAI*>(sPlayerBotMgr->GetAI(bot));
        if (!ai)
        {
            handler->SendSysMessage("This bot has no party AI.");
            handler->SetSentErrorMessage(true);
            return false;
        }
        std::vector<std::string> lines;
        ai->Describe(lines);
        for (size_t i = 0; i < lines.size(); ++i)
            handler->SendSysMessage(lines[i].c_str());
        return true;
    }

    // What do the bots know about the selected boss (or the named encounter)?
    static bool HandleTactic(ChatHandler* handler, char const* args)
    {
        BossTactic const* tactic = NULL;
        if (args && *args)
            tactic = BossTactics::FindByName(args);
        else if (Unit* target = handler->getSelectedUnit())
            tactic = BossTactics::Find(target);
        if (!tactic)
        {
            handler->PSendSysMessage("No encounter data found. The bots know %u encounters; use .partybot tactic <boss name> or select the boss.", BossTactics::Count());
            handler->SetSentErrorMessage(true);
            return false;
        }
        std::vector<std::string> lines;
        BossTactics::Describe(tactic, lines);
        for (size_t i = 0; i < lines.size(); ++i)
            handler->SendSysMessage(lines[i].c_str());
        return true;
    }

    static bool HandleMark(ChatHandler* handler, char const* cargs, bool cc)
    {
        Player* me = handler->GetSession()->GetPlayer();
        if (!cargs || !IsNumber(cargs) || atoi(cargs) > 8)
        {
            handler->PSendSysMessage("Usage: .partybot %s <0-8>  (raid icon number, 0 = off)", cc ? "ccmark" : "focusmark");
            handler->SetSentErrorMessage(true);
            return false;
        }
        int icon = atoi(cargs) - 1;                     // -1 = off, 0..7 = icons
        if (cc)
            sPlayerBotMgr->SetCcMark(me->GetGUID(), int8(icon));
        else
            sPlayerBotMgr->SetFocusMark(me->GetGUID(), int8(icon));
        handler->PSendSysMessage("%s icon: %s", cc ? "Crowd control" : "Focus target", icon < 0 ? "off" : cargs);
        return true;
    }
    static bool HandleCcMark(ChatHandler* handler, char const* a) { return HandleMark(handler, a, true); }
    static bool HandleFocusMark(ChatHandler* handler, char const* a) { return HandleMark(handler, a, false); }

    // ---------------------------------------------------------------------------------------
    // battle bots
    static bool HandleBgAdd(ChatHandler* handler, char const* cargs)
    {
        char* args = const_cast<char*>(cargs);
        std::string team = Lower(NextToken(args));
        std::string clsStr = NextToken(args);
        uint32 teamId = (team == "alliance" || team == "a") ? ALLIANCE : (team == "horde" || team == "h") ? HORDE : 0;
        uint8 cls = PlayerBotMgr::ClassFromString(clsStr);
        if (!teamId || !cls)
        {
            handler->SendSysMessage("Usage: .battlebot add <alliance|horde> <class> [level] [role]");
            handler->SetSentErrorMessage(true);
            return false;
        }
        uint32 level = 0;
        BotRole role = BOT_ROLE_AUTO;
        for (std::string t = NextToken(args); !t.empty(); t = NextToken(args))
        {
            if (IsNumber(t))
                level = uint32(atoi(t.c_str()));
            else if (PlayerBotMgr::RoleFromString(Lower(t)) != BOT_ROLE_INVALID)
                role = PlayerBotMgr::RoleFromString(Lower(t));
        }
        if (!level)
            level = handler->GetSession()->GetPlayer()->getLevel();
        std::string err = sPlayerBotMgr->AddBattleBot(teamId, cls, uint8(level > 255 ? 255 : level), role, 0);
        if (!err.empty())
        {
            handler->SendSysMessage(err.c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        handler->SendSysMessage("Battle bot created.");
        return true;
    }

    // Creates bots that queue for the battleground so that real players get matches
    static bool HandleBgGo(ChatHandler* handler, char const* cargs)
    {
        char* args = const_cast<char*>(cargs);
        std::string bgName = Lower(NextToken(args));
        uint32 bgType = BgFromString(bgName);
        if (!bgType)
        {
            handler->SendSysMessage("Usage: .battlebot go <av|wsg|ab|eots|sota|ioc|tp|bfg> [perTeam] [level]");
            handler->SetSentErrorMessage(true);
            return false;
        }
        std::string a = NextToken(args);
        std::string b = NextToken(args);
        uint32 perTeam = IsNumber(a) ? uint32(atoi(a.c_str())) : 10;
        uint32 level = IsNumber(b) ? uint32(atoi(b.c_str())) : handler->GetSession()->GetPlayer()->getLevel();
        if (perTeam > 40)
            perTeam = 40;

        static uint8 const classes[] = { CLASS_WARRIOR, CLASS_PALADIN, CLASS_HUNTER, CLASS_ROGUE, CLASS_PRIEST,
                                         CLASS_DEATH_KNIGHT, CLASS_SHAMAN, CLASS_MAGE, CLASS_WARLOCK, CLASS_DRUID };
        uint32 created = 0;
        for (uint32 i = 0; i < perTeam * 2; ++i)
        {
            uint32 team = (i & 1) ? HORDE : ALLIANCE;
            uint8 cls = classes[urand(0, 9)];
            if (sPlayerBotMgr->AddBattleBot(team, cls, uint8(level), BOT_ROLE_AUTO, bgType).empty())
                ++created;
        }
        handler->PSendSysMessage("%u battle bot(s) are logging in and will queue for the battleground.", created);
        return true;
    }

    static bool HandleBgRemove(ChatHandler* handler, char const*)
    {
        std::vector<Player*> bots;
        sPlayerBotMgr->GetAllBots(bots);
        uint32 n = 0;
        for (size_t i = 0; i < bots.size(); ++i)
        {
            PlayerBotAI* ai = sPlayerBotMgr->GetAI(bots[i]);
            if (ai && ai->GetKind() == BOT_KIND_BATTLE && sPlayerBotMgr->RemoveBot(bots[i]))
                ++n;
        }
        handler->PSendSysMessage("Removed %u battle bot(s).", n);
        return true;
    }

    static bool HandleBgStatus(ChatHandler* handler, char const*)
    {
        handler->SendSysMessage(sPlayerBotMgr->BattleSystemStatus().c_str());
        return true;
    }

    static bool HandleBgRestart(ChatHandler* handler, char const*)
    {
        sPlayerBotMgr->RestartBattleSystem();
        handler->SendSysMessage("The permanent battle bots are removed and will be created again.");
        return true;
    }

    static bool HandleBgList(ChatHandler* handler, char const*)
    {
        std::vector<Player*> bots;
        sPlayerBotMgr->GetAllBots(bots);
        uint32 total = 0, inBg = 0, queued = 0;
        for (size_t i = 0; i < bots.size(); ++i)
        {
            PlayerBotAI* ai = sPlayerBotMgr->GetAI(bots[i]);
            if (!ai || ai->GetKind() != BOT_KIND_BATTLE)
                continue;
            ++total;
            if (bots[i]->InBattleground())
                ++inBg;
            else if (bots[i]->InBattlegroundQueue())
                ++queued;
        }
        handler->PSendSysMessage("Battle bots: %u (in battleground: %u, queued: %u). All bots on server: %u", total, inBg, queued, sPlayerBotMgr->TotalBots());
        return true;
    }
};

void AddSC_playerbot_commandscript()
{
    new playerbot_commandscript();
}
