/*
 * PlayerBots (Cataclysm 4.3.4) - permanent battleground / arena population.
 * GPL v2+, see PlayerBotMgr.h
 *
 * A few seconds after the server started, PerTeam bots of each faction are created (one after the other, so the
 * start does not lag) and stay online. They play one "activity" after the other (PlayerBots.Battle.Activities):
 *
 *   battleground : every bot queues alone in the core queue; real players are matched with them as well
 *   arena        : slot 0..N-1 of each faction form a group that joins the (unrated) skirmish queue
 *
 * When everybody is idle again the next activity starts. A queue that does not pop within QueueTimeoutSeconds is
 * abandoned and the bots move on to the next activity (e.g. a battleground that needs more players than PerTeam).
 */

#include "BotLog.h"
#include "PlayerBotMgr.h"
#include "PlayerBotAI.h"
#include "BattleBotAI.h"
#include "Battleground.h"
#include "BattlegroundMgr.h"
#include "Arena1v1Mgr.h"
#include "ArenaTeam.h"
#include "ArenaTeamMgr.h"
#include "BattlegroundQueue.h"
#include "DBCStores.h"
#include "DisableMgr.h"
#include "Chat.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "World.h"
#include "WorldSession.h"
#include <algorithm>
#include <cstdio>
#include <set>
#include <map>

namespace
{
    struct SlotDef { uint8 cls; BotRole role; };

    // Composition by slot (slot 0..4 is a complete group: a 2v2 / 3v3 gets the first two / three of them)
    SlotDef const SLOT_DEFS[10] =
    {
        { CLASS_WARRIOR,      BOT_ROLE_MELEE_DPS },     // 0  attacker
        { CLASS_PRIEST,       BOT_ROLE_HEALER    },     // 1  healer
        { CLASS_MAGE,         BOT_ROLE_RANGE_DPS },     // 2  defender
        { CLASS_ROGUE,        BOT_ROLE_MELEE_DPS },     // 3  attacker
        { CLASS_HUNTER,       BOT_ROLE_RANGE_DPS },     // 4  defender
        { CLASS_PALADIN,      BOT_ROLE_MELEE_DPS },     // 5  attacker
        { CLASS_DRUID,        BOT_ROLE_HEALER    },     // 6  healer
        { CLASS_WARLOCK,      BOT_ROLE_RANGE_DPS },     // 7  defender
        { CLASS_DEATH_KNIGHT, BOT_ROLE_MELEE_DPS },     // 8  attacker
        { CLASS_SHAMAN,       BOT_ROLE_HEALER    }      // 9  healer
    };

    std::string UpperTrim(std::string s)
    {
        std::string r;
        for (size_t i = 0; i < s.size(); ++i)
            if (s[i] != ' ' && s[i] != '\t')
                r += char(toupper((unsigned char)s[i]));
        return r;
    }

    // 0 = unknown; arenaType != 0 for arenas
    uint32 ParseActivity(std::string const& token, uint8& arenaType)
    {
        arenaType = 0;
        if (token == "RBG" || token == "RANDOM" || token == "RB") return BATTLEGROUND_RB;
        if (token == "WSG")  return BATTLEGROUND_WS;
        if (token == "AB")   return BATTLEGROUND_AB;
        if (token == "EOTS" || token == "EYE") return BATTLEGROUND_EY;
        if (token == "BFG")  return BATTLEGROUND_BFG;
        if (token == "TP")   return BATTLEGROUND_TP;
        if (token == "SOTA") return BATTLEGROUND_SA;
        if (token == "IOC")  return BATTLEGROUND_IC;
        if (token == "AV")   return BATTLEGROUND_AV;
        if (token == "ARENA2") { arenaType = 2; return BATTLEGROUND_AA; }
        if (token == "ARENA3") { arenaType = 3; return BATTLEGROUND_AA; }
        if (token == "ARENA5") { arenaType = 5; return BATTLEGROUND_AA; }
        return 0;
    }

    // Can this activity be played with the available bots right now? Returns an empty string when yes.
    std::string CheckFeasible(uint32 bgTypeId, uint8 arenaType, uint32 perTeam, uint32 level)
    {
        Battleground* bg = sBattlegroundMgr->GetBattlegroundTemplate(BattlegroundTypeId(bgTypeId));
        if (!bg)
            return "battleground template not found";
        if (DisableMgr::IsDisabledFor(DISABLE_TYPE_BATTLEGROUND, bgTypeId, NULL))
            return "disabled in disables table";
        if (!GetBattlegroundBracketByLevel(bg->GetMapId(), level))
            return "no PvP bracket for the bot level";
        if (arenaType)
        {
            if (arenaType > perTeam)
                return "needs more bots per team";
            return "";
        }
        if (bg->GetMinPlayersPerTeam() > perTeam)
        {
            char buf[96];
            snprintf(buf, sizeof(buf), "needs %u players per team (PerTeam is %u)", bg->GetMinPlayersPerTeam(), perTeam);
            return buf;
        }
        return "";
    }

    // Puts a group of arena bots into the unrated skirmish queue, exactly like the arena master would.
    struct RatedInfo
    {
        RatedInfo() : rated(false), teamId(0), rating(0), mmr(0) { }
        bool   rated;
        uint32 teamId;
        uint32 rating;
        uint32 mmr;
    };

    bool QueueArenaGroup(Player* leader, uint8 arenaType, RatedInfo const& ri)
    {
        Group* grp = leader->GetGroup();
        if (!grp)
            return false;
        Battleground* bg = sBattlegroundMgr->GetBattlegroundTemplate(BATTLEGROUND_AA);
        if (!bg)
            return false;
        BattlegroundTypeId bgTypeId = bg->GetTypeID();
        BattlegroundQueueTypeId queueType = BattlegroundMgr::BGQueueTypeId(bgTypeId, arenaType);
        PvPDifficultyEntry const* bracket = GetBattlegroundBracketByLevel(bg->GetMapId(), leader->getLevel());
        if (!bracket)
            return false;

        GroupJoinBattlegroundResult err = grp->CanJoinBattlegroundQueue(bg, queueType, arenaType, arenaType, false, 0);
        if (err)
        {
            BOTLOG_ERROR("PlayerBots: arena group of %s cannot join the %ux%u queue (error %u)", leader->GetName().c_str(), arenaType, arenaType, uint32(err));
            return false;
        }

        BattlegroundQueue& queue = sBattlegroundMgr->GetBattlegroundQueue(queueType);
        GroupQueueInfo* ginfo = queue.AddGroup(leader, grp, bgTypeId, bracket, arenaType, ri.rated, false, ri.rating, ri.mmr, ri.teamId);
        if (!ginfo)
            return false;

        for (GroupReference* itr = grp->GetFirstMember(); itr != NULL; itr = itr->next())
        {
            Player* member = itr->getSource();
            if (!member)
                continue;
            uint32 slot = member->AddBattlegroundQueueId(queueType);
            member->AddBattlegroundQueueJoinTime(bgTypeId, ginfo->JoinTime);
            WorldPacket data;
            sBattlegroundMgr->BuildBattlegroundStatusPacket(&data, bg, member, slot, STATUS_WAIT_QUEUE, 0, ginfo->JoinTime, arenaType);
            member->GetSession()->SendPacket(&data);
        }
        sBattlegroundMgr->ScheduleQueueUpdate(ri.mmr, arenaType, queueType, bgTypeId, bracket->GetBracketId());
        return true;
    }

    void DisbandBotGroup(Player* p)
    {
        if (Group* g = p->GetGroup())
            g->Disband();                       // deletes the group
    }

    bool IsFreeArenaBot(Player* p)
    {
        return p && p->IsInWorld() && p->isAlive() && !p->InBattleground() && !p->InBattlegroundQueue() && !p->IsBeingTeleported() && !p->isInCombat();
    }

    // A real arena team for the bots, so a rated (Conquest) match against them counts: the winner gets rating and Conquest points.
    // One team per faction and size, reused for ever; its rating is set to the rating of the real team before each match so the
    // rating change of the real players is a normal one. Returns the team id, 0 on failure.
    uint32 EnsureBotArenaTeam(std::vector<BattleBotAI*>& members, uint8 arenaType, uint32 factionTeam, uint32 rating)
    {
        char name[32];
        snprintf(name, sizeof(name), "PBot %s %ux%u", factionTeam == ALLIANCE ? "Ally" : "Horde", uint32(arenaType), uint32(arenaType));
        ArenaTeam* at = sArenaTeamMgr->GetArenaTeamByName(name);
        if (!at)
        {
            at = new ArenaTeam;
            if (!at->Create(members[0]->Me()->GetGUID(), arenaType, name, 0xFF0000FF, 1, 0xFFFFFFFF, 1, 0xFF000000))
            {
                delete at;
                return 0;
            }
            sArenaTeamMgr->AddArenaTeam(at);
        }
        for (uint8 k = 0; k < arenaType; ++k)
        {
            Player* p = members[k]->Me();
            if (p->GetArenaTeamId(at->GetSlot()) != at->GetId())
            {
                if (!at->AddMember(p->GetGUID()))
                    return 0;                       // e.g. the bot belongs to another team of that size
                if (p->GetArenaTeamId(at->GetSlot()) != at->GetId())
                    return 0;
            }
        }
        const_cast<ArenaTeamStats&>(at->GetStats()).Rating = uint16(rating > 65000 ? 65000 : rating);
        return at->GetId();
    }

    bool SlotLess(BattleBotAI* a, BattleBotAI* b) { return a->GetSlot() < b->GetSlot(); }

    // the battleground type (queue) a real player has been waiting in, or 0
    uint32 RealPlayersWaitingFor()
    {
        static uint32 const types[9] = { BATTLEGROUND_RB, BATTLEGROUND_WS, BATTLEGROUND_AB, BATTLEGROUND_EY, BATTLEGROUND_BFG, BATTLEGROUND_TP, BATTLEGROUND_SA, BATTLEGROUND_IC, BATTLEGROUND_AV };
        uint32 best = 0, bestWait = 0;
        uint32 now = getMSTime();
        for (int i = 0; i < 9; ++i)
        {
            BattlegroundQueue& q = sBattlegroundMgr->GetBattlegroundQueue(BattlegroundMgr::BGQueueTypeId(BattlegroundTypeId(types[i]), 0));
            for (uint32 br = 0; br < MAX_BATTLEGROUND_BRACKETS; ++br)
                for (uint32 list = BG_QUEUE_PREMADE_ALLIANCE; list <= BG_QUEUE_NORMAL_HORDE; ++list)
                    for (BattlegroundQueue::GroupsQueueType::const_iterator it = q.m_QueuedGroups[br][list].begin(); it != q.m_QueuedGroups[br][list].end(); ++it)
                    {
                        GroupQueueInfo* gi = *it;
                        if (gi->IsInvitedToBGInstanceGUID)
                            continue;
                        for (std::map<uint64, PlayerQueueInfo*>::const_iterator pi = gi->Players.begin(); pi != gi->Players.end(); ++pi)
                        {
                            Player* rp = ObjectAccessor::FindPlayer(pi->first);
                            if (rp && rp->GetSession() && !rp->GetSession()->IsBot())
                            {
                                uint32 w = getMSTimeDiff(gi->JoinTime, now);
                                if (!best || w > bestWait)
                                {
                                    best = types[i];
                                    bestWait = w;
                                }
                            }
                        }
                    }
        }
        return best;
    }

    // forms a group from the bots and queues it in the skirmish queue
    bool FormArenaGroup(std::vector<BattleBotAI*>& members, uint8 arenaType, RatedInfo const& ri)
    {
        if (members.size() < arenaType)
            return false;
        Group* group = new Group;
        if (!group->Create(members[0]->Me()))
        {
            delete group;
            return false;
        }
        sGroupMgr->AddGroup(group);
        for (uint8 k = 1; k < arenaType; ++k)
            group->AddMember(members[k]->Me());
        if (!QueueArenaGroup(members[0]->Me(), arenaType, ri))
        {
            for (uint8 k = 0; k < arenaType; ++k)
                members[k]->LeaveQueues();
            DisbandBotGroup(members[0]->Me());
            return false;
        }
        return true;
    }

    // Premade battleground squad: a group of bots of one faction queued as a PREMADE group. Premade groups never fill an
    // existing battleground, they always start a new one against the other faction's premade group - so every battleground the
    // bots open holds only one squad per side and keeps the remaining places for real players (who are drawn from the normal queue).
    bool QueueBgGroup(Player* leader, uint32 bgTypeIdRaw)
    {
        Group* grp = leader->GetGroup();
        if (!grp)
            return false;
        BattlegroundTypeId bgTypeId = BattlegroundTypeId(bgTypeIdRaw);
        Battleground* bg = sBattlegroundMgr->GetBattlegroundTemplate(bgTypeId);
        if (!bg)
            return false;
        BattlegroundQueueTypeId queueType = BattlegroundMgr::BGQueueTypeId(bgTypeId, 0);
        PvPDifficultyEntry const* bracket = GetBattlegroundBracketByLevel(bg->GetMapId(), leader->getLevel());
        if (!bracket)
            return false;
        GroupJoinBattlegroundResult err = grp->CanJoinBattlegroundQueue(bg, queueType, 0, bg->GetMaxPlayersPerTeam(), false, 0);
        if (err)
        {
            BOTLOG_ERROR("PlayerBots: battleground squad of %s cannot join the queue (error %u)", leader->GetName().c_str(), uint32(err));
            return false;
        }
        BattlegroundQueue& queue = sBattlegroundMgr->GetBattlegroundQueue(queueType);
        GroupQueueInfo* ginfo = queue.AddGroup(leader, grp, bgTypeId, bracket, 0, false, true, 0, 0);
        if (!ginfo)
            return false;
        for (GroupReference* itr = grp->GetFirstMember(); itr != NULL; itr = itr->next())
        {
            Player* member = itr->getSource();
            if (!member)
                continue;
            uint32 slot = member->AddBattlegroundQueueId(queueType);
            member->AddBattlegroundQueueJoinTime(bgTypeId, ginfo->JoinTime);
            WorldPacket data;
            sBattlegroundMgr->BuildBattlegroundStatusPacket(&data, bg, member, slot, STATUS_WAIT_QUEUE, 0, ginfo->JoinTime, 0);
            member->GetSession()->SendPacket(&data);
        }
        sBattlegroundMgr->ScheduleQueueUpdate(0, 0, queueType, bgTypeId, bracket->GetBracketId());
        return true;
    }

    bool MakeGroup(std::vector<BattleBotAI*>& members)
    {
        if (members.empty())
            return false;
        Group* group = new Group;
        if (!group->Create(members[0]->Me()))
        {
            delete group;
            return false;
        }
        sGroupMgr->AddGroup(group);
        for (size_t k = 1; k < members.size(); ++k)
            group->AddMember(members[k]->Me());
        return true;
    }
}

// ------------------------------------------------------------------------------------------------

void PlayerBotMgr::RestartBattleSystem()
{
    for (std::map<uint32, PlayerBotEntry>::iterator itr = m_bots.begin(); itr != m_bots.end(); ++itr)
        if (itr->second.kind == BOT_KIND_BATTLE && itr->second.permanent && itr->second.state != BOT_STATE_REMOVING)
            itr->second.state = BOT_STATE_REMOVING;
    m_arIdle.clear();
    m_bsActStart = 0;
    m_bsIdleTimer = 0;
    m_bsClock = std::max<uint32>(m_bsClock, m_config.battleStartDelaySec * 1000);
}

std::string PlayerBotMgr::BattleSystemStatus() const
{
    uint32 have[2] = { 0, 0 }, inBg = 0, queued = 0, active = 0, arHave[2] = { 0, 0 }, arBusy = 0;
    for (std::map<uint32, PlayerBotEntry>::const_iterator itr = m_bots.begin(); itr != m_bots.end(); ++itr)
    {
        PlayerBotEntry const& e = itr->second;
        if (e.kind != BOT_KIND_BATTLE || !e.permanent || e.pool != 0)
            continue;
        ++have[e.team == ALLIANCE ? 0 : 1];
        Player* p = e.session ? e.session->GetPlayer() : NULL;
        if (!p)
            continue;
        ++active;
        if (p->InBattleground())
            ++inBg;
        else if (p->InBattlegroundQueue())
            ++queued;
    }
    char buf[600];
    snprintf(buf, sizeof(buf), "Permanent battle bots: Alliance %u/%u, Horde %u/%u (online %u, in battleground %u, queued %u). Activity: %s%s. Matches finished: %u. "
        "Arena pool: Alliance %u/%u, Horde %u/%u (busy %u).",
        have[0], m_config.battlePerTeam, have[1], m_config.battlePerTeam, active, inBg, queued,
        m_bsActStart ? m_bsActivity.c_str() : "waiting", m_bsActStart ? " (running)" : "", m_bsMatches,
        arHave[0], m_config.arenaEnable ? m_config.arenaPerTeam : 0, arHave[1], m_config.arenaEnable ? m_config.arenaPerTeam : 0, arBusy);
    return buf;
}

void PlayerBotMgr::UpdateBattleSystem(uint32 diff)
{
    if (!m_loaded || !m_config.enabled || !m_config.battleBotsEnable)
        return;
    if (m_config.odEnable)
    {
        // on-demand bots always run; the permanent battleground population (PlayerBots.Battle.Permanent) runs beside them
        UpdateOnDemand(diff);
        if (!m_config.battlePermanent)
            return;
    }
    if (!m_config.battlePermanent)
    {
        // the arena pool does not depend on the permanent battleground population
        m_bsClock += diff;
        if (m_bsClock >= m_config.battleStartDelaySec * 1000)
            UpdateArenaSystem(diff);
        return;
    }

    m_bsClock += diff;
    if (m_bsClock < m_config.battleStartDelaySec * 1000)
        return;

    if (!m_config.odEnable)
        UpdateArenaSystem(diff);                // the permanent arena pool is replaced by the on-demand arena bots

    // activity list (parsed once)
    if (m_bsList.empty())
    {
        std::string all = m_config.battleActivities;
        size_t start = 0;
        while (start <= all.size())
        {
            size_t comma = all.find(',', start);
            std::string tok = UpperTrim(all.substr(start, comma == std::string::npos ? std::string::npos : comma - start));
            uint8 at;
            if (!tok.empty())
            {
                if (ParseActivity(tok, at))
                    m_bsList.push_back(tok);
                else
                    BOTLOG_ERROR("PlayerBots: unknown battle activity '%s' in PlayerBots.Battle.Activities", tok.c_str());
            }
            if (comma == std::string::npos)
                break;
            start = comma + 1;
        }
        if (m_bsList.empty())
            m_bsList.push_back("RBG");
        BOTLOG_INFO("PlayerBots: permanent battle system started: %u bots per team, level %u", m_config.battlePerTeam, m_config.battleLevel);
    }

    // ---- 1. population ----
    uint32 want = m_config.battlePerTeam;
    uint32 have[2] = { 0, 0 };
    bool used[2][16];
    for (int t = 0; t < 2; ++t)
        for (int i = 0; i < 16; ++i)
            used[t][i] = false;
    uint32 loggingIn = 0;
    bool allActive = true;
    for (std::map<uint32, PlayerBotEntry>::const_iterator itr = m_bots.begin(); itr != m_bots.end(); ++itr)
    {
        PlayerBotEntry const& e = itr->second;
        if (e.kind != BOT_KIND_BATTLE || !e.permanent || e.pool != 0)
            continue;
        uint8 ti = (e.team == ALLIANCE) ? 0 : 1;
        if (e.state == BOT_STATE_REMOVING)
        {
            allActive = false;
            continue;
        }
        ++have[ti];
        if (e.slot < 16)
            used[ti][e.slot] = true;
        if (e.state == BOT_STATE_LOGIN)
        {
            ++loggingIn;
            allActive = false;
        }
    }

    m_bsSpawnTimer += diff;
    if ((have[0] < want || have[1] < want) && m_bsSpawnTimer >= 1500 && loggingIn < 2 && m_bots.size() < m_config.maxTotal)
    {
        m_bsSpawnTimer = 0;
        uint8 ti = (have[0] <= have[1]) ? 0 : 1;
        if (have[ti] >= want)
            ti ^= 1;
        uint32 slot = 0;
        while (slot < 16 && used[ti][slot])
            ++slot;
        if (slot < 16)
        {
            SlotDef const& def = SLOT_DEFS[slot % 10];
            uint8 maxLevel = uint8(sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL));
            uint8 level = uint8(std::min<uint32>(m_config.battleLevel, maxLevel));
            std::string err = AddBattleBot(ti == 0 ? ALLIANCE : HORDE, def.cls, level, def.role, 0, uint8(slot), true);
            if (!err.empty())
            {
                static uint32 lastLog = 0;
                if (m_bsClock - lastLog > 30000 || !lastLog)
                {
                    lastLog = m_bsClock;
                    BOTLOG_ERROR("PlayerBots: could not create a permanent battle bot: %s", err.c_str());
                }
            }
        }
        return;
    }
    if (have[0] < want || have[1] < want || !allActive)
        return;

    // ---- 2. the bots that are online ----
    std::vector<Player*> bots[2];       // by slot order
    std::vector<BattleBotAI*> ais;
    bool anyBusy = false, anyInBg = false;
    for (std::map<uint32, PlayerBotEntry>::const_iterator itr = m_bots.begin(); itr != m_bots.end(); ++itr)
    {
        PlayerBotEntry const& e = itr->second;
        if (e.kind != BOT_KIND_BATTLE || !e.permanent || e.pool != 0 || e.state != BOT_STATE_ACTIVE || !e.ai || !e.session)
            continue;
        Player* p = e.session->GetPlayer();
        if (!p)
            continue;
        BattleBotAI* ai = static_cast<BattleBotAI*>(e.ai);
        ais.push_back(ai);
        if (p->InBattleground())
            anyBusy = anyInBg = true;
        else if (p->InBattlegroundQueue() || p->IsBeingTeleported())
            anyBusy = true;
    }
    if (ais.size() < 2 * want)
        return;

    // ---- 3. activity driver ----
    if (!m_bsActStart)
    {
        if (anyBusy)
        {
            m_bsIdleTimer = 0;
            return;
        }
        m_bsIdleTimer += diff;
        if (m_bsIdleTimer < m_config.battleIdleSec * 1000)
            return;
        m_bsIdleTimer = 0;

        // nobody should still be grouped from the last arena
        for (size_t i = 0; i < ais.size(); ++i)
            DisbandBotGroup(ais[i]->Me());

        // pick the next activity that can be played
        for (size_t tries = 0; tries < m_bsList.size(); ++tries)
        {
            std::string tok = m_bsList[m_bsIndex % m_bsList.size()];
            ++m_bsIndex;
            uint8 arenaType = 0;
            uint32 bgTypeId = ParseActivity(tok, arenaType);
            // real players wait for a battleground: the squads go to exactly that one
            uint32 wanted = RealPlayersWaitingFor();
            if (wanted && !(wanted == bgTypeId && !arenaType))
            {
                bgTypeId = wanted;
                arenaType = 0;
                tok = "real queue";
                --m_bsIndex;                    // the list position is not consumed
            }
            std::string why = CheckFeasible(bgTypeId, arenaType, want, m_config.battleLevel);
            if (!why.empty())
            {
                BOTLOG_INFO("PlayerBots: skipping '%s': %s", tok.c_str(), why.c_str());
                continue;
            }

            bool ok = true;
            m_bsBgType = 0;
            if (!arenaType)
            {
                // the squads are queued one after the other in the running phase below
                m_bsBgType = bgTypeId;
                m_bsLaunched = 0;
                m_bsLastLaunch = m_bsClock;
            }
            else
            {
                // one group per faction: the bots of slot 0..arenaType-1
                for (int t = 0; t < 2 && ok; ++t)
                {
                    std::vector<BattleBotAI*> members(arenaType, (BattleBotAI*)NULL);
                    for (size_t i = 0; i < ais.size(); ++i)
                    {
                        Player* p = ais[i]->Me();
                        uint8 slot = ais[i]->GetSlot();
                        if (slot < arenaType && p->GetTeam() == (t == 0 ? ALLIANCE : HORDE))
                            members[slot] = ais[i];
                    }
                    for (uint8 k = 0; k < arenaType; ++k)
                        if (!members[k] || !members[k]->Me()->isAlive())
                            ok = false;
                    if (!ok)
                        break;
                    Group* group = new Group;
                    if (!group->Create(members[0]->Me()))
                    {
                        delete group;
                        ok = false;
                        break;
                    }
                    sGroupMgr->AddGroup(group);
                    for (uint8 k = 1; k < arenaType; ++k)
                        group->AddMember(members[k]->Me());
                    if (!QueueArenaGroup(members[0]->Me(), arenaType, RatedInfo()))
                        ok = false;
                }
                if (!ok)
                {
                    for (size_t i = 0; i < ais.size(); ++i)
                    {
                        ais[i]->LeaveQueues();
                        DisbandBotGroup(ais[i]->Me());
                    }
                    BOTLOG_ERROR("PlayerBots: could not queue the %ux%u arena groups", arenaType, arenaType);
                    continue;
                }
            }
            if (ok)
            {
                m_bsActivity = tok;
                m_bsActStart = std::max<uint32>(m_bsClock, 1);
                BOTLOG_INFO("PlayerBots: battle bots start '%s'", tok.c_str());
                break;
            }
        }
        return;
    }

    // running activity
    uint32 running = m_bsClock - m_bsActStart;

    // battleground: queue the next squad (5 bots per faction) as soon as the previous one is inside
    uint32 squadSize = std::max<uint32>(1, std::min<uint32>(5, want));
    uint32 squads = (want + squadSize - 1) / squadSize;
    if (m_bsBgType && m_bsLaunched < squads)
    {
        bool prevInside = true;
        if (m_bsLaunched > 0)
        {
            for (size_t i = 0; i < ais.size(); ++i)
                if (ais[i]->GetSlot() / squadSize == m_bsLaunched - 1 && !ais[i]->Me()->InBattleground())
                    prevInside = false;
        }
        if (m_bsLaunched == 0 || prevInside || m_bsClock - m_bsLastLaunch > 90000)
        {
            std::vector<BattleBotAI*> team[2];
            bool ready = true;
            for (size_t i = 0; i < ais.size(); ++i)
            {
                if (ais[i]->GetSlot() / squadSize != m_bsLaunched)
                    continue;
                Player* p = ais[i]->Me();
                if (!IsFreeArenaBot(p) || p->GetGroup())
                    ready = false;
                team[p->GetTeam() == ALLIANCE ? 0 : 1].push_back(ais[i]);
            }
            if (ready && !team[0].empty() && !team[1].empty())
            {
                for (int t = 0; t < 2; ++t)
                    std::sort(team[t].begin(), team[t].end(), SlotLess);
                bool ok = MakeGroup(team[0]) && QueueBgGroup(team[0][0]->Me(), m_bsBgType);
                ok = ok && MakeGroup(team[1]) && QueueBgGroup(team[1][0]->Me(), m_bsBgType);
                if (!ok)
                {
                    BOTLOG_ERROR("PlayerBots: could not queue battleground squad %u", m_bsLaunched);
                    for (int t = 0; t < 2; ++t)
                        for (size_t i = 0; i < team[t].size(); ++i)
                        {
                            team[t][i]->LeaveQueues();
                            DisbandBotGroup(team[t][i]->Me());
                        }
                }
                ++m_bsLaunched;                 // a failed squad is skipped, the next one gets its chance
                m_bsLastLaunch = m_bsClock;
            }
        }
        anyBusy = true;
    }

    if (!anyBusy && running > 20000)
    {
        ++m_bsMatches;
        m_bsActStart = 0;
        m_bsIdleTimer = 0;
        m_bsBgType = 0;
        BOTLOG_INFO("PlayerBots: '%s' is over (%u matches so far)", m_bsActivity.c_str(), m_bsMatches);
        return;
    }
    if (!anyInBg && running > m_config.battleQueueTimeoutSec * 1000)
    {
        // the queue never popped
        BOTLOG_INFO("PlayerBots: queue for '%s' timed out, trying the next activity", m_bsActivity.c_str());
        m_bsBgType = 0;
        for (size_t i = 0; i < ais.size(); ++i)
        {
            ais[i]->SetPendingBattleground(0);
            ais[i]->LeaveQueues();
        }
        m_bsActStart = 0;
        m_bsIdleTimer = 0;
        return;
    }
    if (anyInBg && running > 60 * 60 * 1000)
    {
        // a match that lasts an hour is stuck: send everybody home
        for (size_t i = 0; i < ais.size(); ++i)
            if (ais[i]->Me()->InBattleground())
                ais[i]->Me()->LeaveBattleground();
    }
}

// ------------------------------------------------------------------------------------------------
// Arena on demand: a real player / group waits in the skirmish queue ("All Arenas"). After arenaWaitSec seconds without an
// opponent, a bot group of the other faction with the same size is formed from the permanent arena pool and queued.
// ------------------------------------------------------------------------------------------------

void PlayerBotMgr::UpdateArenaSystem(uint32 diff)
{
    if (!m_config.arenaEnable || m_config.arenaPerTeam == 0)
        return;

    m_arClock += diff;

    // ---- population: arenaPerTeam bots per faction, created one after the other ----
    uint32 want = m_config.arenaPerTeam;
    uint32 have[2] = { 0, 0 };
    bool used[2][16];
    for (int t = 0; t < 2; ++t)
        for (int i = 0; i < 16; ++i)
            used[t][i] = false;
    uint32 loggingIn = 0;
    bool allActive = true;
    std::vector<BattleBotAI*> pool[2];
    for (std::map<uint32, PlayerBotEntry>::const_iterator itr = m_bots.begin(); itr != m_bots.end(); ++itr)
    {
        PlayerBotEntry const& e = itr->second;
        if (e.kind != BOT_KIND_BATTLE || !e.permanent || e.pool != 1)
            continue;
        uint8 ti = (e.team == ALLIANCE) ? 0 : 1;
        if (e.state == BOT_STATE_REMOVING)
        {
            allActive = false;
            continue;
        }
        ++have[ti];
        if (e.slot < 16)
            used[ti][e.slot] = true;
        if (e.state == BOT_STATE_LOGIN)
        {
            ++loggingIn;
            allActive = false;
        }
        else if (e.state == BOT_STATE_ACTIVE && e.ai && e.session && e.session->GetPlayer())
            pool[ti].push_back(static_cast<BattleBotAI*>(e.ai));
    }

    m_arSpawnTimer += diff;
    if ((have[0] < want || have[1] < want) && m_arSpawnTimer >= 1500 && loggingIn < 2 && m_bots.size() < m_config.maxTotal)
    {
        m_arSpawnTimer = 0;
        uint8 ti = (have[0] <= have[1]) ? 0 : 1;
        if (have[ti] >= want)
            ti ^= 1;
        uint32 slot = 0;
        while (slot < 16 && used[ti][slot])
            ++slot;
        if (slot < 16)
        {
            SlotDef const& def = SLOT_DEFS[slot % 10];
            uint8 maxLevel = uint8(sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL));
            uint8 level = uint8(std::min<uint32>(m_config.battleLevel, maxLevel));
            std::string err = AddBattleBot(ti == 0 ? ALLIANCE : HORDE, def.cls, level, def.role, 0, uint8(slot), true, 1);
            if (!err.empty() && (!m_arLastLog || m_arClock - m_arLastLog > 30000))
            {
                m_arLastLog = std::max<uint32>(m_arClock, 1);
                BOTLOG_ERROR("PlayerBots: could not create a permanent arena bot: %s", err.c_str());
            }
        }
        return;
    }

    // ---- once per second ----
    static uint32 s_acc = 0;
    s_acc += diff;
    if (s_acc < 1000)
        return;
    uint32 elapsed = s_acc;
    s_acc = 0;

    // bots that are done with a match: leave the old arena group
    for (int t = 0; t < 2; ++t)
        for (size_t i = 0; i < pool[t].size(); ++i)
        {
            Player* p = pool[t][i]->Me();
            uint32 g = p->GetGUIDLow();
            if (p->GetGroup() && IsFreeArenaBot(p))
            {
                uint32& idle = m_arIdle[g];
                idle += elapsed;
                if (idle >= 8000)
                {
                    DisbandBotGroup(p);
                    m_arIdle.erase(g);
                }
            }
            else
                m_arIdle.erase(g);
        }

    if (!allActive)
        return;
    for (int t = 0; t < 2; ++t)
        std::sort(pool[t].begin(), pool[t].end(), SlotLess);

    // ---- answer waiting real players ----
    static uint8 const types[3] = { 2, 3, 5 };
    uint32 nowMs = getMSTime();
    for (int ti = 0; ti < 3; ++ti)
    {
        uint8 arenaType = types[ti];
        BattlegroundQueueTypeId qt = BattlegroundMgr::BGQueueTypeId(BATTLEGROUND_AA, arenaType);
        BattlegroundQueue& queue = sBattlegroundMgr->GetBattlegroundQueue(qt);
        for (uint32 b = 0; b < MAX_BATTLEGROUND_BRACKETS; ++b)
        {
            GroupQueueInfo* real = NULL;
            uint32 realList = 0;
            uint32 waiting = 0;
            std::vector<uint64> staleBots;      // bot groups that wait for too long without an opponent
            // all four lists: skirmish groups wait in the normal lists, rated (Conquest) groups in the premade lists
            for (uint32 list = BG_QUEUE_PREMADE_ALLIANCE; list <= BG_QUEUE_NORMAL_HORDE; ++list)
            {
                for (BattlegroundQueue::GroupsQueueType::const_iterator itr = queue.m_QueuedGroups[b][list].begin(); itr != queue.m_QueuedGroups[b][list].end(); ++itr)
                {
                    GroupQueueInfo* gi = *itr;
                    if (gi->IsInvitedToBGInstanceGUID)
                        continue;
                    ++waiting;
                    bool hasReal = false;
                    for (std::map<uint64, PlayerQueueInfo*>::const_iterator pi = gi->Players.begin(); pi != gi->Players.end(); ++pi)
                    {
                        Player* rp = ObjectAccessor::FindPlayer(pi->first);
                        if (rp && rp->GetSession() && !rp->GetSession()->IsBot())
                        {
                            real = gi;
                            realList = list;
                            hasReal = true;
                            break;
                        }
                    }
                    if (!hasReal && getMSTimeDiff(gi->JoinTime, nowMs) > 60000)
                        for (std::map<uint64, PlayerQueueInfo*>::const_iterator pi = gi->Players.begin(); pi != gi->Players.end(); ++pi)
                            staleBots.push_back(pi->first);
                }
            }
            if (!staleBots.empty())
            {
                // the real player left the queue (or was matched elsewhere): the bots must not wait for ever in a rated queue
                for (int t = 0; t < 2; ++t)
                    for (size_t i = 0; i < pool[t].size(); ++i)
                        if (std::find(staleBots.begin(), staleBots.end(), pool[t][i]->Me()->GetGUID()) != staleBots.end())
                            pool[t][i]->LeaveQueues();
                continue;
            }
            // exactly one group is waiting and it is a real one: nobody else will ever match it
            if (!real || waiting != 1)
                continue;
            if (getMSTimeDiff(real->JoinTime, nowMs) < m_config.arenaWaitSec * 1000)
                continue;

            uint32 oppTeam = (real->Team == ALLIANCE) ? HORDE : ALLIANCE;
            std::vector<BattleBotAI*>& candidates = pool[oppTeam == ALLIANCE ? 0 : 1];
            std::vector<BattleBotAI*> chosen;
            for (size_t i = 0; i < candidates.size() && chosen.size() < arenaType; ++i)
            {
                Player* p = candidates[i]->Me();
                if (!IsFreeArenaBot(p) || p->GetGroup())
                    continue;
                PvPDifficultyEntry const* br = GetBattlegroundBracketByLevel(sBattlegroundMgr->GetBattlegroundTemplate(BATTLEGROUND_AA)->GetMapId(), p->getLevel());
                if (!br || uint32(br->GetBracketId()) != b)
                    continue;
                chosen.push_back(candidates[i]);
            }
            if (chosen.size() < arenaType)
            {
                if (!m_arLastLog || m_arClock - m_arLastLog > 20000)
                {
                    m_arLastLog = std::max<uint32>(m_arClock, 1);
                    BOTLOG_INFO("PlayerBots: a %ux%u arena group is waiting but only %u of %u free arena bots (bracket %u) are available", arenaType, arenaType, uint32(chosen.size()), uint32(arenaType), b);
                }
                continue;
            }
            // rated (Conquest) group: answer with a real, rated bot team so the win counts; fall back to a skirmish otherwise
            RatedInfo ri;
            if (real->IsRated && real->ArenaTeamId)
            {
                uint32 id = EnsureBotArenaTeam(chosen, arenaType, oppTeam, real->ArenaTeamRating);
                if (id)
                {
                    ri.rated = true;
                    ri.teamId = id;
                    ri.rating = real->ArenaTeamRating;
                    ri.mmr = real->ArenaMatchmakerRating;
                }
                else
                    BOTLOG_ERROR("PlayerBots: could not create / use the arena team of the bots (%ux%u): the rated queue is converted to a skirmish, the win will give no rating", arenaType, arenaType);
            }
            if (FormArenaGroup(chosen, arenaType, ri))
            {
                if (real->IsRated && !ri.rated)
                {
                    // The core only matches rated groups with rated groups (arena teams, rating ranges). The waiting players are
                    // moved into the skirmish list instead, so the bots (a skirmish group) can be matched against them.
                    queue.m_QueuedGroups[b][realList].remove(real);
                    real->IsRated = false;
                    real->ArenaTeamId = 0;
                    queue.m_QueuedGroups[b][real->Team == HORDE ? BG_QUEUE_NORMAL_HORDE : BG_QUEUE_NORMAL_ALLIANCE].push_back(real);
                    sBattlegroundMgr->ScheduleQueueUpdate(0, arenaType, qt, BATTLEGROUND_AA, BattlegroundBracketId(b));
                }
                BOTLOG_INFO("PlayerBots: %u arena bots queued against a waiting %ux%u group (%s)", uint32(arenaType), arenaType, arenaType, ri.rated ? "rated: the win gives rating and Conquest points" : "skirmish");
            }
            else
                BOTLOG_ERROR("PlayerBots: could not queue the arena answer group (%ux%u)", arenaType, arenaType);
        }
    }
}

// ------------------------------------------------------------------------------------------------
// On demand: no bot exists until a real player waits in a queue.
//  - battleground: after odBgWaitSec seconds without enough real players, bots are created for BOTH factions until every
//    side has as many players as the battleground wants (the opposite faction gets a whole team, a short side is filled up).
//  - arena: when a real group joins, a team of the opposite faction with the same size is created at once (random classes)
//    and queued ~odArenaJoinMs later.
// The bots are removed a few seconds after their match (or when the real players leave the queue).
// ------------------------------------------------------------------------------------------------

namespace
{
    struct ArenaReq
    {
        ArenaReq() : created(0), spawned(0), queued(false), lastSeen(0) {}
        uint32 created;                 // ms clock of the first spawn
        uint32 spawned;
        bool   queued;
        uint32 lastSeen;
        std::vector<uint32> guids;      // character guids (low) of the bots
    };
    std::map<uint32, ArenaReq> s_arReq;

    struct FillReq
    {
        FillReq() : arenaType(0), created(0) {}
        uint8  arenaType;
        uint32 created;                 // ms clock
        std::vector<uint32> guids;      // team mate bots (character guid low)
    };
    std::map<uint64, FillReq> s_fill;   // real player guid -> request
    std::map<uint64, uint8> s_cmdPlayers;   // players that queued with .Nv N join (guid -> arena size): opponents come after CommandWaitSeconds

    // rating of a real player in the command arenas (2v2 / 3v3 / 5v5), like the 1v1 table
    struct SoloRating
    {
        SoloRating() : rating(1000), mmr(1000), weekGames(0), weekWins(0), seasonGames(0), seasonWins(0) {}
        uint32 rating, mmr, weekGames, weekWins, seasonGames, seasonWins;
    };
    struct SoloMatch
    {
        SoloMatch() : type(0) {}
        uint8 type;
        std::map<uint64, uint32> players;   // real players -> BG team
    };
    std::map<uint32, SoloMatch> s_soloMatch;    // arena instance id -> match

    SoloRating LoadSolo(uint64 guid, uint8 type)
    {
        SoloRating r;
        r.rating = sWorld->getIntConfig(CONFIG_ARENA_START_PERSONAL_RATING) ? sWorld->getIntConfig(CONFIG_ARENA_START_PERSONAL_RATING) : 1000;
        r.mmr = sWorld->getIntConfig(CONFIG_ARENA_START_MATCHMAKER_RATING) ? sWorld->getIntConfig(CONFIG_ARENA_START_MATCHMAKER_RATING) : 1000;
        QueryResult res = CharacterDatabase.PQuery("SELECT rating, mmr, week_games, week_wins, season_games, season_wins FROM character_arena_solo WHERE guid = %u AND arena_type = %u", GUID_LOPART(guid), uint32(type));
        if (res)
        {
            Field* f = res->Fetch();
            r.rating = f[0].GetUInt32();
            r.mmr = f[1].GetUInt32();
            r.weekGames = f[2].GetUInt32();
            r.weekWins = f[3].GetUInt32();
            r.seasonGames = f[4].GetUInt32();
            r.seasonWins = f[5].GetUInt32();
        }
        return r;
    }

    void SaveSolo(uint64 guid, uint8 type, SoloRating const& r)
    {
        CharacterDatabase.PExecute("INSERT INTO character_arena_solo (guid, arena_type, rating, mmr, week_games, week_wins, season_games, season_wins) VALUES (%u, %u, %u, %u, %u, %u, %u, %u) "
            "ON DUPLICATE KEY UPDATE rating = VALUES(rating), mmr = VALUES(mmr), week_games = VALUES(week_games), week_wins = VALUES(week_wins), season_games = VALUES(season_games), season_wins = VALUES(season_wins)",
            GUID_LOPART(guid), uint32(type), r.rating, r.mmr, r.weekGames, r.weekWins, r.seasonGames, r.seasonWins);
    }

    uint32 ApplyMod(uint32 value, int32 mod)
    {
        if (mod < 0 && uint32(-mod) > value)
            return 0;
        return uint32(int32(value) + mod);
    }

    // rating, Conquest points and achievements for a finished command arena (the core treats these as skirmish and gives nothing)
    void FinishSoloMatch(SoloMatch const& m, Battleground* bg)
    {
        uint8 w = bg->GetWinner();
        uint32 winnerTeam = (w == WINNER_ALLIANCE) ? ALLIANCE : (w == WINNER_HORDE ? HORDE : 0);

        std::map<uint64, SoloRating> rat;
        uint32 sum[2] = { 0, 0 }, cnt[2] = { 0, 0 };
        for (std::map<uint64, uint32>::const_iterator it = m.players.begin(); it != m.players.end(); ++it)
        {
            rat[it->first] = LoadSolo(it->first, m.type);
            int s = (it->second == ALLIANCE) ? 0 : 1;
            sum[s] += rat[it->first].mmr;
            ++cnt[s];
        }
        for (std::map<uint64, uint32>::const_iterator it = m.players.begin(); it != m.players.end(); ++it)
        {
            int s = (it->second == ALLIANCE) ? 0 : 1;
            SoloRating& r = rat[it->first];
            uint32 oldRating = r.rating;
            uint32 ownTeamMmr = cnt[s] ? sum[s] / cnt[s] : r.mmr;
            uint32 oppMmr = cnt[1 - s] ? sum[1 - s] / cnt[1 - s] : ownTeamMmr;      // bot opponents rate like the own team
            Player* pl = ObjectAccessor::FindPlayer(it->first);
            ++r.weekGames;
            ++r.seasonGames;
            if (!winnerTeam)
            {
                SaveSolo(it->first, m.type, r);
                if (pl && pl->GetSession())
                    pl->GetSession()->SendNotification("%ux%u Arena: draw. Rating: %u", uint32(m.type), uint32(m.type), r.rating);
                continue;
            }
            bool won = (it->second == winnerTeam);
            int32 dR = ArenaTeam::GetRatingMod(r.rating, oppMmr, won);
            int32 dM = ArenaTeam::GetMatchmakerRatingMod(r.mmr, oppMmr, won);
            r.rating = ApplyMod(r.rating, dR);
            r.mmr = ApplyMod(r.mmr, dM);
            if (won)
            {
                ++r.weekWins;
                ++r.seasonWins;
            }
            SaveSolo(it->first, m.type, r);
            if (!pl || !pl->GetSession())
                continue;
            if (won)
            {
                pl->ModifyCurrency(CURRENCY_TYPE_CONQUEST_META_ARENA, sWorld->getIntConfig(CONFIG_CURRENCY_CONQUEST_POINTS_ARENA_REWARD), true, true);
                pl->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_WIN_ARENA, bg->GetMapId());
                pl->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_WIN_RATED_ARENA, r.rating ? r.rating : 1);
                pl->GetSession()->SendNotification("%ux%u Arena: VICTORY! Rating: %u (%+d), MMR: %u, Conquest awarded.", uint32(m.type), uint32(m.type), r.rating, int32(r.rating) - int32(oldRating), r.mmr);
            }
            else
            {
                pl->ResetAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_WIN_RATED_ARENA, ACHIEVEMENT_CRITERIA_CONDITION_NO_LOSE);
                pl->GetSession()->SendNotification("%ux%u Arena: DEFEAT. Rating: %u (%+d), MMR: %u.", uint32(m.type), uint32(m.type), r.rating, int32(r.rating) - int32(oldRating), r.mmr);
            }
        }
    }

    struct V1Req
    {
        V1Req() : start(0), botGuid(0), botCreated(0), joined(false) {}
        uint32 start;
        uint32 botGuid;                 // character guid (low) of the bot opponent
        uint32 botCreated;
        bool   joined;
    };
    std::map<uint64, V1Req> s_v1;       // real player guid -> 1v1 request

    // random class / role: slot 1 of every five is a healer, the others are damage dealers
    void RandomDef(uint32 slot, uint8& cls, BotRole& role)
    {
        static int const healers[3] = { 1, 6, 9 };
        static int const dps[7] = { 0, 2, 3, 4, 5, 7, 8 };
        SlotDef const& d = (slot % 5 == 1) ? SLOT_DEFS[healers[urand(0, 2)]] : SLOT_DEFS[dps[urand(0, 6)]];
        cls = d.cls;
        role = d.role;
    }

    bool IsRealPlayer(uint64 guid)
    {
        Player* p = ObjectAccessor::FindPlayer(guid);
        return p && p->GetSession() && !p->GetSession()->IsBot();
    }
}

// ---- command arenas use the REAL arena teams of the client ----
// A player with a team of this size keeps it; a player without one gets a team created for him (name "<Player> 2v2"),
// the bot team mates are added to the team as members while the game lasts (they leave it when they are deleted).
// Everything the client shows (arena team page, rating, personal rating) is therefore the real data of the core.
static std::string CheckCommandTeam(Player* pl, uint8 type)
{
    uint8 slot = ArenaTeam::GetSlotByType(type);
    uint32 teamId = pl->GetArenaTeamId(slot);
    Group* g = pl->GetGroup();
    if (!g)
        return "";
    for (GroupReference* itr = g->GetFirstMember(); itr != NULL; itr = itr->next())
    {
        Player* m = itr->getSource();
        if (!m || m == pl || sPlayerBotMgr->IsBot(m))
            continue;
        if (!teamId)
            return "Your group has other real players: create the arena team first (arena charter master), then use the command.";
        if (m->GetArenaTeamId(slot) != teamId)
        {
            char buf[200];
            snprintf(buf, sizeof(buf), "%s is not a member of your arena team: the real players of the group must be in the same team.", m->GetName().c_str());
            return buf;
        }
    }
    return "";
}

static ArenaTeam* EnsureCommandTeam(Player* pl, uint8 type, std::string& err)
{
    uint8 slot = ArenaTeam::GetSlotByType(type);
    ArenaTeam* team = sArenaTeamMgr->GetArenaTeamById(pl->GetArenaTeamId(slot));
    if (team && team->GetType() != type)
    {
        char b[200];
        snprintf(b, sizeof(b), "Arena slot %u holds the team \"%s\" of type %ux%u, not %ux%u (see \".%ux%u rating\" for all your slots).",
            uint32(slot), team->GetName().c_str(), uint32(team->GetType()), uint32(team->GetType()), uint32(type), uint32(type), uint32(type), uint32(type));
        BOTLOG_ERROR("PlayerBots: %s", b);
        err = b;
        return NULL;
    }
    if (!team)
    {
        char name[64];
        snprintf(name, sizeof(name), "%s %ux%u", pl->GetName().c_str(), uint32(type), uint32(type));
        std::string nm = name;
        for (uint32 n = 2; sArenaTeamMgr->GetArenaTeamByName(nm) && n < 50; ++n)
        {
            snprintf(name, sizeof(name), "%s %ux%u %u", pl->GetName().c_str(), uint32(type), uint32(type), n);
            nm = name;
        }
        team = new ArenaTeam();
        if (!team->Create(pl->GetGUID(), type, nm, 0xFF000000u | urand(0, 0xFFFFFF), uint8(urand(0, 5)), 0xFF000000u | urand(0, 0xFFFFFF), uint8(urand(0, 5)), 0xFF000000u | urand(0, 0xFFFFFF)))
        {
            delete team;
            err = "The arena team could not be created.";
            return NULL;
        }
        sArenaTeamMgr->AddArenaTeam(team);
        BOTLOG_INFO("PlayerBots: arena team %u \"%s\" created: type %u, slot %u, captain %s, player slot now holds team %u",
            team->GetId(), team->GetName().c_str(), uint32(team->GetType()), uint32(slot), pl->GetName().c_str(), pl->GetArenaTeamId(slot));
        ChatHandler(pl->GetSession()).PSendSysMessage("Arena team \"%s\" was created for you (see the arena team page, J / PvP).", team->GetName().c_str());
    }
    if (Group* g = pl->GetGroup())
        for (GroupReference* itr = g->GetFirstMember(); itr != NULL; itr = itr->next())
        {
            Player* m = itr->getSource();
            if (!m || m->GetArenaTeamId(slot) == team->GetId())
                continue;
            if (!sPlayerBotMgr->IsBot(m) || !team->AddMember(m->GetGUID()))
            {
                BOTLOG_ERROR("PlayerBots: %s could not join the arena team %u (type %u): members %u, his team in the slot %u",
                    m->GetName().c_str(), team->GetId(), uint32(team->GetType()), uint32(team->GetMembersSize()), m->GetArenaTeamId(slot));
                err = "The arena team is full (a team holds at most twice its size) or a member belongs to another team.";
                return NULL;
            }
        }
    return team;
}

void PlayerBotMgr::UpdateOnDemand(uint32 diff)
{
    static uint32 s_acc = 0;
    s_acc += diff;
    if (s_acc < 400)
        return;
    uint32 elapsed = s_acc;
    s_acc = 0;
    m_arClock += elapsed;
    uint32 nowMs = getMSTime();

    // ---- report: what waits in the queues (every 15 s) ----
    static uint32 s_qLog = 0;
    s_qLog += elapsed;
    if (s_qLog >= 15000 && BotLog::On(1))
    {
        s_qLog = 0;
        static BattlegroundTypeId const bgs[8] = { BATTLEGROUND_AV, BATTLEGROUND_WS, BATTLEGROUND_AB, BATTLEGROUND_EY, BATTLEGROUND_SA, BATTLEGROUND_IC, BATTLEGROUND_TP, BATTLEGROUND_BFG };
        std::vector<BattlegroundQueueTypeId> qts;
        for (int i = 0; i < 8; ++i)
            qts.push_back(BattlegroundMgr::BGQueueTypeId(bgs[i], 0));
        qts.push_back(BattlegroundMgr::BGQueueTypeId(BATTLEGROUND_AA, 2));
        qts.push_back(BattlegroundMgr::BGQueueTypeId(BATTLEGROUND_AA, 3));
        qts.push_back(BattlegroundMgr::BGQueueTypeId(BATTLEGROUND_AA, 5));
        for (size_t q = 0; q < qts.size(); ++q)
        {
            BattlegroundQueue& bq = sBattlegroundMgr->GetBattlegroundQueue(qts[q]);
            for (uint32 b = 0; b < MAX_BATTLEGROUND_BRACKETS; ++b)
                for (uint32 list = BG_QUEUE_PREMADE_ALLIANCE; list <= BG_QUEUE_NORMAL_HORDE; ++list)
                    for (BattlegroundQueue::GroupsQueueType::const_iterator itr = bq.m_QueuedGroups[b][list].begin(); itr != bq.m_QueuedGroups[b][list].end(); ++itr)
                    {
                        GroupQueueInfo* gi = *itr;
                        uint32 realN = 0, botN = 0;
                        for (std::map<uint64, PlayerQueueInfo*>::const_iterator pi = gi->Players.begin(); pi != gi->Players.end(); ++pi)
                            if (IsRealPlayer(pi->first)) ++realN; else ++botN;
                        BotLog::Write(1, "QUEUE", "queue %u bracket %u: %s group %u real + %u bot, arena %u rated %u rating %u, waited %u s%s",
                            uint32(qts[q]), b, gi->Team == ALLIANCE ? "Alliance" : "Horde", realN, botN, uint32(gi->ArenaType), uint32(gi->IsRated), uint32(gi->ArenaTeamRating),
                            (getMSTime() - gi->JoinTime) / 1000, gi->IsInvitedToBGInstanceGUID ? " (invited, entering)" : "");
                    }
        }
    }

    // ---- 0. .2v2 / .3v3 / .5v5: team mates for a real player ----
    for (std::map<uint64, FillReq>::iterator fi = s_fill.begin(); fi != s_fill.end(); )
    {
        FillReq& fr = fi->second;
        Player* pl = ObjectAccessor::FindPlayer(fi->first);
        bool drop = false, fail = false;
        std::string msg;
        if (!pl || !pl->IsInWorld() || pl->InBattleground() || pl->InBattlegroundQueue())
            drop = true;
        else if (m_arClock - fr.created > 60000)
        {
            drop = fail = true;
            msg = "Your team mates did not come online in time.";
        }
        else if (m_arClock - fr.created >= m_config.odArenaJoinMs)
        {
            std::vector<BattleBotAI*> mates;
            bool ready = true;
            for (size_t g = 0; g < fr.guids.size() && ready; ++g)
            {
                std::map<uint32, PlayerBotEntry>::iterator it = m_bots.find(fr.guids[g]);
                if (it == m_bots.end() || it->second.state == BOT_STATE_REMOVING)
                {
                    drop = fail = true;
                    msg = "A team mate bot could not be created.";
                    ready = false;
                    break;
                }
                Player* bp = it->second.session ? it->second.session->GetPlayer() : NULL;
                if (it->second.state != BOT_STATE_ACTIVE || !it->second.ai || !bp || !IsFreeArenaBot(bp) || bp->GetGroup())
                    ready = false;
                else
                    mates.push_back(static_cast<BattleBotAI*>(it->second.ai));
            }
            if (ready && !drop)
            {
                Group* grp = pl->GetGroup();
                if (!grp)
                {
                    grp = new Group;
                    if (!grp->Create(pl))
                    {
                        delete grp;
                        grp = NULL;
                    }
                    else
                        sGroupMgr->AddGroup(grp);
                }
                if (grp)
                    for (size_t k = 0; k < mates.size(); ++k)
                        grp->AddMember(mates[k]->Me());
                std::string terr;
                if (grp && EnsureCommandTeam(pl, fr.arenaType, terr))
                    terr = ArenaTeamJoin(pl, fr.arenaType);       // rated queue of the real arena team
                else if (terr.empty())
                    terr = "The group could not be formed.";
                if (terr.empty())
                    drop = true;
                else
                {
                    drop = fail = true;
                    msg = terr;
                }
            }
        }
        if (fail)
        {
            for (size_t g = 0; g < fr.guids.size(); ++g)
            {
                std::map<uint32, PlayerBotEntry>::iterator it = m_bots.find(fr.guids[g]);
                if (it != m_bots.end())
                {
                    Player* bp = it->second.session ? it->second.session->GetPlayer() : NULL;
                    if (bp && bp->GetGroup())
                        DisbandBotGroup(bp);
                    it->second.state = BOT_STATE_REMOVING;
                }
            }
            if (pl && pl->GetSession() && !msg.empty())
                ChatHandler(pl->GetSession()).SendSysMessage(msg.c_str());
        }
        if (drop)
            s_fill.erase(fi++);
        else
            ++fi;
    }

    // ---- 0b. command arenas: remember who plays, rate the finished matches ----
    for (std::map<uint64, uint8>::iterator ci = s_cmdPlayers.begin(); ci != s_cmdPlayers.end(); )
    {
        Player* cp = ObjectAccessor::FindPlayer(ci->first);
        if (cp && cp->InBattleground())
        {
            Battleground* cb = cp->GetBattleground();
            if (cb && cb->isArena() && !cb->isRated() && cb->GetArenaType() == ci->second)
            {
                SoloMatch& sm = s_soloMatch[cb->GetInstanceID()];
                sm.type = ci->second;
                sm.players[ci->first] = cp->GetBGTeam();
            }
            s_cmdPlayers.erase(ci++);
        }
        else if (!cp || (!cp->InBattlegroundQueue() && s_fill.find(ci->first) == s_fill.end()))
            s_cmdPlayers.erase(ci++);
        else
            ++ci;
    }
    // every skirmish arena that holds a bot and a real player is rated, whoever queued it (command, arena master, on demand)
    for (std::map<uint32, PlayerBotEntry>::iterator be = m_bots.begin(); be != m_bots.end(); ++be)
    {
        if (be->second.kind != BOT_KIND_BATTLE || be->second.state != BOT_STATE_ACTIVE || !be->second.session)
            continue;
        Player* bp = be->second.session->GetPlayer();
        if (!bp || !bp->InBattleground())
            continue;
        Battleground* ab = bp->GetBattleground();
        if (!ab || !ab->isArena() || ab->isRated() || ab->GetStatus() == STATUS_WAIT_LEAVE)
            continue;
        uint8 at = ab->GetArenaType();
        if (at != 2 && at != 3 && at != 5)
            continue;
        SoloMatch& sm = s_soloMatch[ab->GetInstanceID()];
        sm.type = at;
        Battleground::BattlegroundPlayerMap const& bpl = ab->GetPlayers();
        for (Battleground::BattlegroundPlayerMap::const_iterator pit = bpl.begin(); pit != bpl.end(); ++pit)
            if (IsRealPlayer(pit->first))
                sm.players[pit->first] = pit->second.Team;
    }
    for (std::map<uint32, SoloMatch>::iterator mi = s_soloMatch.begin(); mi != s_soloMatch.end(); )
    {
        Battleground* mb = sBattlegroundMgr->GetBattleground(mi->first, BATTLEGROUND_TYPE_NONE);
        if (!mb)
            s_soloMatch.erase(mi++);                    // gone without a result
        else if (mb->GetStatus() == STATUS_WAIT_LEAVE)
        {
            BOTLOG_INFO("PlayerBots: %ux%u arena %u finished, winner index %u, %u real players rated", uint32(mi->second.type), uint32(mi->second.type), mi->first, uint32(mb->GetWinner()), uint32(mi->second.players.size()));
            FinishSoloMatch(mi->second, mb);
            s_soloMatch.erase(mi++);
        }
        else
            ++mi;
    }

    // ---- 0c. .1v1 join: bot opponent after CommandWaitSeconds ----
    for (std::map<uint64, V1Req>::iterator vi = s_v1.begin(); vi != s_v1.end(); )
    {
        V1Req& vr = vi->second;
        Player* pl = ObjectAccessor::FindPlayer(vi->first);
        std::map<uint32, PlayerBotEntry>::iterator be = vr.botGuid ? m_bots.find(vr.botGuid) : m_bots.end();
        Player* bp = (be != m_bots.end() && be->second.session) ? be->second.session->GetPlayer() : NULL;
        bool done = false, removeBot = false;
        if (!pl || !pl->IsInWorld())
            done = removeBot = true;
        else if (pl->InBattleground())
            done = true;                                    // matched (the bot is in the arena too, or someone else)
        else if (!sArena1v1Mgr->IsQueued(pl->GetGUID()))
            done = removeBot = true;                        // the player left the queue
        else if (!vr.botGuid)
        {
            if (m_arClock - vr.start >= m_config.odCmdWaitSec * 1000 && m_bots.size() < m_config.maxTotal)
            {
                uint8 cls;
                BotRole role;
                RandomDef(0, cls, role);
                std::string err = AddBattleBot(pl->GetTeam(), cls, pl->getLevel(), role, 0, 0, false, 2, 0x10000000u | pl->GetGUIDLow());
                if (!err.empty())
                    done = true;
                else
                {
                    vr.botCreated = std::max<uint32>(m_arClock, 1);
                    for (std::map<uint32, PlayerBotEntry>::iterator it = m_bots.begin(); it != m_bots.end(); ++it)
                        if (it->second.odKey == (0x10000000u | pl->GetGUIDLow()))
                            vr.botGuid = it->first;
                    if (!vr.botGuid)
                        done = true;
                    else
                        ChatHandler(pl->GetSession()).SendSysMessage("No opponent found: a bot opponent is joining the 1v1 arena.");
                }
            }
        }
        else if (!vr.joined)
        {
            if (be == m_bots.end() || be->second.state == BOT_STATE_REMOVING)
                done = true;
            else if (be->second.state == BOT_STATE_ACTIVE && bp && IsFreeArenaBot(bp) && m_arClock - vr.botCreated >= m_config.odArenaJoinMs)
            {
                if (sArena1v1Mgr->Join(bp))
                    vr.joined = true;
                else
                {
                    done = removeBot = true;
                    ChatHandler(pl->GetSession()).SendSysMessage("The bot opponent could not join the 1v1 arena.");
                }
            }
            else if (m_arClock - vr.botCreated > 60000)
                done = removeBot = true;
        }
        if (removeBot && be != m_bots.end())
        {
            if (bp && sArena1v1Mgr->IsQueued(bp->GetGUID()))
                sArena1v1Mgr->Leave(bp);
            be->second.state = BOT_STATE_REMOVING;
        }
        if (done)
            s_v1.erase(vi++);
        else
            ++vi;
    }

    // ---- 1. bookkeeping of the created bots ----
    uint32 loggingIn = 0;
    std::map<uint32, std::vector<PlayerBotEntry*> > byKey;
    for (std::map<uint32, PlayerBotEntry>::iterator itr = m_bots.begin(); itr != m_bots.end(); ++itr)
    {
        PlayerBotEntry& e = itr->second;
        if (e.kind != BOT_KIND_BATTLE || e.pool != 2 || e.state == BOT_STATE_REMOVING)
            continue;
        if (e.state == BOT_STATE_LOGIN)
        {
            ++loggingIn;
            byKey[e.odKey].push_back(&e);
            continue;
        }
        Player* p = e.session ? e.session->GetPlayer() : NULL;
        if (!p)
        {
            e.state = BOT_STATE_REMOVING;
            continue;
        }
        bool busy = p->InBattleground() || p->InBattlegroundQueue() || p->IsBeingTeleported();
        if (busy)
        {
            e.odUsed = true;
            e.odIdle = 0;
        }
        else if (e.odUsed)
        {
            e.odIdle += elapsed;
            if (e.odIdle >= 8000)
            {
                if (p->GetGroup())
                    DisbandBotGroup(p);
                e.state = BOT_STATE_REMOVING;       // match over: the bot disappears
                continue;
            }
        }
        else if (e.age > 180000)                    // created for a request that never happened
        {
            if (p->GetGroup())
                DisbandBotGroup(p);
            e.state = BOT_STATE_REMOVING;
            continue;
        }
        byKey[e.odKey].push_back(&e);
    }

    // ---- 2. battlegrounds ----
    static uint32 const bgTypes[9] = { BATTLEGROUND_RB, BATTLEGROUND_WS, BATTLEGROUND_AB, BATTLEGROUND_EY, BATTLEGROUND_BFG, BATTLEGROUND_TP, BATTLEGROUND_SA, BATTLEGROUND_IC, BATTLEGROUND_AV };
    uint32 spawnBudget = (loggingIn >= 12) ? 0 : 3;
    for (int bi = 0; bi < 9; ++bi)
    {
        BattlegroundTypeId typeId = BattlegroundTypeId(bgTypes[bi]);
        Battleground* tmpl = sBattlegroundMgr->GetBattlegroundTemplate(typeId);
        if (!tmpl || DisableMgr::IsDisabledFor(DISABLE_TYPE_BATTLEGROUND, typeId, NULL))
            continue;
        BattlegroundQueueTypeId qt = BattlegroundMgr::BGQueueTypeId(typeId, 0);
        BattlegroundQueue& queue = sBattlegroundMgr->GetBattlegroundQueue(qt);
        for (uint32 b = 0; b < MAX_BATTLEGROUND_BRACKETS; ++b)
        {
            uint32 realCnt[2] = { 0, 0 }, botCnt[2] = { 0, 0 };
            uint32 oldest = 0;
            uint8 realLevel = 0;
            bool anyReal = false, realInvited = false;
            for (uint32 list = BG_QUEUE_PREMADE_ALLIANCE; list <= BG_QUEUE_NORMAL_HORDE; ++list)
            {
                for (BattlegroundQueue::GroupsQueueType::const_iterator itr = queue.m_QueuedGroups[b][list].begin(); itr != queue.m_QueuedGroups[b][list].end(); ++itr)
                {
                    GroupQueueInfo* gi = *itr;
                    if (gi->IsInvitedToBGInstanceGUID)
                    {
                        // already invited: the bots of this match must stay in the queue to accept their own invitation
                        for (std::map<uint64, PlayerQueueInfo*>::const_iterator pi = gi->Players.begin(); pi != gi->Players.end(); ++pi)
                            if (IsRealPlayer(pi->first))
                                realInvited = true;
                        continue;
                    }
                    int ti = (gi->Team == ALLIANCE) ? 0 : 1;
                    for (std::map<uint64, PlayerQueueInfo*>::const_iterator pi = gi->Players.begin(); pi != gi->Players.end(); ++pi)
                    {
                        if (IsRealPlayer(pi->first))
                        {
                            ++realCnt[ti];
                            anyReal = true;
                            uint32 w = getMSTimeDiff(gi->JoinTime, nowMs);
                            if (w > oldest)
                                oldest = w;
                            if (Player* rp = ObjectAccessor::FindPlayer(pi->first))
                                realLevel = rp->getLevel();
                        }
                        else
                            ++botCnt[ti];
                    }
                }
            }
            uint32 key = (bgTypes[bi] << 4) + b + 1;
            std::vector<PlayerBotEntry*>& mine = byKey[key];
            if (!anyReal && realInvited)
                continue;
            if (!anyReal)
            {
                // nobody real is waiting any more: the bots leave the queue and are removed afterwards
                for (size_t i = 0; i < mine.size(); ++i)
                {
                    Player* p = mine[i]->session ? mine[i]->session->GetPlayer() : NULL;
                    if (p && mine[i]->state == BOT_STATE_ACTIVE && mine[i]->ai)
                    {
                        if (p->InBattlegroundQueue() && !p->InBattleground())
                            static_cast<BattleBotAI*>(mine[i]->ai)->LeaveQueues();
                        else if (!p->InBattleground() && !p->InBattlegroundQueue() && !mine[i]->odUsed)
                            static_cast<BattleBotAI*>(mine[i]->ai)->SetPendingBattleground(0);
                    }
                }
                continue;
            }
            if (oldest < m_config.odBgWaitSec * 1000)
                continue;

            // bots created for this queue that did not reach it yet count as present
            uint32 pending[2] = { 0, 0 };
            for (size_t i = 0; i < mine.size(); ++i)
            {
                Player* p = mine[i]->session ? mine[i]->session->GetPlayer() : NULL;
                if (mine[i]->odUsed || (p && p->InBattlegroundQueue()))
                    continue;
                ++pending[mine[i]->team == ALLIANCE ? 0 : 1];
            }

            uint32 minPT = tmpl->GetMinPlayersPerTeam(), maxPT = tmpl->GetMaxPlayersPerTeam();
            uint32 target;
            if (typeId == BATTLEGROUND_RB)
                target = std::max<uint32>(5, std::min<uint32>(10, std::max(realCnt[0], realCnt[1])));
            else
                target = std::min(maxPT, std::max(minPT, std::max(realCnt[0], realCnt[1])));
            target = std::min<uint32>(target, std::max<uint32>(minPT, m_config.odMaxBotsPerTeam));

            for (int ti = 0; ti < 2; ++ti)
            {
                int have = int(realCnt[ti] + botCnt[ti] + pending[ti]);
                int need = int(target) - have;
                while (need > 0 && spawnBudget > 0 && m_bots.size() < m_config.maxTotal)
                {
                    uint32 slot = botCnt[ti] + pending[ti];
                    uint8 cls;
                    BotRole role;
                    RandomDef(slot, cls, role);
                    uint8 maxLevel = uint8(sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL));
                    uint8 level = realLevel ? realLevel : uint8(std::min<uint32>(m_config.battleLevel, maxLevel));
                    std::string err = AddBattleBot(ti == 0 ? ALLIANCE : HORDE, cls, level, role, uint32(typeId), uint8(slot), false, 2, key);
                    if (!err.empty())
                    {
                        BOTLOG_ERROR("PlayerBots: on-demand battleground bot failed: %s", err.c_str());
                        spawnBudget = 0;
                        break;
                    }
                    ++pending[ti];
                    --need;
                    --spawnBudget;
                }
            }
        }
    }

    // ---- 3. arenas ----
    static uint8 const types[3] = { 2, 3, 5 };
    std::set<uint32> seen;
    for (int tIdx = 0; tIdx < 3; ++tIdx)
    {
        uint8 arenaType = types[tIdx];
        BattlegroundQueueTypeId qt = BattlegroundMgr::BGQueueTypeId(BATTLEGROUND_AA, arenaType);
        BattlegroundQueue& queue = sBattlegroundMgr->GetBattlegroundQueue(qt);
        for (uint32 b = 0; b < MAX_BATTLEGROUND_BRACKETS; ++b)
        {
            std::vector<GroupQueueInfo*> real;
            std::vector<uint32> listOf;
            uint32 teamHas[2] = { 0, 0 };            // groups of each faction (real or bot) that wait
            for (uint32 list = BG_QUEUE_PREMADE_ALLIANCE; list <= BG_QUEUE_NORMAL_HORDE; ++list)
                for (BattlegroundQueue::GroupsQueueType::const_iterator itr = queue.m_QueuedGroups[b][list].begin(); itr != queue.m_QueuedGroups[b][list].end(); ++itr)
                {
                    GroupQueueInfo* gi = *itr;
                    if (gi->IsInvitedToBGInstanceGUID)
                    {
                        // invited to the arena: the request stays alive so its bots are not sent away
                        for (std::map<uint64, PlayerQueueInfo*>::const_iterator pi = gi->Players.begin(); pi != gi->Players.end(); ++pi)
                            if (IsRealPlayer(pi->first))
                            {
                                seen.insert(0x40000000u | ((uint32(reinterpret_cast<size_t>(gi)) ^ (gi->JoinTime * 2654435761u)) & 0x3FFFFFFFu));
                                break;
                            }
                        continue;
                    }
                    ++teamHas[gi->Team == ALLIANCE ? 0 : 1];
                    bool hasReal = false;
                    for (std::map<uint64, PlayerQueueInfo*>::const_iterator pi = gi->Players.begin(); pi != gi->Players.end(); ++pi)
                        if (IsRealPlayer(pi->first))
                            hasReal = true;
                    if (hasReal)
                    {
                        listOf.push_back(list);
                        real.push_back(gi);
                    }
                }
            for (size_t r = 0; r < real.size(); ++r)
            {
                GroupQueueInfo* rg = real[r];
                uint32 key = 0x40000000u | ((uint32(reinterpret_cast<size_t>(rg)) ^ (rg->JoinTime * 2654435761u)) & 0x3FFFFFFFu);
                seen.insert(key);
                uint32 oppTeam = (rg->Team == ALLIANCE) ? HORDE : ALLIANCE;
                int oi = (oppTeam == ALLIANCE) ? 0 : 1;
                ArenaReq& req = s_arReq[key];
                static std::set<uint32> s_seenLogged;
                if (!req.created && BotLog::On(1) && s_seenLogged.insert(key).second)
                {
                    std::string who;
                    for (std::map<uint64, PlayerQueueInfo*>::const_iterator pi = rg->Players.begin(); pi != rg->Players.end(); ++pi)
                        if (Player* wp = ObjectAccessor::FindPlayer(pi->first))
                            who += wp->GetName() + (IsRealPlayer(pi->first) ? " " : "(bot) ");
                    BotLog::Write(1, "QUEUE", "real arena group seen in the %ux%u queue: %s, rated %u, rating %u, mmr %u, team %u, members: %s",
                        uint32(arenaType), uint32(arenaType), rg->Team == ALLIANCE ? "Alliance" : "Horde", uint32(rg->IsRated), uint32(rg->ArenaTeamRating), uint32(rg->ArenaMatchmakerRating), rg->ArenaTeamId, who.c_str());
                }
                req.lastSeen = m_arClock;
                if (req.queued)
                    continue;
                // how many real groups of this faction come before this one: each needs its own opponent group
                uint32 before = 0;
                for (size_t q = 0; q < r; ++q)
                    if (real[q]->Team == rg->Team)
                        ++before;
                if (req.guids.empty() && teamHas[oi] > before)
                    continue;                       // a real opponent (or the bots of another request) already waits
                bool cmdGroup = false;
                for (std::map<uint64, PlayerQueueInfo*>::const_iterator pi = rg->Players.begin(); pi != rg->Players.end(); ++pi)
                    if (s_cmdPlayers.find(pi->first) != s_cmdPlayers.end())
                        cmdGroup = true;
                uint32 waitSec = cmdGroup ? m_config.odCmdWaitSec : m_config.odArenaSpawnSec;
                if (req.guids.empty() && getMSTimeDiff(rg->JoinTime, nowMs) < waitSec * 1000)
                    continue;

                if (req.guids.empty() && !req.spawned)
                    BOTLOG_INFO("PlayerBots: arena %ux%u: no opponent for a real group, creating %s bots", uint32(arenaType), uint32(arenaType), oppTeam == ALLIANCE ? "Alliance" : "Horde");
                // create the bots
                while (req.spawned < arenaType && m_bots.size() < m_config.maxTotal)
                {
                    uint32 slot = req.spawned;
                    uint8 cls;
                    BotRole role;
                    RandomDef(slot, cls, role);
                    uint8 level = 0;
                    for (std::map<uint64, PlayerQueueInfo*>::const_iterator pi = rg->Players.begin(); pi != rg->Players.end(); ++pi)
                        if (Player* rp = ObjectAccessor::FindPlayer(pi->first))
                            level = std::max(level, rp->getLevel());
                    if (!level)
                        level = uint8(std::min<uint32>(m_config.battleLevel, sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL)));
                    std::string err = AddBattleBot(oppTeam, cls, level, role, 0, uint8(slot), false, 2, key);
                    if (!err.empty())
                    {
                        BOTLOG_ERROR("PlayerBots: on-demand arena bot failed: %s", err.c_str());
                        break;
                    }
                    if (!req.created)
                        req.created = std::max<uint32>(m_arClock, 1);
                    ++req.spawned;
                    uint32 newest = 0;
                    for (std::map<uint32, PlayerBotEntry>::iterator it = m_bots.begin(); it != m_bots.end(); ++it)
                        if (it->second.odKey == key && std::find(req.guids.begin(), req.guids.end(), it->first) == req.guids.end())
                            newest = it->first;
                    if (newest)
                        req.guids.push_back(newest);
                }
                if (req.spawned < arenaType)
                    continue;

                // all online and the join delay is over?
                std::vector<BattleBotAI*> members;
                bool allReady = true;
                for (size_t g = 0; g < req.guids.size(); ++g)
                {
                    std::map<uint32, PlayerBotEntry>::iterator it = m_bots.find(req.guids[g]);
                    if (it == m_bots.end() || it->second.state == BOT_STATE_REMOVING)
                    {
                        allReady = false;
                        break;
                    }
                    Player* p = it->second.session ? it->second.session->GetPlayer() : NULL;
                    if (it->second.state != BOT_STATE_ACTIVE || !it->second.ai || !p || !IsFreeArenaBot(p) || p->GetGroup())
                    {
                        allReady = false;
                        break;
                    }
                    members.push_back(static_cast<BattleBotAI*>(it->second.ai));
                }
                if (!allReady || members.size() < arenaType || m_arClock - req.created < m_config.odArenaJoinMs)
                {
                    if (m_arClock - req.created > 90000)
                    {
                        // the team never came online: forget it, the next pass creates a new one
                        for (size_t g = 0; g < req.guids.size(); ++g)
                        {
                            std::map<uint32, PlayerBotEntry>::iterator it = m_bots.find(req.guids[g]);
                            if (it != m_bots.end())
                                it->second.state = BOT_STATE_REMOVING;
                        }
                        req = ArenaReq();
                    }
                    continue;
                }

                RatedInfo ri;
                if (rg->IsRated && rg->ArenaTeamId)
                {
                    uint32 id = EnsureBotArenaTeam(members, arenaType, oppTeam, rg->ArenaTeamRating);
                    if (id)
                    {
                        ri.rated = true;
                        ri.teamId = id;
                        ri.rating = rg->ArenaTeamRating;
                        ri.mmr = rg->ArenaMatchmakerRating;
                    }
                }
                if (FormArenaGroup(members, arenaType, ri))
                {
                    req.queued = true;
                    if (rg->IsRated && !ri.rated)
                    {
                        queue.m_QueuedGroups[b][listOf[r]].remove(rg);
                        rg->IsRated = false;
                        rg->ArenaTeamId = 0;
                        queue.m_QueuedGroups[b][rg->Team == HORDE ? BG_QUEUE_NORMAL_HORDE : BG_QUEUE_NORMAL_ALLIANCE].push_back(rg);
                        sBattlegroundMgr->ScheduleQueueUpdate(0, arenaType, qt, BATTLEGROUND_AA, BattlegroundBracketId(b));
                    }
                    BOTLOG_INFO("PlayerBots: %u on-demand arena bots queued against a %ux%u group (%s)", uint32(arenaType), arenaType, arenaType, ri.rated ? "rated" : "skirmish");
                }
                else
                {
                    for (size_t g = 0; g < req.guids.size(); ++g)
                    {
                        std::map<uint32, PlayerBotEntry>::iterator it = m_bots.find(req.guids[g]);
                        if (it != m_bots.end())
                            it->second.state = BOT_STATE_REMOVING;
                    }
                    req = ArenaReq();
                }
            }
        }
    }

    // requests of real groups that left the queue: waiting bots leave too and are removed
    for (std::map<uint32, ArenaReq>::iterator it = s_arReq.begin(); it != s_arReq.end(); )
    {
        if (seen.find(it->first) != seen.end())
        {
            ++it;
            continue;
        }
        bool anyLeft = false;
        for (size_t g = 0; g < it->second.guids.size(); ++g)
        {
            std::map<uint32, PlayerBotEntry>::iterator be = m_bots.find(it->second.guids[g]);
            if (be == m_bots.end() || be->second.state == BOT_STATE_REMOVING)
                continue;
            anyLeft = true;
            if (be->second.state != BOT_STATE_ACTIVE || !be->second.ai)
                continue;
            Player* p = be->second.session ? be->second.session->GetPlayer() : NULL;
            if (!p || p->InBattleground())
                continue;
            if (p->InBattlegroundQueue())
                static_cast<BattleBotAI*>(be->second.ai)->LeaveQueues();
            else
            {
                if (p->GetGroup())
                    DisbandBotGroup(p);
                be->second.state = BOT_STATE_REMOVING;
            }
        }
        if (!anyLeft || m_arClock - it->second.lastSeen > 600000)
            s_arReq.erase(it++);
        else
            ++it;
    }
}


std::string PlayerBotMgr::ArenaFillJoin(Player* player, uint8 arenaType)
{
    if (!m_config.enabled || !m_config.battleBotsEnable || !m_config.odEnable)
        return "Arena bots are disabled (PlayerBots.OnDemand.Enable).";
    if (arenaType != 2 && arenaType != 3 && arenaType != 5)
        return "Unknown arena size.";
    if (player->InBattleground())
        return "You are already in a battleground / arena.";
    if (player->InBattlegroundQueue())
        return "Leave your other battleground / arena queue first.";
    if (s_fill.find(player->GetGUID()) != s_fill.end())
        return "Your team is already being prepared.";
    if (player->duel)
        return "You cannot queue while in a duel.";
    Battleground* tmpl = sBattlegroundMgr->GetBattlegroundTemplate(BATTLEGROUND_AA);
    if (!tmpl || !GetBattlegroundBracketByLevel(tmpl->GetMapId(), player->getLevel()))
        return "No arena bracket for your level.";

    uint32 count = 1;
    if (Group* g = player->GetGroup())
    {
        if (!g->IsLeader(player->GetGUID()))
            return "Only the group leader can queue.";
        count = g->GetMembersCount();
        if (count > arenaType)
            return "Your group is bigger than the arena team.";
    }
    uint32 missing = arenaType - count;
    s_cmdPlayers[player->GetGUID()] = arenaType;
    std::string cterr = CheckCommandTeam(player, arenaType);
    if (!cterr.empty())
    {
        s_cmdPlayers.erase(player->GetGUID());
        return cterr;
    }
    if (missing == 0)
    {
        std::string e2;
        if (!EnsureCommandTeam(player, arenaType, e2))
        {
            s_cmdPlayers.erase(player->GetGUID());
            return e2;
        }
        std::string r = ArenaTeamJoin(player, arenaType);
        if (!r.empty())
            s_cmdPlayers.erase(player->GetGUID());
        return r;
    }
    if (m_bots.size() + missing + arenaType > m_config.maxTotal)
        return "The server reached the maximum number of bots.";

    BotLog::Write(1, "QUEUE", ".%ux%u join by %s: group of %u, %u bot team mate(s) are created", uint32(arenaType), uint32(arenaType), player->GetName().c_str(), count, missing);
    FillReq req;
    req.arenaType = arenaType;
    req.created = std::max<uint32>(m_arClock, 1);
    uint32 key = 0x20000000u | player->GetGUIDLow();
    for (uint32 i = 0; i < missing; ++i)
    {
        uint32 slot = count + i;
        uint8 cls;
        BotRole role;
        RandomDef(slot, cls, role);
        std::string err = AddBattleBot(player->GetTeam(), cls, player->getLevel(), role, 0, uint8(slot), false, 2, key);
        if (!err.empty())
        {
            for (size_t g = 0; g < req.guids.size(); ++g)
            {
                std::map<uint32, PlayerBotEntry>::iterator it = m_bots.find(req.guids[g]);
                if (it != m_bots.end())
                    it->second.state = BOT_STATE_REMOVING;
            }
            return err;
        }
        for (std::map<uint32, PlayerBotEntry>::iterator it = m_bots.begin(); it != m_bots.end(); ++it)
            if (it->second.odKey == key && std::find(req.guids.begin(), req.guids.end(), it->first) == req.guids.end())
                req.guids.push_back(it->first);
    }
    s_fill[player->GetGUID()] = req;
    return "";
}

// .bg join <wsg|ab|av|eots|sota|ioc|tp|bfg> : the normal battleground queue of the core (alone or as the leader of a group). The
// on-demand system fills both sides with bots when not enough real players come.
std::string PlayerBotMgr::BgJoin(Player* player, uint32 bgTypeId_)
{
    BattlegroundTypeId bgTypeId = BattlegroundTypeId(bgTypeId_);
    if (!sBattlemasterListStore.LookupEntry(bgTypeId_) || DisableMgr::IsDisabledFor(DISABLE_TYPE_BATTLEGROUND, bgTypeId_, NULL))
        return "This battleground is not available.";
    if (player->InBattleground())
        return "You are already in a battleground / arena.";
    if (player->isUsingLfg())
        return "You cannot queue while in the dungeon finder.";
    if (player->duel)
        return "You cannot queue while in a duel.";
    Battleground* bg = sBattlegroundMgr->GetBattlegroundTemplate(bgTypeId);
    if (!bg)
        return "This battleground is not available.";
    PvPDifficultyEntry const* bracket = GetBattlegroundBracketByLevel(bg->GetMapId(), player->getLevel());
    if (!bracket)
        return "No bracket for your level.";
    BattlegroundQueueTypeId qt = BattlegroundMgr::BGQueueTypeId(bgTypeId, 0);
    if (player->GetBattlegroundQueueIndex(qt) < PLAYER_MAX_BATTLEGROUND_QUEUES)
        return "You are already in this queue.";
    if (!player->HasFreeBattlegroundQueueId())
        return "You are in too many queues.";
    BattlegroundQueue& queue = sBattlegroundMgr->GetBattlegroundQueue(qt);
    Group* grp = player->GetGroup();
    std::vector<Player*> members;
    GroupQueueInfo* ginfo = NULL;
    if (!grp)
    {
        if (!player->CanJoinToBattleground(bg))
            return "You are a deserter and cannot join yet.";
        ginfo = queue.AddGroup(player, NULL, bgTypeId, bracket, 0, false, false, 0, 0);
        members.push_back(player);
    }
    else
    {
        if (!grp->IsLeader(player->GetGUID()))
            return "Only the group leader can queue.";
        GroupJoinBattlegroundResult err = grp->CanJoinBattlegroundQueue(bg, qt, 0, bg->GetMaxPlayersPerTeam(), false, 0);
        if (err)
        {
            WorldPacket data;
            sBattlegroundMgr->BuildStatusFailedPacket(&data, bg, player, 0, err);
            player->GetSession()->SendPacket(&data);
            return "The group cannot join this battleground (size / level / deserter).";
        }
        ginfo = queue.AddGroup(player, grp, bgTypeId, bracket, 0, false, grp->GetMembersCount() >= bg->GetMinPlayersPerTeam(), 0, 0);
        for (GroupReference* itr = grp->GetFirstMember(); itr != NULL; itr = itr->next())
            if (Player* m = itr->getSource())
                members.push_back(m);
    }
    if (!ginfo)
        return "The queue could not be joined.";
    uint32 avg = queue.GetAverageQueueWaitTime(ginfo, bracket->GetBracketId());
    for (size_t i = 0; i < members.size(); ++i)
    {
        Player* m = members[i];
        uint32 qs = m->AddBattlegroundQueueId(qt);
        m->AddBattlegroundQueueJoinTime(bgTypeId, ginfo->JoinTime);
        WorldPacket data;
        sBattlegroundMgr->BuildBattlegroundStatusPacket(&data, bg, m, qs, STATUS_WAIT_QUEUE, avg, ginfo->JoinTime, ginfo->ArenaType);
        m->GetSession()->SendPacket(&data);
    }
    sBattlegroundMgr->ScheduleQueueUpdate(0, 0, qt, bgTypeId, bracket->GetBracketId());
    BotLog::Write(1, "QUEUE", "BG %s queued by %s (%u player(s), bracket %u)", bg->GetName(), player->GetName().c_str(), uint32(members.size()), uint32(bracket->GetBracketId()));
    return "";
}

// .bg leave : out of every battleground queue (not the arenas)
std::string PlayerBotMgr::BgLeave(Player* player)
{
    static BattlegroundTypeId const types[8] = { BATTLEGROUND_AV, BATTLEGROUND_WS, BATTLEGROUND_AB, BATTLEGROUND_EY, BATTLEGROUND_SA, BATTLEGROUND_IC, BATTLEGROUND_TP, BATTLEGROUND_BFG };
    bool did = false;
    for (int i = 0; i < 8; ++i)
    {
        Battleground* tmpl = sBattlegroundMgr->GetBattlegroundTemplate(types[i]);
        BattlegroundQueueTypeId qt = BattlegroundMgr::BGQueueTypeId(types[i], 0);
        uint32 idx = player->GetBattlegroundQueueIndex(qt);
        if (!tmpl || idx >= PLAYER_MAX_BATTLEGROUND_QUEUES)
            continue;
        WorldPacket data;
        sBattlegroundMgr->BuildBattlegroundStatusPacket(&data, tmpl, player, idx, STATUS_NONE, player->GetBattlegroundQueueJoinTime(types[i]), 0, 0);
        player->GetSession()->SendPacket(&data);
        player->RemoveBattlegroundQueueId(qt);
        sBattlegroundMgr->GetBattlegroundQueue(qt).RemovePlayer(player->GetGUID(), true);
        did = true;
    }
    return did ? "" : "You are in no battleground queue.";
}

// .2v2 / .3v3 / .5v5 join: a RATED queue of a real arena team. The group must be exactly one arena team of that size; the team and
// its characters win / lose rating through the normal core rules. The opposing bot team (patched with the same rating) is created
// by the on-demand arena system when no real opponent shows up.
std::string PlayerBotMgr::ArenaTeamJoin(Player* player, uint8 arenaType)
{
    if (arenaType != 2 && arenaType != 3 && arenaType != 5)
        return "Unknown arena size.";
    if (player->InBattleground())
        return "You are already in a battleground / arena.";
    if (player->InBattlegroundQueue())
        return "Leave your other battleground / arena queue first.";
    if (player->duel)
        return "You cannot queue while in a duel.";
    Battleground* bg = sBattlegroundMgr->GetBattlegroundTemplate(BATTLEGROUND_AA);
    if (!bg)
        return "Arenas are not available.";
    if (DisableMgr::IsDisabledFor(DISABLE_TYPE_BATTLEGROUND, BATTLEGROUND_AA, NULL))
        return "Arenas are disabled.";
    PvPDifficultyEntry const* bracket = GetBattlegroundBracketByLevel(bg->GetMapId(), player->getLevel());
    if (!bracket)
        return "No arena bracket for your level.";

    char buf[256];
    Group* grp = player->GetGroup();
    if (!grp)
    {
        snprintf(buf, sizeof(buf), "A rated %ux%u needs a group of %u players that all belong to the same %ux%u arena team. Form the group first (or use \".%ux%u practice\" for an unrated game with bot team mates).",
            uint32(arenaType), uint32(arenaType), uint32(arenaType), uint32(arenaType), uint32(arenaType), uint32(arenaType), uint32(arenaType));
        return buf;
    }
    if (!grp->IsLeader(player->GetGUID()))
        return "Only the group leader can queue.";
    if (grp->GetMembersCount() != arenaType)
    {
        snprintf(buf, sizeof(buf), "Your group has %u members, a %ux%u team needs exactly %u.", uint32(grp->GetMembersCount()), uint32(arenaType), uint32(arenaType), uint32(arenaType));
        return buf;
    }
    uint8 slot = ArenaTeam::GetSlotByType(arenaType);
    uint32 teamId = player->GetArenaTeamId(slot);
    ArenaTeam* team = sArenaTeamMgr->GetArenaTeamById(teamId);
    if (!teamId || !team)
    {
        snprintf(buf, sizeof(buf), "You are not in a %ux%u arena team. Create one at the arena charter master first.", uint32(arenaType), uint32(arenaType));
        return buf;
    }
    if (team->GetType() != arenaType)
    {
        snprintf(buf, sizeof(buf), "Your team \"%s\" is a %ux%u team (slot %u), not %ux%u.", team->GetName().c_str(), uint32(team->GetType()), uint32(team->GetType()), uint32(slot), uint32(arenaType), uint32(arenaType));
        return buf;
    }
    for (GroupReference* itr = grp->GetFirstMember(); itr != NULL; itr = itr->next())
    {
        Player* m = itr->getSource();
        if (!m)
            return "A group member is not online.";
        if (m->GetArenaTeamId(slot) != teamId)
        {
            snprintf(buf, sizeof(buf), "%s is not a member of your arena team \"%s\": the whole group must be in the same team.", m->GetName().c_str(), team->GetName().c_str());
            return buf;
        }
        if (m->InBattleground() || m->InBattlegroundQueue())
        {
            snprintf(buf, sizeof(buf), "%s is already in a battleground / arena queue.", m->GetName().c_str());
            return buf;
        }
    }

    uint32 rating = team->GetRating();
    if (rating == 0)
        rating = 1;
    uint32 mmr = team->GetAverageMMR(grp);
    BattlegroundQueueTypeId queueType = BattlegroundMgr::BGQueueTypeId(BATTLEGROUND_AA, arenaType);
    GroupJoinBattlegroundResult err = grp->CanJoinBattlegroundQueue(bg, queueType, arenaType, arenaType, true, slot);
    if (err)
    {
        WorldPacket data;
        sBattlegroundMgr->BuildStatusFailedPacket(&data, bg, player, 0, err);
        player->GetSession()->SendPacket(&data);
        return "The group cannot join the rated arena queue (level / team / queue restrictions).";
    }
    BattlegroundQueue& queue = sBattlegroundMgr->GetBattlegroundQueue(queueType);
    GroupQueueInfo* ginfo = queue.AddGroup(player, grp, BATTLEGROUND_AA, bracket, arenaType, true, false, rating, mmr, teamId);
    if (!ginfo)
        return "The arena queue could not be joined.";
    uint32 avg = queue.GetAverageQueueWaitTime(ginfo, bracket->GetBracketId());
    for (GroupReference* itr = grp->GetFirstMember(); itr != NULL; itr = itr->next())
    {
        Player* m = itr->getSource();
        if (!m)
            continue;
        uint32 qs = m->AddBattlegroundQueueId(queueType);
        m->AddBattlegroundQueueJoinTime(BATTLEGROUND_AA, ginfo->JoinTime);
        WorldPacket data;
        sBattlegroundMgr->BuildBattlegroundStatusPacket(&data, bg, m, qs, STATUS_WAIT_QUEUE, avg, ginfo->JoinTime, arenaType);
        m->GetSession()->SendPacket(&data);
        if (m->GetSession() && !m->GetSession()->IsBot())
        {
            snprintf(buf, sizeof(buf), "Rated %ux%u queue joined with team \"%s\" (rating %u). An opponent bot team is added if nobody real is found.", uint32(arenaType), uint32(arenaType), team->GetName().c_str(), uint32(rating));
            ChatHandler(m->GetSession()).SendSysMessage(buf);
        }
    }
    sBattlegroundMgr->ScheduleQueueUpdate(mmr, arenaType, queueType, BATTLEGROUND_AA, bracket->GetBracketId());
    s_cmdPlayers[player->GetGUID()] = arenaType;     // the opponents come after CommandWaitSeconds
    BotLog::Write(1, "QUEUE", "RATED %ux%u queued by %s: team \"%s\" id %u type %u rating %u mmr %u, group of %u",
        uint32(arenaType), uint32(arenaType), player->GetName().c_str(), team->GetName().c_str(), teamId, uint32(team->GetType()), rating, mmr, uint32(grp->GetMembersCount()));
    return "";
}

// Rating of the arena team and the character of the player, and the solo (practice) rating.
std::string PlayerBotMgr::ArenaTeamRatingText(Player* player, uint8 arenaType)
{
    char buf[300];
    std::string out;
    ArenaTeam* team = sArenaTeamMgr->GetArenaTeamById(player->GetArenaTeamId(ArenaTeam::GetSlotByType(arenaType)));
    if (team)
    {
        ArenaTeamMember* mem = team->GetMember(player->GetGUID());
        ArenaTeamStats const& st = team->GetStats();
        snprintf(buf, sizeof(buf), "Team \"%s\" %ux%u: Rating %u | Week %u/%u | Season %u/%u | You: personal rating %u, MMR %u.\n",
            team->GetName().c_str(), uint32(arenaType), uint32(arenaType), uint32(st.Rating), uint32(st.WeekWins), uint32(st.WeekGames), uint32(st.SeasonWins), uint32(st.SeasonGames),
            mem ? uint32(mem->PersonalRating) : 0u, mem ? uint32(mem->MatchMakerRating) : 0u);
        out = buf;
    }
    else
    {
        snprintf(buf, sizeof(buf), "You are not in a %ux%u arena team (rated games need one).\n", uint32(arenaType), uint32(arenaType));
        out = buf;
    }
    for (uint8 s = 0; s < MAX_ARENA_SLOT; ++s)
    {
        ArenaTeam* t = sArenaTeamMgr->GetArenaTeamById(player->GetArenaTeamId(s));
        char tb[160];
        if (t)
            snprintf(tb, sizeof(tb), "team %s (id %u, type %u, members %u)", t->GetName().c_str(), t->GetId(), uint32(t->GetType()), uint32(t->GetMembersSize()));
        else
            snprintf(tb, sizeof(tb), "no team");
        snprintf(buf, sizeof(buf), "[slot %u = %ux%u] %s\n", uint32(s), uint32(ArenaTeam::GetTypeBySlot(s)), uint32(ArenaTeam::GetTypeBySlot(s)), tb);
        out += buf;
    }
    out += "Practice: " + ArenaSoloRating(player, arenaType);
    return out;
}

std::string PlayerBotMgr::ArenaFillLeave(Player* player)
{
    bool did = false;
    std::map<uint64, FillReq>::iterator fi = s_fill.find(player->GetGUID());
    if (fi != s_fill.end())
    {
        for (size_t g = 0; g < fi->second.guids.size(); ++g)
        {
            std::map<uint32, PlayerBotEntry>::iterator it = m_bots.find(fi->second.guids[g]);
            if (it != m_bots.end())
                it->second.state = BOT_STATE_REMOVING;
        }
        s_fill.erase(fi);
        did = true;
    }
    if (player->InBattlegroundQueue() && !player->InBattleground())
    {
        // the bots of the group leave first, then the player
        if (Group* grp = player->GetGroup())
            for (GroupReference* itr = grp->GetFirstMember(); itr != NULL; itr = itr->next())
            {
                Player* m = itr->getSource();
                if (!m || m == player || !m->GetSession() || !m->GetSession()->IsBot())
                    continue;
                std::map<uint32, PlayerBotEntry>::iterator it = m_bots.find(m->GetGUIDLow());
                if (it != m_bots.end() && it->second.ai)
                    static_cast<BattleBotAI*>(it->second.ai)->LeaveQueues();
            }
        Battleground* tmpl = sBattlegroundMgr->GetBattlegroundTemplate(BATTLEGROUND_AA);
        static uint8 const types[3] = { 2, 3, 5 };
        std::vector<Player*> leavers;
        leavers.push_back(player);
        if (Group* grp = player->GetGroup())
            for (GroupReference* itr = grp->GetFirstMember(); itr != NULL; itr = itr->next())
            {
                Player* m = itr->getSource();
                if (m && m != player && m->GetSession() && !m->GetSession()->IsBot() && m->InBattlegroundQueue() && !m->InBattleground())
                    leavers.push_back(m);       // the rated team leaves together
            }
        for (size_t li = 0; li < leavers.size(); ++li)
        {
            Player* lp = leavers[li];
            for (int i = 0; tmpl && i < 3; ++i)
            {
                BattlegroundQueueTypeId qt = BattlegroundMgr::BGQueueTypeId(BATTLEGROUND_AA, types[i]);
                uint32 idx = lp->GetBattlegroundQueueIndex(qt);
                if (idx >= PLAYER_MAX_BATTLEGROUND_QUEUES)
                    continue;
                WorldPacket data;
                sBattlegroundMgr->BuildBattlegroundStatusPacket(&data, tmpl, lp, idx, STATUS_NONE, lp->GetBattlegroundQueueJoinTime(BATTLEGROUND_AA), 0, types[i]);
                lp->GetSession()->SendPacket(&data);
                lp->RemoveBattlegroundQueueId(qt);
                sBattlegroundMgr->GetBattlegroundQueue(qt).RemovePlayer(lp->GetGUID(), true);
                did = true;
            }
        }
    }
    else if (player->InBattleground())
    {
        player->LeaveBattleground();
        did = true;
    }
    return did ? "" : "You are not queued.";
}

void PlayerBotMgr::Arena1v1Watch(Player* player)
{
    if (!player || !m_config.enabled || !m_config.battleBotsEnable || !m_config.odEnable)
        return;
    if (s_v1.find(player->GetGUID()) != s_v1.end())
        return;
    V1Req r;
    r.start = std::max<uint32>(m_arClock, 1);
    s_v1[player->GetGUID()] = r;
}

std::string PlayerBotMgr::ArenaSoloRating(Player* player, uint8 arenaType)
{
    char buf[200];
    SoloRating r = LoadSolo(player->GetGUID(), arenaType);
    snprintf(buf, sizeof(buf), "%ux%u Rating: %u | MMR: %u | Week: %u/%u | Season: %u/%u.", uint32(arenaType), uint32(arenaType), r.rating, r.mmr, r.weekWins, r.weekGames, r.seasonWins, r.seasonGames);
    return buf;
}
