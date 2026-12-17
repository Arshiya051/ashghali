/*
 * PlayerBots (Cataclysm 4.3.4) - battleground / arena bot.
 * GPL v2+, see PlayerBotMgr.h
 *
 * The bots use the core's own queues (so they fill real queues, real players can join a match with them) and
 * ride the normal CMSG_BATTLEFIELD_PORT handler to enter. Inside a battleground they play the objective:
 *
 *   Warsong Gulch / Twin Peaks : attackers take the enemy flag and run it home, defenders guard the own flag room,
 *                                healers escort the carrier, everybody hunts the enemy carrier
 *   Arathi Basin / Battle for Gilneas : every bot owns a node, captures it by clicking the banner, defenders stay,
 *                                attackers rotate to the next node that is not ours
 *   Eye of the Storm           : attackers fetch the centre flag and capture it at a tower the team controls,
 *                                the rest stands on the towers
 *   everything else / arenas   : focus fire on the most valuable enemy player, walk to the enemy start position
 */

#include "BotLog.h"
#include "BattleBotAI.h"
#include "ArenaTeam.h"
#include "ArenaTeamMgr.h"
#include "Player.h"
#include "Battleground.h"
#include "BattlegroundMgr.h"
#include "BattlegroundQueue.h"
#include "BattlegroundWS.h"
#include "BattlegroundTP.h"
#include "BattlegroundEY.h"
#include "BattlegroundAB.h"
#include "BattlegroundBFG.h"
#include "DBCStores.h"
#include "GameObject.h"
#include "MotionMaster.h"
#include "MoveSplineInit.h"
#include "PathGenerator.h"
#include "MMapFactory.h"
#include "MMapManager.h"
#include "DetourNavMeshQuery.h"
#include <ace/Thread_Mutex.h>
#include <ace/Guard_T.h>
#include <map>
#include "Map.h"
#include "CellImpl.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "ObjectAccessor.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "Opcodes.h"
#include "DisableMgr.h"
#include "Log.h"
#include <algorithm>
#include <cmath>
#include <set>

using namespace BotClassData;

namespace
{
    struct Pt { float x, y, z; };

    // ---------------------------------------------------------------------------------------------
    // Long distance navigation. The core's PathGenerator only keeps 74 polygons (about 300 yards) and the A* search of
    // the shared query is small, so on a big battleground it ends in a dead end next to a cliff or a wall (the bot walks
    // to the point that is closest to the goal as the crow flies). Here the whole route is computed in one go with a big
    // query of our own and handed out in short hops that the normal path finder can follow.
    // ---------------------------------------------------------------------------------------------
    struct NavEntry
    {
        NavEntry() : q(NULL), mesh(NULL), last(0) { }
        dtNavMeshQuery*  q;
        dtNavMesh const* mesh;
        uint32           last;
    };
    std::map<uint64, NavEntry> g_navQueries;
    ACE_Thread_Mutex g_navLock;

    bool FindPoly(dtNavMeshQuery const* q, dtQueryFilter const* f, float const* pos, dtPolyRef& ref, float* nearest)
    {
        float const ext1[3] = { 4.0f, 8.0f, 4.0f };
        float const ext2[3] = { 12.0f, 40.0f, 12.0f };
        ref = 0;
        if (dtStatusSucceed(q->findNearestPoly(pos, ext1, f, &ref, nearest)) && ref)
            return true;
        ref = 0;
        return dtStatusSucceed(q->findNearestPoly(pos, ext2, f, &ref, nearest)) && ref;
    }

    // out: x,y,z triplets, the first one is the start. complete = the route really reaches the goal
    bool BuildRoute(Map* map, float sx, float sy, float sz, float tx, float ty, float tz, std::vector<float>& out, bool& complete)
    {
        out.clear();
        complete = false;
        MMAP::MMapManager* mgr = MMAP::MMapFactory::createOrGetMMapManager();
        dtNavMesh const* mesh = mgr->GetNavMesh(map->GetId());
        if (!mesh)
            return false;

        // every tile on the way has to be loaded, otherwise the route is cut at the border of the loaded area
        float dx = tx - sx, dy = ty - sy;
        float len = std::sqrt(dx * dx + dy * dy);
        int steps = int(len / 90.0f);
        for (int i = 1; i <= steps; ++i)
        {
            float px = sx + dx * float(i) / float(steps + 1);
            float py = sy + dy * float(i) / float(steps + 1);
            if (!map->IsGridLoaded(px, py))
                map->LoadGrid(px, py);
        }
        if (!map->IsGridLoaded(tx, ty))
            map->LoadGrid(tx, ty);

        ACE_Guard<ACE_Thread_Mutex> guard(g_navLock);
        uint64 key = (uint64(map->GetId()) << 32) | uint64(map->GetInstanceId());
        uint32 now = getMSTime();
        NavEntry& e = g_navQueries[key];
        if (e.q && e.mesh != mesh)
        {
            dtFreeNavMeshQuery(e.q);
            e.q = NULL;
        }
        if (!e.q)
        {
            e.q = dtAllocNavMeshQuery();
            if (!e.q || dtStatusFailed(e.q->init(mesh, 16000)))
            {
                if (e.q)
                    dtFreeNavMeshQuery(e.q);
                g_navQueries.erase(key);
                return false;
            }
            e.mesh = mesh;
        }
        e.last = now;
        if (g_navQueries.size() > 12)
        {
            // forget the queries of battleground instances that are long gone
            for (std::map<uint64, NavEntry>::iterator it = g_navQueries.begin(); it != g_navQueries.end(); )
            {
                if (it->first != key && getMSTimeDiff(it->second.last, now) > 600000)
                {
                    if (it->second.q)
                        dtFreeNavMeshQuery(it->second.q);
                    g_navQueries.erase(it++);
                }
                else
                    ++it;
            }
        }

        dtNavMeshQuery const* q = e.q;
        dtQueryFilter filter;
        filter.setIncludeFlags(NAV_GROUND | NAV_WATER | NAV_MAGMA | NAV_SLIME);
        filter.setExcludeFlags(0);

        float start[3] = { sy, sz, sx };
        float end[3]   = { ty, tz, tx };
        float startNear[3], endNear[3];
        dtPolyRef startRef, endRef;
        if (!FindPoly(q, &filter, start, startRef, startNear) || !FindPoly(q, &filter, end, endRef, endNear))
            return false;

        static int const MAXPOLY = 4096;
        dtPolyRef polys[MAXPOLY];
        int polyCount = 0;
        dtStatus st = q->findPath(startRef, endRef, startNear, endNear, &filter, polys, &polyCount, MAXPOLY);
        if (dtStatusFailed(st) || polyCount <= 0)
            return false;
        complete = (polys[polyCount - 1] == endRef);
        float finalEnd[3] = { endNear[0], endNear[1], endNear[2] };
        if (!complete)
        {
            float cp[3];
            if (dtStatusSucceed(q->closestPointOnPoly(polys[polyCount - 1], end, cp, NULL)))
            {
                finalEnd[0] = cp[0]; finalEnd[1] = cp[1]; finalEnd[2] = cp[2];
            }
        }

        static int const MAXSTRAIGHT = 300;
        float straight[MAXSTRAIGHT * 3];
        unsigned char flags[MAXSTRAIGHT];
        dtPolyRef refs[MAXSTRAIGHT];
        int count = 0;
        st = q->findStraightPath(startNear, finalEnd, polys, polyCount, straight, flags, refs, &count, MAXSTRAIGHT, 0);
        if (dtStatusFailed(st) || count <= 0)
            return false;
        for (int i = 0; i < count; ++i)
        {
            out.push_back(straight[i * 3 + 2]);     // x
            out.push_back(straight[i * 3 + 0]);     // y
            out.push_back(straight[i * 3 + 1]);     // z
        }
        return true;
    }

    // flag stands (taken from the battleground scripts)
    Pt const WS_FLAG[2] = { { 1540.423f, 1481.325f, 351.8284f }, { 916.0226f, 1434.405f, 345.413f } };      // alliance, horde
    Pt const TP_FLAG[2] = { { 2118.210f, 191.621f, 44.052f },    { 1578.380f, 344.037f, 2.419f } };
    Pt const EY_FLAG    = { 2174.782f, 1569.054f, 1160.362f };

    uint32 const WS_CAPTURE_TRIGGER[2] = { 3646, 3647 };       // index = team of the CARRIER
    uint32 const TP_CAPTURE_TRIGGER[2] = { 5904, 5905 };
    uint32 const EY_TOWER_TRIGGER[4]   = { TR_FEL_REAVER_POINT, TR_BLOOD_ELF_POINT, TR_DRAENEI_RUINS_POINT, TR_MAGE_TOWER_POINT };   // same order as BG_EY_TriggerPositions

    uint32 const ENTRY_FLAG_STAND[2]  = { 179830, 179831 };    // alliance, horde flag (WSG / TP)
    uint32 const ENTRY_FLAG_GROUND[2] = { 179785, 179786 };
    uint32 const ENTRY_EY_STAND  = 184141;
    uint32 const ENTRY_EY_GROUND = 184142;

    uint32 const BANNER_ALLY_OCC = 180058, BANNER_ALLY_CONT = 180059, BANNER_HORDE_OCC = 180060, BANNER_HORDE_CONT = 180061;

    uint32 const SPELL_OPENING = 21651;     // what the client casts on a battleground banner

    inline float Dist3(float x1, float y1, float z1, float x2, float y2, float z2)
    {
        float dx = x1 - x2, dy = y1 - y2, dz = z1 - z2;
        return std::sqrt(dx * dx + dy * dy + dz * dz);
    }

    inline uint8 TeamIdx(uint32 team) { return team == ALLIANCE ? TEAM_ALLIANCE : TEAM_HORDE; }

    void NodePos(bool gilneas, uint32 i, float& x, float& y, float& z)
    {
        float const* p = gilneas ? GILNEAS_BG_NodePositions[i] : BG_AB_NodePositions[i];
        x = p[0]; y = p[1]; z = p[2];
    }

    bool HasSpawned(Player* me, uint32 entry, float range)
    {
        GameObject* go = me->FindNearestGameObject(entry, range);
        return go && go->isSpawned();
    }

    bool IsHealerClass(Player* p)
    {
        switch (p->getClass())
        {
            case CLASS_PRIEST: case CLASS_DRUID: case CLASS_SHAMAN: case CLASS_PALADIN:
                return p->GetMaxPower(POWER_MANA) > 0;
            default: return false;
        }
    }
}

BattleBotAI::BattleBotAI(Player* me, BotRole role, int8 specIndex)
    : PlayerBotAI(me, BOT_KIND_BATTLE, 0, role, specIndex), m_combat(me), m_pendingBg(0), m_queueTimer(0),
      m_moveTimer(0), m_leaveTimer(0), m_resQueued(false), m_resWait(0), m_restoreTimer(0), m_actTimer(0), m_target(0), m_slot(255),
      m_goalX(0), m_goalY(0), m_goalZ(0), m_routeGoalX(0), m_routeGoalY(0), m_routeGoalZ(0), m_routeTime(0), m_navIssue(0), m_lastNav(0), m_stuckX(0), m_stuckY(0), m_stuckSince(0), m_stuckLevel(0), m_standStill(false), m_clickGuid(0), m_clickStart(0), m_clickLast(0), m_noPath(0), m_sweepSince(0), m_sweepIdx(0), m_order(0), m_commander(0), m_orderTarget(0), m_orderInit(false), m_orderTower(-1), m_pipeSince(0), m_pipeTries(0), m_node(-1), m_nodeSince(0), m_nodeClicks(0), m_tower(-1), m_towerSince(0), m_stepTime(0), m_snapTimer(0), m_routeComplete(true), m_blindUntil(0), m_incLog(0), m_logEnemy(0), m_deathLogged(false), m_deathStart(0), m_stepGX(0), m_stepGY(0), m_faceTime(0), m_kiteTime(0), m_lastAct(0), m_wdX(0), m_wdY(0)
{
    for (int i = 0; i < 4; ++i) { m_ignoreGuid[i] = 0; m_ignoreUntil[i] = 0; }
}

void BattleBotAI::OnEnterWorld()
{
    PlayerBotAI::OnEnterWorld();
    LoadRotation();
}

void BattleBotAI::OnRoleChanged()
{
    LoadRotation();
}

void BattleBotAI::LoadRotation()
{
    Rotation const* rot = BotClassData::Get(m_me->getClass(), GetSpecIndex(), m_role);
    m_combat.SetRotation(rot);

    // make sure every spell of the rotation that the class may have at this level is known
    std::vector<uint32> wanted;
    if (rot)
    {
        ActionList const* lists[3] = { &rot->buffs, &rot->support, &rot->combat };
        for (int l = 0; l < 3; ++l)
            for (size_t k = 0; k < lists[l]->size(); ++k)
                wanted.push_back((*lists[l])[k].spell);
    }
    PlayerBotSetup::EnsureSpells(m_me, wanted);
}

bool BattleBotAI::IsIdle() const
{
    return !m_me->InBattleground() && !m_me->InBattlegroundQueue() && !m_me->IsBeingTeleported();
}

// ------------------------------------------------------------------------------------------------
// queue / invitation
// ------------------------------------------------------------------------------------------------

bool BattleBotAI::TryQueue()
{
    if (!m_pendingBg || m_me->InBattleground() || m_me->InBattlegroundQueue() || m_me->isInCombat() || !m_me->isAlive())
        return false;
    // a bot that is a member of a group (arena team) never queues alone
    if (m_me->GetGroup())
        return false;

    BattlegroundTypeId bgTypeId = BattlegroundTypeId(m_pendingBg);
    Battleground* bg = sBattlegroundMgr->GetBattlegroundTemplate(bgTypeId);
    if (!bg || DisableMgr::IsDisabledFor(DISABLE_TYPE_BATTLEGROUND, bgTypeId, NULL))
    {
        m_pendingBg = 0;
        return false;
    }
    PvPDifficultyEntry const* bracket = GetBattlegroundBracketByLevel(bg->GetMapId(), m_me->getLevel());
    if (!bracket || !m_me->CanJoinToBattleground(bg) || !m_me->HasFreeBattlegroundQueueId())
        return false;

    BattlegroundQueueTypeId queueType = BattlegroundMgr::BGQueueTypeId(bgTypeId, 0);
    if (m_me->GetBattlegroundQueueIndex(queueType) < PLAYER_MAX_BATTLEGROUND_QUEUES)
        return false;

    BattlegroundQueue& queue = sBattlegroundMgr->GetBattlegroundQueue(queueType);
    GroupQueueInfo* ginfo = queue.AddGroup(m_me, NULL, bgTypeId, bracket, 0, false, false, 0, 0);
    if (!ginfo)
        return false;
    uint32 slot = m_me->AddBattlegroundQueueId(queueType);
    m_me->AddBattlegroundQueueJoinTime(bgTypeId, ginfo->JoinTime);

    WorldPacket data;
    sBattlegroundMgr->BuildBattlegroundStatusPacket(&data, bg, m_me, slot, STATUS_WAIT_QUEUE, 0, ginfo->JoinTime, 0);
    m_me->GetSession()->SendPacket(&data);

    sBattlegroundMgr->ScheduleQueueUpdate(0, 0, queueType, bgTypeId, bracket->GetBracketId());
    m_pendingBg = 0;                    // queued: the manager decides what happens next
    return true;
}

// Answers the invitation exactly like the client would: CMSG_BATTLEFIELD_PORT, action = 1.
bool BattleBotAI::TryAcceptInvite()
{
    if (!m_me->InBattlegroundQueue())
        return false;

    for (uint32 slot = 0; slot < PLAYER_MAX_BATTLEGROUND_QUEUES; ++slot)
    {
        BattlegroundQueueTypeId queueType = m_me->GetBattlegroundQueueTypeId(slot);
        if (queueType == BATTLEGROUND_QUEUE_NONE || !m_me->IsInvitedForBattlegroundQueueType(queueType))
            continue;

        BattlegroundTypeId bgTypeId = BattlegroundMgr::BGTemplateId(queueType);
        WorldPacket data(CMSG_BATTLEFIELD_PORT);
        data << uint32(0);                  // time
        data << uint32(slot);
        data << uint32(bgTypeId);
        for (int i = 0; i < 8; ++i)         // empty guid mask: no guid bytes follow
            data.WriteBit(0);
        data.WriteBit(1);                   // action: enter
        data.FlushBits();
        m_me->GetSession()->HandleBattleFieldPortOpcode(data);
        return true;
    }
    return false;
}

void BattleBotAI::LeaveQueues()
{
    for (uint32 slot = 0; slot < PLAYER_MAX_BATTLEGROUND_QUEUES; ++slot)
    {
        BattlegroundQueueTypeId queueType = m_me->GetBattlegroundQueueTypeId(slot);
        if (queueType == BATTLEGROUND_QUEUE_NONE)
            continue;
        BattlegroundTypeId bgTypeId = BattlegroundMgr::BGTemplateId(queueType);
        WorldPacket data(CMSG_BATTLEFIELD_PORT);
        data << uint32(0);
        data << uint32(slot);
        data << uint32(bgTypeId);
        for (int i = 0; i < 8; ++i)
            data.WriteBit(0);
        data.WriteBit(0);                   // action: leave queue
        data.FlushBits();
        m_me->GetSession()->HandleBattleFieldPortOpcode(data);
    }
}

// ------------------------------------------------------------------------------------------------
// death
// ------------------------------------------------------------------------------------------------

namespace
{
    struct SpiritGuideCheck
    {
        Unit const* me;
        explicit SpiritGuideCheck(Unit const* u) : me(u) {}
        bool operator()(Creature* c) const
        {
            return c->IsSpiritGuide() && c->isAlive() && c->IsFriendlyTo(me);
        }
    };
}

// ------------------------------------------------------------------------------------------------
// Report file: state of every battleground / arena the bots play in (written by the first bot that sees a change)
// ------------------------------------------------------------------------------------------------
namespace
{
    std::map<uint32, int>    s_bgStatus;
    std::map<uint32, uint32> s_bgSummary;

    char const* ClassName(uint8 c)
    {
        static char const* const n[12] = { "?", "Warrior", "Paladin", "Hunter", "Rogue", "Priest", "DK", "Shaman", "Mage", "Warlock", "?", "Druid" };
        return c < 12 ? n[c] : "?";
    }

    void LogBattleground(Battleground* bg)
    {
        if (!BotLog::On(1))
            return;
        uint32 id = bg->GetInstanceID();
        int st = int(bg->GetStatus());
        uint32 pc[2] = { 0, 0 }, botc[2] = { 0, 0 }, deadc[2] = { 0, 0 };
        Battleground::BattlegroundPlayerMap const& pl = bg->GetPlayers();
        for (Battleground::BattlegroundPlayerMap::const_iterator it = pl.begin(); it != pl.end(); ++it)
        {
            int ti = it->second.Team == ALLIANCE ? 0 : 1;
            ++pc[ti];
            Player* p = ObjectAccessor::FindPlayer(it->first);
            if (p && p->GetSession() && p->GetSession()->IsBot())
                ++botc[ti];
            if (p && !p->isAlive())
                ++deadc[ti];
        }
        std::map<uint32, int>::iterator si = s_bgStatus.find(id);
        if (si == s_bgStatus.end() || si->second != st)
        {
            BotLog::Write(1, "MATCH", "%s #%u (%s%s%u) status %d -> %d | Alliance %u (%u bots) Horde %u (%u bots) | map %u",
                bg->GetName(), id, bg->isArena() ? "arena " : "bg ", bg->isRated() ? "RATED " : "", uint32(bg->GetArenaType()),
                si == s_bgStatus.end() ? -1 : si->second, st, pc[0], botc[0], pc[1], botc[1], bg->GetMapId());
            if (st == STATUS_WAIT_LEAVE)
            {
                uint32 w = bg->GetWinner();
                char ts[200] = "";
                if (bg->isArena())
                {
                    for (int i = 0; i < 2; ++i)
                    {
                        ArenaTeam* at = sArenaTeamMgr->GetArenaTeamById(bg->GetArenaTeamIdByIndex(i));
                        char one[100];
                        snprintf(one, sizeof(one), "[%s: \"%s\" rating now %u] ", i == 0 ? "Alliance side" : "Horde side", at ? at->GetName().c_str() : "-", at ? uint32(at->GetRating()) : 0u);
                        strncat(ts, one, sizeof(ts) - strlen(ts) - 1);
                    }
                }
                else
                    snprintf(ts, sizeof(ts), "score Alliance %u : Horde %u", bg->GetTeamScore(TEAM_ALLIANCE), bg->GetTeamScore(TEAM_HORDE));
                BotLog::Write(1, "MATCH", "%s #%u ENDED after %u s: winner %s (raw %u). %s", bg->GetName(), id, bg->GetElapsedTime() / 1000,
                    w == 1 ? "ALLIANCE" : (w == 0 ? "HORDE" : "nobody"), w, ts);
            }
            s_bgStatus[id] = st;
        }
        if (st == int(STATUS_IN_PROGRESS))
        {
            uint32 now = getMSTime();
            uint32& last = s_bgSummary[id];
            if (!last || now - last >= 30000)
            {
                last = now ? now : 1;
                std::string extra;
                if (!bg->isArena() && (bg->GetTypeID(true) == BATTLEGROUND_WS || bg->GetTypeID(true) == BATTLEGROUND_TP))
                {
                    for (int t = 0; t < 2; ++t)
                        if (uint64 g = bg->GetFlagPickerGUID(t))
                        {
                            Player* fp = ObjectAccessor::FindPlayer(g);
                            extra += std::string(t == TEAM_ALLIANCE ? " Alliance flag held by " : " Horde flag held by ") + (fp ? fp->GetName() : std::string("?"));
                        }
                }
                char sc[120];
                if (bg->isArena())
                    snprintf(sc, sizeof(sc), "alive Alliance %u Horde %u", bg->GetAlivePlayersCountByTeam(ALLIANCE), bg->GetAlivePlayersCountByTeam(HORDE));
                else
                    snprintf(sc, sizeof(sc), "score A %u : H %u, dead A %u H %u", bg->GetTeamScore(TEAM_ALLIANCE), bg->GetTeamScore(TEAM_HORDE), deadc[0], deadc[1]);
                BotLog::Write(1, "MATCH", "%s #%u running %u s: %s |%s", bg->GetName(), id, bg->GetElapsedTime() / 1000, sc, extra.c_str());
            }
        }
    }
}

bool BattleBotAI::HandleDeath(uint32 diff)
{
    if (!m_deathLogged)
    {
        m_deathLogged = true;
        m_deathStart = getMSTime();
        Battleground* dbg = m_me->GetBattleground();
        BotLog::Write(1, "DEATH", "%s (%s %s) died at %.0f %.0f %.0f map %u (%s)", m_me->GetName().c_str(), ClassName(m_me->getClass()), m_role == BOT_ROLE_HEALER ? "healer" : "dps/tank",
            m_me->GetPositionX(), m_me->GetPositionY(), m_me->GetPositionZ(), m_me->GetMapId(), dbg ? (dbg->isArena() ? "arena: stays dead" : "bg: release + guide queue") : "outside");
    }
    m_route.clear();                // the walk starts again from the graveyard
    m_stuckLevel = 0;
    m_lastNav = 0;
    Battleground* bg = m_me->GetBattleground();
    if (bg && bg->GetStatus() == STATUS_WAIT_LEAVE)
    {
        m_leaveTimer += diff;
        if (m_leaveTimer >= 4000)
        {
            m_leaveTimer = 0;
            m_me->LeaveBattleground();
        }
        return true;
    }
    if (bg && bg->isArena())
        return true;                        // dead is dead in an arena: no spirit healer, no resurrection

    if (bg)
    {
        // Like a real player: lie for a few seconds, release the spirit, then wait at the graveyard in the spirit guide's queue.
        // The battleground resurrects the whole queue in one wave (Battleground::Update), nothing happens on the spot.
        m_deadTimer += diff;
        bool ghost = m_me->HasFlag(PLAYER_FLAGS, PLAYER_FLAGS_GHOST);
        if (!ghost)
        {
            m_resQueued = false;
            m_resWait = 0;
            if (int64(m_deadTimer) >= 4000 + 1000 * (m_slot % 5) && (m_me->getDeathState() == CORPSE || m_me->getDeathState() == DEAD))
            {
                m_me->BuildPlayerRepop();
                m_me->RepopAtGraveyard();
                BotLog::Write(2, "DEATH", "%s released the spirit after %u s", m_me->GetName().c_str(), (getMSTime() - m_deathStart) / 1000);
            }
            return true;
        }
        if (m_me->IsBeingTeleported())
            return true;
        m_resWait += diff;
        if (!m_resQueued && m_resWait >= 1500)
        {
            std::list<Creature*> guides;
            SpiritGuideCheck check(m_me);
            Trinity::CreatureListSearcher<SpiritGuideCheck> searcher(m_me, guides, check);
            m_me->VisitNearbyObject(60.0f, searcher);
            Creature* best = NULL;
            float bestD = 1000.0f;
            for (std::list<Creature*>::iterator it = guides.begin(); it != guides.end(); ++it)
            {
                float d = m_me->GetDistance(*it);
                if (d < bestD)
                {
                    bestD = d;
                    best = *it;
                }
            }
            if (best)
            {
                bg->AddPlayerToResurrectQueue(best->GetGUID(), m_me->GetGUID());
                m_resQueued = true;
                BotLog::Write(2, "DEATH", "%s waits in the queue of spirit guide %u (%.0f yd)", m_me->GetName().c_str(), best->GetEntry(), bestD);
            }
        }
        // safety net: no guide found or the wave never came
        if (m_resWait >= 90000)
        {
            BotLog::Write(1, "DEATH", "%s: no resurrection wave for 90 s, resurrected by the safety net", m_me->GetName().c_str());
            bg->RemovePlayerFromResurrectQueue(m_me->GetGUID());
            m_me->ResurrectPlayer(1.0f);
            m_me->SpawnCorpseBones();
            m_resQueued = false;
            m_resWait = 0;
        }
        return true;
    }
    return PlayerBotAI::HandleDeath(diff);
}

// ------------------------------------------------------------------------------------------------
// helpers
// ------------------------------------------------------------------------------------------------

Player* BattleBotAI::FindPlayer(uint64 guid) const
{
    if (!guid)
        return NULL;
    Player* p = ObjectAccessor::FindPlayer(guid);
    if (!p || !p->IsInWorld() || !p->isAlive() || p->GetMap() != m_me->GetMap())
        return NULL;
    return p;
}

// Picks the enemy that is worth the most: flag carriers, healers and hurt players first, then the nearest one.
Player* BattleBotAI::FindEnemy(Battleground* bg, float range, bool arena) const
{
    Player* best = NULL;
    float bestScore = 1000000.0f;
    Battleground::BattlegroundPlayerMap const& players = bg->GetPlayers();
    for (Battleground::BattlegroundPlayerMap::const_iterator itr = players.begin(); itr != players.end(); ++itr)
    {
        if (itr->second.Team == m_me->GetBGTeam())
            continue;
        Player* p = ObjectAccessor::FindPlayer(itr->first);
        if (!p || !p->IsInWorld() || !p->isAlive() || p->GetMap() != m_me->GetMap())
            continue;
        if (!m_me->IsValidAttackTarget(p) || !m_me->canSeeOrDetect(p))
            continue;
        float d = m_me->GetDistance(p);
        if (d > range || IsIgnored(p->GetGUID()))
            continue;
        float score = d;
        if (d > 3.0f && !m_me->IsWithinLOSInMap(p))
            score += 30.0f;                 // behind a wall: only when nothing else is around
        float hp = p->GetHealthPct();
        if (hp < 35.0f)
            score -= arena ? 40.0f : 15.0f;
        else if (hp < 60.0f)
            score -= arena ? 15.0f : 5.0f;
        if (IsHealerClass(p))
            score -= arena ? 35.0f : 12.0f;
        if (p->GetGUID() == m_target)
            score -= 12.0f;                 // stick to the current target
        if (score < bestScore)
        {
            bestScore = score;
            best = p;
        }
    }
    return best;
}

void BattleBotAI::MoveToLegacy(float x, float y, float z)
{
    // The path finder only knows a tile when its grid is loaded: without this a far destination makes the core fall back to a
    // straight line, which leads right through walls and closed gates. Load the destination first.
    if (Map* map = m_me->GetMap())
        if (!map->IsGridLoaded(x, y))
            map->LoadGrid(x, y);

    PathGenerator path(m_me);
    path.CalculatePath(x, y, z, false);
    uint32 type = uint32(path.GetPathType());
    if (type & PATHFIND_NOT_USING_PATH)
    {
        static std::set<uint32> warned;
        uint32 mapId = m_me->GetMapId();
        if (warned.insert(mapId).second)
            BOTLOG_ERROR("PlayerBots: no mmaps (navigation mesh) for map %u: bots walk in a straight line there and pass through walls and gates. Copy the mmaps of this map to the server.", mapId);
    }
    else if (type & PATHFIND_NOPATH)
    {
        ++m_noPath;
        if (m_me->isMoving())
            m_me->StopMoving();
        return;
    }
    m_noPath = 0;
    {
        std::vector<G3D::Vector3> const& pp = path.GetPath();
        if (pp.size() >= 2)
            WalkGround(pp, 0.0f);                   // every point on the floor (the core's own spline cuts through the air)
        else
            m_me->GetMotionMaster()->MovePoint(1, x, y, z);
    }
}

// The bot does not get closer to the goal: look around. 1. try another way (new route + a step to the side), 2. jump,
// 3. a short hop along the route (a closed door / an invisible wall / a bad spot of the mesh).
void BattleBotAI::OnStuck(float gx, float gy, float gz)
{
    static uint32 logged = 0;
    ++m_stuckLevel;
    m_route.clear();
    float px = m_me->GetPositionX(), py = m_me->GetPositionY(), pz = m_me->GetPositionZ();
    if (logged < 30)
    {
        ++logged;
        BOTLOG_INFO("PlayerBots: %s is stuck on map %u at (%.0f %.0f %.0f), goal (%.0f %.0f %.0f), step %u",
            m_me->GetName().c_str(), m_me->GetMapId(), px, py, pz, gx, gy, gz, m_stuckLevel);
    }
    if (m_me->isMoving())
        m_me->StopMoving();

    float dx = gx - px, dy = gy - py;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1.0f) len = 1.0f;
    dx /= len; dy /= len;

    if (m_stuckLevel == 1)
    {
        float ang = frand(0.0f, 6.2831f);
        std::vector<G3D::Vector3> one;
        one.push_back(G3D::Vector3(px + std::cos(ang) * 7.0f, py + std::sin(ang) * 7.0f, pz));
        WalkGround(one, 0.0f);
    }
    else if (m_stuckLevel == 2)
    {
        m_me->GetMotionMaster()->MoveJump(px + dx * 6.0f, py + dy * 6.0f, pz + 0.5f, 14.0f, 7.0f);
    }
    else
    {
        // walk a few yards along a fresh route (or towards the goal), with a jump: never teleport (a teleport puts the bot
        // below the ground on some maps)
        std::vector<float> r;
        bool complete = false;
        float hx = px + dx * 10.0f, hy = py + dy * 10.0f, hz = pz;
        if (Map* map = m_me->GetMap())
            if (BuildRoute(map, px, py, pz, gx, gy, gz, r, complete) && r.size() >= 6)
            {
                hx = r[3]; hy = r[4]; hz = r[5];
                float ddx = hx - px, ddy = hy - py;
                float dl = std::sqrt(ddx * ddx + ddy * ddy);
                if (dl > 12.0f)
                {
                    hx = px + ddx / dl * 12.0f; hy = py + ddy / dl * 12.0f;
                    hz = pz + (hz - pz) * 12.0f / dl;
                }
            }
        std::vector<G3D::Vector3> one;
        one.push_back(G3D::Vector3(hx, hy, hz));
        WalkGround(one, 0.0f);
        m_stuckLevel = 0;
    }
    m_stuckSince = m_now;
    m_stuckX = m_me->GetPositionX();
    m_stuckY = m_me->GetPositionY();
    m_navIssue = m_now;
}

void BattleBotAI::MoveTo(float x, float y, float z, float stop)
{
    float px = m_me->GetPositionX(), py = m_me->GetPositionY(), pz = m_me->GetPositionZ();
    float d = Dist3(px, py, pz, x, y, z);
    if (d <= stop)
    {
        if (m_me->isMoving())
            m_me->StopMoving();
        m_route.clear();
        m_stuckLevel = 0;
        m_lastNav = 0;
        return;
    }
    bool goalChanged = std::fabs(x - m_goalX) > 3.0f || std::fabs(y - m_goalY) > 3.0f || std::fabs(z - m_goalZ) > 8.0f;
    m_goalX = x; m_goalY = y; m_goalZ = z;

    // ---- stuck detection (only for a bot that really is on its way: consecutive calls, not casting, not rooted) ----
    if (!m_lastNav || m_now - m_lastNav > 2500)
    {
        m_stuckX = px; m_stuckY = py; m_stuckSince = m_now;
    }
    m_lastNav = m_now;
    if (m_now - m_stuckSince >= 3000)
    {
        float mx = px - m_stuckX, my = py - m_stuckY;
        float moved = std::sqrt(mx * mx + my * my);
        m_stuckX = px; m_stuckY = py; m_stuckSince = m_now;
        bool disabled = m_me->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING | UNIT_STATE_CASTING | UNIT_STATE_JUMPING);
        if (moved < 1.5f && !disabled && !m_me->IsNonMeleeSpellCasted(false))
        {
            OnStuck(x, y, z);
            return;
        }
        if (moved > 8.0f)
            m_stuckLevel = 0;
    }

    // ---- (re)compute the route ----
    bool routeGoalMoved = std::fabs(x - m_routeGoalX) > 6.0f || std::fabs(y - m_routeGoalY) > 6.0f || std::fabs(z - m_routeGoalZ) > 12.0f;
    if (m_route.empty() || routeGoalMoved || m_now - m_routeTime > 20000)
    {
        bool complete = false;
        bool ok = false;
        if (Map* map = m_me->GetMap())
            ok = BuildRoute(map, px, py, pz, x, y, z, m_route, complete);
        if (!ok || m_route.size() < 6)
        {
            m_route.clear();
            // no navigation mesh / no polygon at the start or the goal: the plain path finder does what it can
            if (!m_me->isMoving() || goalChanged || m_now - m_navIssue > 3000)
            {
                m_navIssue = m_now;
                MoveToLegacy(x, y, z);
            }
            return;
        }
        m_routeGoalX = x; m_routeGoalY = y; m_routeGoalZ = z;
        m_routeTime = m_now;
        m_navIssue = 0;                             // order a hop at once
        m_noPath = complete ? 0 : m_noPath + 1;
        m_routeComplete = complete;
        if (!complete && BotLog::On(1) && (!m_incLog || m_now - m_incLog > 30000))
        {
            m_incLog = m_now ? m_now : 1;
            size_t ln = m_route.size() / 3;
            BotLog::Write(1, "NAV  ", "%s: navigation mesh has NO complete way (map %u): from (%.0f %.0f %.0f) to goal (%.0f %.0f %.0f), the mesh route ends at (%.0f %.0f %.0f) after %u corners -> missing / broken mmap tile?",
                m_me->GetName().c_str(), m_me->GetMapId(), px, py, pz, x, y, z, m_route[(ln - 1) * 3], m_route[(ln - 1) * 3 + 1], m_route[(ln - 1) * 3 + 2], uint32(ln));
        }
    }

    if (m_me->isMoving() && m_navIssue && m_now - m_navIssue < 2500 && !goalChanged)
        return;

    // ---- the next hop: the next corner of the route (at most 60 yards away) ----
    // The corners lie on the navigation mesh and the lines between them inside the walkable corridor, so the bot walks
    // them straight, without asking the path finder again (a second, different path finder made the bots dance in front of walls).
    size_t n = m_route.size() / 3;
    size_t idx = 1;
    {
        float bestD = 1e9f;
        for (size_t k = 1; k < n; ++k)
        {
            float ax = m_route[(k - 1) * 3], ay = m_route[(k - 1) * 3 + 1];
            float bx = m_route[k * 3], by = m_route[k * 3 + 1];
            float sx = bx - ax, sy = by - ay;
            float sl2 = sx * sx + sy * sy;
            float t = sl2 > 0.01f ? ((px - ax) * sx + (py - ay) * sy) / sl2 : 1.0f;
            if (t < 0.0f) t = 0.0f;
            if (t > 1.0f) t = 1.0f;
            float qx = ax + sx * t - px, qy = ay + sy * t - py;
            float dd = qx * qx + qy * qy;
            if (dd < bestD)
            {
                bestD = dd;
                idx = k;
            }
        }
    }
    // a corner we already stand at is passed
    while (idx + 1 < n)
    {
        float cx = m_route[idx * 3] - px, cy = m_route[idx * 3 + 1] - py;
        if (cx * cx + cy * cy > 2.5f * 2.5f)
            break;
        ++idx;
    }
    float hx = m_route[idx * 3], hy = m_route[idx * 3 + 1], hz = m_route[idx * 3 + 2];
    float hdx = hx - px, hdy = hy - py;
    float hlen = std::sqrt(hdx * hdx + hdy * hdy);
    if (idx + 1 >= n && hlen < 2.5f)
    {
        if (!m_routeComplete && d > 25.0f)
        {
            // dead end of the navigation mesh far from the goal (a hole in the mmaps): do not stand there for ever,
            // walk straight towards the goal along the ground in short hops; walls are handled by the stuck logic
            float gl = std::sqrt((x - px) * (x - px) + (y - py) * (y - py));
            if (gl > 1.0f && (!m_me->isMoving() || m_now - m_navIssue > 1500))
            {
                float hop = gl < 24.0f ? gl : 24.0f;
                std::vector<G3D::Vector3> one;
                one.push_back(G3D::Vector3(px + (x - px) / gl * hop, py + (y - py) / gl * hop, pz + (z - pz) * hop / gl));
                m_navIssue = m_now;
                WalkGround(one, 0.0f);
            }
            // the mesh is asked again after a while (the bot may stand on a connected part now)
            m_routeTime = m_now > 17000 ? m_now - 17000 : 0;
            return;
        }
        // at the end of the route: the goal itself may be off the mesh (a pedestal, behind a wall); do not push against it
        if (m_me->isMoving())
            m_me->StopMoving();
        m_navIssue = m_now;
        return;
    }
    // The hop is walked as one spline of closely spaced points, every point on the ground of the map (the bot would otherwise cut
    // straight lines through the air over slopes and through the terrain in dips).
    {
        std::vector<G3D::Vector3> pts;
        pts.push_back(G3D::Vector3(px, py, pz));        // replaced by the real position when the spline starts
        float remaining = 36.0f;
        float cx = px, cy = py, cz = pz;
        for (size_t k = idx; k < n && remaining > 0.5f; ++k)
        {
            float tx = m_route[k * 3], ty = m_route[k * 3 + 1], tz = m_route[k * 3 + 2];
            float sdx = tx - cx, sdy = ty - cy;
            float seg = std::sqrt(sdx * sdx + sdy * sdy);
            if (seg < 0.3f)
                continue;
            uint32 steps = uint32(std::ceil(seg / 2.5f));
            if (steps < 1)
                steps = 1;
            for (uint32 s = 1; s <= steps && remaining > 0.0f; ++s)
            {
                float t = float(s) / float(steps);
                float qx = cx + sdx * t, qy = cy + sdy * t, qz = cz + (tz - cz) * t;
                pts.push_back(G3D::Vector3(qx, qy, GroundZ(qx, qy, qz, 3.0f)));
                remaining -= seg / float(steps);
            }
            cx = tx; cy = ty; cz = tz;
        }
        m_navIssue = m_now;
        if (pts.size() < 2)
        {
            m_me->GetMotionMaster()->MovePoint(1, hx, hy, GroundZ(hx, hy, hz), false);
            return;
        }
        m_me->GetMotionMaster()->Clear();
        Movement::MoveSplineInit init(m_me);
        init.MovebyPath(pts);
        init.SetWalk(false);
        init.Launch();
    }
}

void BattleBotAI::MoveToEnemyBase(Battleground* bg)
{
    uint32 enemyTeam = (m_me->GetBGTeam() == ALLIANCE) ? HORDE : ALLIANCE;
    float x, y, z, o;
    bg->GetTeamStartLoc(enemyTeam, x, y, z, o);
    uint8 s = m_slot == 255 ? 0 : m_slot;
    // arrived: do not stand there, patrol around the enemy base and hunt everything that is hostile
    if (Dist3(m_me->GetPositionX(), m_me->GetPositionY(), m_me->GetPositionZ(), x, y, z) < 40.0f)
    {
        if (!m_sweepSince || m_now - m_sweepSince > 15000)
        {
            m_sweepSince = m_now ? m_now : 1;
            ++m_sweepIdx;
        }
        float ang = float(m_sweepIdx) * 1.3f + float(s) * 0.7f;
        float rad = 20.0f + float((m_sweepIdx + s) % 4) * 15.0f;
        x += std::cos(ang) * rad;
        y += std::sin(ang) * rad;
        MoveTo(x, y, z, 5.0f);
        return;
    }
    // spread the bots a little so they do not walk in a single line
    x += float(int(s % 5) - 2) * 4.0f;
    y += float(int(s / 5) - 1) * 4.0f;
    MoveTo(x, y, z, 6.0f);
}

// Hostile non-player units (battleground guards, generals, creatures of the enemy base)
Unit* BattleBotAI::FindNpcEnemy(float range) const
{
    Unit* target = NULL;
    Trinity::NearestAttackableUnitInObjectRangeCheck check(m_me, m_me, range);
    Trinity::UnitLastSearcher<Trinity::NearestAttackableUnitInObjectRangeCheck> searcher(m_me, target, check);
    m_me->VisitNearbyObject(range, searcher);
    if (target && (target->GetTypeId() != TYPEID_UNIT || target->GetCreatureType() == CREATURE_TYPE_CRITTER || !m_me->canSeeOrDetect(target)))
        return NULL;
    return target;
}

// Alterac Valley: the battle is won by killing the enemy general. Attackers march to his room (the path finder handles the
// long walk in several legs, killing every guard on the way); defenders hold the own general's room.
void BattleBotAI::ObjectiveBoss(Battleground* /*bg*/, Goal& goal)
{
    bool ally = m_me->GetBGTeam() == ALLIANCE;
    float enemyBoss[3] = { ally ? -1370.9f : 722.43f, ally ? -219.793f : -10.9982f, ally ? 98.4258f : 50.7046f };
    float ownBoss[3]   = { ally ? 722.43f : -1370.9f,  ally ? -10.9982f : -219.793f, ally ? 50.7046f : 98.4258f };
    uint8 s = (m_slot == 255) ? 0 : m_slot;
    if (Duty() == 2)
    {
        float ang = float(s) * 1.9f;
        goal.valid = true; goal.x = ownBoss[0] + std::cos(ang) * 14.0f; goal.y = ownBoss[1] + std::sin(ang) * 14.0f; goal.z = ownBoss[2]; goal.stop = 8.0f;
        return;
    }
    goal.valid = true; goal.x = enemyBoss[0]; goal.y = enemyBoss[1]; goal.z = enemyBoss[2]; goal.stop = 10.0f;
}

void BattleBotAI::FightMovement(Unit* enemy, Rotation const* rot)
{
    if (m_me->GetVictim() != enemy)
        m_me->Attack(enemy, rot->melee);
    m_me->SetTarget(enemy->GetGUID());

    if (rot->melee)
    {
        if (!m_me->IsWithinMeleeRange(enemy))
            m_me->GetMotionMaster()->MoveChase(enemy, 0.0f);
    }
    else
    {
        float want = std::min(rot->idealRange, 25.0f);
        if (m_me->GetDistance(enemy) > want + 3.0f || !m_me->IsWithinLOSInMap(enemy))
            m_me->GetMotionMaster()->MoveChase(enemy, want);
        else if (m_me->isMoving())
        {
            m_me->StopMoving();
            m_me->SetInFront(enemy);
        }
    }
}

// ------------------------------------------------------------------------------------------------
// The brain of a single bot: movement the way a player walks (feet on the ground, own decisions), no pet chase generator.
// Nothing here touches another bot: every bot decides from what it sees itself.
// ------------------------------------------------------------------------------------------------

bool BattleBotAI::IsIgnored(uint64 guid) const
{
    for (int i = 0; i < 4; ++i)
        if (m_ignoreGuid[i] == guid && m_ignoreUntil[i] > m_now)
            return true;
    return false;
}

void BattleBotAI::AddIgnore(uint64 guid, uint32 ms)
{
    int slot = 0;
    for (int i = 0; i < 4; ++i)
    {
        if (m_ignoreGuid[i] == guid) { slot = i; break; }
        if (m_ignoreUntil[i] < m_ignoreUntil[slot])
            slot = i;
    }
    m_ignoreGuid[slot] = guid;
    m_ignoreUntil[slot] = m_now + ms;
}

bool BattleBotAI::HasBehindSpell(Rotation const* rot) const
{
    if (!rot || !rot->melee)
        return false;
    for (size_t i = 0; i < rot->combat.size(); ++i)
        if ((rot->combat[i].flags & AF_BEHIND) && m_me->HasSpell(rot->combat[i].spell))
            return true;
    return false;
}

// Straight walk over the ground: a spline of points every 2.5 yards, each on the floor. Ends 'stop' yards before the target point.
void BattleBotAI::StepTo(float x, float y, float z, float stop)
{
    float px = m_me->GetPositionX(), py = m_me->GetPositionY(), pz = m_me->GetPositionZ();
    float dx = x - px, dy = y - py;
    float d = std::sqrt(dx * dx + dy * dy);
    if (d <= stop || d < 0.4f)
    {
        if (m_me->isMoving())
            m_me->StopMoving();
        return;
    }
    // same goal and still walking: let the spline run
    if (m_me->isMoving() && m_now - m_stepTime < 900 && std::fabs(x - m_stepGX) < 2.0f && std::fabs(y - m_stepGY) < 2.0f)
        return;
    if (m_now - m_stepTime < 250)
        return;
    Map* map = m_me->GetMap();
    if (!map)
        return;
    if (!map->isInLineOfSight(px, py, pz + 1.8f, x, y, z + 1.8f, m_me->GetPhaseMask()))
    {
        MoveTo(x, y, z, stop);                      // a wall in between: the routed walk
        return;
    }
    m_stepTime = m_now;
    m_stepGX = x; m_stepGY = y;
    float run = d - stop;
    if (run > 16.0f)
        run = 16.0f;
    uint32 steps = uint32(std::ceil(run / 2.5f));
    if (steps < 1)
        steps = 1;
    std::vector<G3D::Vector3> pts;
    pts.push_back(G3D::Vector3(px, py, pz));
    float cz = pz;
    for (uint32 s = 1; s <= steps; ++s)
    {
        float t = (run * float(s) / float(steps)) / d;
        float qx = px + dx * t, qy = py + dy * t;
        cz = GroundZ(qx, qy, cz, 3.0f);
        pts.push_back(G3D::Vector3(qx, qy, cz));
    }
    m_me->GetMotionMaster()->Clear();
    Movement::MoveSplineInit init(m_me);
    init.MovebyPath(pts);
    init.SetWalk(false);
    init.Launch();
}

void BattleBotAI::Approach(float x, float y, float z, float stop)
{
    float d = m_me->GetDistance(x, y, z);
    if (d <= 16.0f && std::fabs(z - m_me->GetPositionZ()) < 6.0f)
        StepTo(x, y, z, stop);
    else
        MoveTo(x, y, z, stop);
}

// Positioning of a fighter. Melee: walk up to the target, around to its back when a spell needs it, face it. Ranged: keep the
// ideal range with line of sight, step away from melee attackers, stand still to cast.
void BattleBotAI::CombatMove(Unit* enemy, Rotation const* rot)
{
    if (m_me->GetVictim() != enemy)
        m_me->Attack(enemy, rot->melee);
    m_me->SetTarget(enemy->GetGUID());

    bool disabled = m_me->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING);
    if (disabled || m_me->IsNonMeleeSpellCasted(false))
        return;                                     // walking would break the cast / is not possible anyway

    float ex = enemy->GetPositionX(), ey = enemy->GetPositionY(), ez = enemy->GetPositionZ();
    float dist = m_me->GetDistance(enemy);

    if (rot->melee)
    {
        bool inRange = m_me->IsWithinMeleeRange(enemy);
        bool wantBehind = HasBehindSpell(rot) && enemy->GetTypeId() == TYPEID_PLAYER && enemy->GetVictim() != m_me && dist < 14.0f;
        if (wantBehind && enemy->HasInArc(M_PI, m_me))
        {
            // in front of the target: go around to its back
            float a = enemy->GetOrientation() + float(M_PI);
            float bx = ex + std::cos(a) * 2.0f, by = ey + std::sin(a) * 2.0f;
            StepTo(bx, by, ez, 0.8f);
            return;
        }
        if (!inRange)
        {
            Approach(ex, ey, ez, 1.5f);             // walk up to the target (stop inside the reach)
            return;
        }
        if (m_me->isMoving() && m_now - m_stepTime > 400)
            m_me->StopMoving();
        if (m_now - m_faceTime > 700 && !m_me->HasInArc(float(M_PI) * 0.5f, enemy))
        {
            m_faceTime = m_now;
            m_me->SetFacingToObject(enemy);
        }
        return;
    }

    // ranged
    float want = std::min(rot->idealRange > 5.0f ? rot->idealRange : 25.0f, 28.0f);
    bool los = m_me->IsWithinLOSInMap(enemy);
    if (dist < 6.0f && m_now - m_kiteTime > 1800 && enemy->GetTypeId() == TYPEID_PLAYER && enemy->GetVictim() == m_me)
    {
        // a melee class on top of us: back off to casting range (a real player does not stand and trade blows)
        m_kiteTime = m_now;
        float ang = enemy->GetAngle(m_me);
        float bx = m_me->GetPositionX() + std::cos(ang) * 9.0f, by = m_me->GetPositionY() + std::sin(ang) * 9.0f;
        Map* map = m_me->GetMap();
        if (map && map->isInLineOfSight(m_me->GetPositionX(), m_me->GetPositionY(), m_me->GetPositionZ() + 1.8f, bx, by, m_me->GetPositionZ() + 1.8f, m_me->GetPhaseMask()))
        {
            StepTo(bx, by, m_me->GetPositionZ(), 0.5f);
            return;
        }
    }
    if (dist > want + 2.0f || !los)
    {
        Approach(ex, ey, ez, los ? std::max(want - 3.0f, 4.0f) : 5.0f);
        return;
    }
    if (m_me->isMoving() && m_now - m_stepTime > 400)
        m_me->StopMoving();
    if (m_now - m_faceTime > 700 && !m_me->HasInArc(float(M_PI) * 0.5f, enemy))
    {
        m_faceTime = m_now;
        m_me->SetFacingToObject(enemy);
    }
}

// Healer: heal first (lowest ally), walk into range / line of sight of the hurt ally, then fight from where it stands,
// never chase an enemy. Returns true when the tick is used up.
bool BattleBotAI::HealerAct(BotCombatContext& ctx, Rotation const* rot, Unit* enemy, bool& acted)
{
    acted = false;
    if (m_me->IsNonMeleeSpellCasted(false))
    {
        m_lastAct = m_now;
        return true;
    }
    bool disabled = m_me->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING);

    // the most hurt ally
    Unit* hurt = NULL;
    float low = 92.0f;
    for (size_t i = 0; i < ctx.allies.size(); ++i)
    {
        float hp = ctx.allies[i]->GetHealthPct();
        if (hp < low) { low = hp; hurt = ctx.allies[i]; }
    }

    // 1. heal / dispel / defensives
    if (m_combat.RunList(rot->support, ctx, false))
    {
        m_lastAct = m_now;
        acted = true;
        return true;
    }

    // 2. get to the hurt ally
    if (hurt && hurt != m_me && !disabled)
    {
        float d = m_me->GetDistance(hurt);
        bool los = m_me->IsWithinLOSInMap(hurt);
        if (d > 30.0f || !los)
        {
            Approach(hurt->GetPositionX(), hurt->GetPositionY(), hurt->GetPositionZ(), los ? 18.0f : 5.0f);
            return true;
        }
    }

    // 3. nobody to heal: damage from where we stand (never chase), but keep out of melee reach
    if (enemy)
    {
        float d = m_me->GetDistance(enemy);
        if (d <= 32.0f && m_me->IsWithinLOSInMap(enemy))
        {
            if (m_me->GetVictim() != enemy)
                m_me->Attack(enemy, false);
            m_me->SetTarget(enemy->GetGUID());
            if (d < 6.0f && !disabled && m_now - m_kiteTime > 1800)
            {
                m_kiteTime = m_now;
                Unit* buddy = NULL;
                float bd = 1000.0f;
                for (size_t i = 1; i < ctx.allies.size(); ++i)
                {
                    float dd = m_me->GetDistance(ctx.allies[i]);
                    if (dd < bd) { bd = dd; buddy = ctx.allies[i]; }
                }
                if (buddy && bd > 5.0f)
                    Approach(buddy->GetPositionX(), buddy->GetPositionY(), buddy->GetPositionZ(), 3.0f);
                else
                {
                    float ang = enemy->GetAngle(m_me);
                    StepTo(m_me->GetPositionX() + std::cos(ang) * 9.0f, m_me->GetPositionY() + std::sin(ang) * 9.0f, m_me->GetPositionZ(), 0.5f);
                }
                return true;
            }
            if (m_me->isMoving() && m_now - m_stepTime > 400)
                m_me->StopMoving();
            ctx.moving = m_me->isMoving();
            if (m_combat.RunList(rot->combat, ctx, false))
            {
                m_lastAct = m_now;
                acted = true;
            }
            if (m_combat.RunList(rot->buffs, ctx, true))
                m_lastAct = m_now;
            return true;
        }
    }
    return false;
}

// Idle / stuck watchdog: a bot that has neither cast, swung nor walked for a while drops its target (it could not reach or
// hit it) and re-plans its way.
void BattleBotAI::Watchdog(Unit* enemy, Goal const& goal, bool hold)
{
    float px = m_me->GetPositionX(), py = m_me->GetPositionY();
    float mx = px - m_wdX, my = py - m_wdY;
    if (!m_lastAct || mx * mx + my * my > 2.25f)
    {
        m_wdX = px; m_wdY = py;
        m_lastAct = m_now;
        return;
    }
    if (m_me->IsNonMeleeSpellCasted(false) || hold || m_standStill || m_me->IsMounted() ||
        m_me->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING | UNIT_STATE_CASTING))
    {
        m_lastAct = m_now;
        return;
    }
    if (enemy && m_me->GetVictim() == enemy && m_me->IsWithinMeleeRange(enemy) && m_me->HasUnitState(UNIT_STATE_MELEE_ATTACKING))
    {
        m_lastAct = m_now;
        return;
    }
    if (m_now - m_lastAct < 6000)
        return;
    m_lastAct = m_now;
    m_route.clear();
    m_navIssue = 0;
    if (enemy)
    {
        BotLog::Write(1, "WATCH", "%s idle 6 s against %s (%.0f yd, los %u, moving %u): target ignored for 12 s", m_me->GetName().c_str(), enemy->GetName().c_str(), m_me->GetDistance(enemy), uint32(m_me->IsWithinLOSInMap(enemy)), uint32(m_me->isMoving()));
        AddIgnore(enemy->GetGUID(), 12000);
        m_me->AttackStop();
        m_target = 0;
    }
    else if (goal.valid && m_me->GetDistance(goal.x, goal.y, goal.z) > goal.stop + 4.0f)
    {
        ++m_stuckLevel;
        BotLog::Write(1, "WATCH", "%s idle 6 s far from its goal (%.0f yd): re-planning the way, stuck level %u", m_me->GetName().c_str(), m_me->GetDistance(goal.x, goal.y, goal.z), m_stuckLevel);
        OnStuck(goal.x, goal.y, goal.z);
    }
}

// What the bot does for the team: 0 attacker, 1 support (escorts / follows), 2 defender. Healers are always support.
void BattleBotAI::SetOrder(uint32 order, uint64 commander, uint64 target)
{
    m_order = (order < ORDER_MAX) ? order : ORDER_NONE;
    m_commander = commander;
    m_orderTarget = target;
    m_lastAct = 0;
    BotLog::Write(1, "ORDER", "%s got order %u from player guid %u, target guid %u", m_me->GetName().c_str(), m_order, GUID_LOPART(commander), GUID_LOPART(target));
    for (int i = 0; i < 4; ++i) { m_ignoreGuid[i] = 0; m_ignoreUntil[i] = 0; }
    m_orderInit = (m_order == ORDER_CAPTURE);
    m_orderTower = -1;
    m_node = -1;
    m_tower = -1;
    m_sweepSince = 0;
    if (m_me->isMoving())
        m_me->StopMoving();
}

uint32 BattleBotAI::Duty() const
{
    switch (m_order)
    {
        case ORDER_FLAG:
        case ORDER_ATTACK:  return 0;
        case ORDER_DEFEND:
        case ORDER_CAPTURE: return 2;
        case ORDER_FOLLOW:  return 1;
        default: break;
    }
    if (m_role == BOT_ROLE_HEALER)
        return 1;
    // per group of five: one takes the flag / uses the banners, three raid the enemy (fight in the enemy half, escort
    // the carrier), one defends the own base. Healers always go with the raiders.
    uint8 s = (m_slot == 255) ? 0 : (m_slot % 5);
    switch (s)
    {
        case 0:  return 0;
        case 3:  return 2;
        default: return 1;
    }
}

bool BattleBotAI::ClickObject(GameObject* go)
{
    static uint32 logged = 0;
    Battleground* bg = m_me->GetBattleground();
    if (!go || !go->isSpawned() || !bg || m_me->IsNonMeleeSpellCasted(false))
        return false;
    GameObjectTemplate const* gi = go->GetGOInfo();
    if (!gi || m_me->GetDistance(go) > 9.0f)
        return false;

    bool banner = (gi->type == GAMEOBJECT_TYPE_BUTTON || gi->type == GAMEOBJECT_TYPE_GOOBER);
    if (banner)
    {
        // The client casts a few seconds long "Opening" on the banner and stands still meanwhile. The bot stands still for
        // the same time and then reports the click to the battleground exactly like the spell would (a real cast would be
        // broken by every step the AI makes).
        uint32 g = go->GetGUIDLow();
        if (m_clickGuid != g || m_now - m_clickLast > 1500)
        {
            m_clickGuid = g;
            m_clickStart = m_now ? m_now : 1;
        }
        m_clickLast = m_now;
        m_standStill = true;
        if (m_me->isMoving())
            m_me->StopMoving();
        m_me->SetFacingToObject(go);
        if (m_now - m_clickStart < 2500 || m_actTimer < 1000)
            return false;
        m_actTimer = 0;
        m_clickGuid = 0;
    }
    else
    {
        if (m_actTimer < 1000)
            return false;
        m_actTimer = 0;
    }

    m_me->RemoveAurasByType(SPELL_AURA_MOD_STEALTH);
    m_me->RemoveAurasByType(SPELL_AURA_MOD_INVISIBILITY);
    m_me->RemoveAurasByType(SPELL_AURA_MOUNTED);
    if (!m_me->CanUseBattlegroundObject(go))
    {
        if (logged < 15)
        {
            ++logged;
            BOTLOG_INFO("PlayerBots: %s may not use the battleground object %u (faction / recently dropped flag / immune)", m_me->GetName().c_str(), go->GetEntry());
        }
        return true;
    }
    if (banner)
        bg->EventPlayerClickedOnFlag(m_me, go);
    else
        go->Use(m_me);
    if (logged < 15)
    {
        ++logged;
        BOTLOG_INFO("PlayerBots: %s used battleground object %u (type %u)", m_me->GetName().c_str(), go->GetEntry(), uint32(gi->type));
    }
    return true;
}

// What the area trigger handler does once the client stands inside the trigger: the battleground script checks its own
// rules (flag state, owned tower ...). The bot has already made sure it stands next to the flag stand / tower.
void BattleBotAI::SendAreaTrigger(uint32 trigger)
{
    if (Battleground* bg = m_me->GetBattleground())
        bg->HandleAreaTrigger(m_me, trigger);
}

// ------------------------------------------------------------------------------------------------
// objectives
// ------------------------------------------------------------------------------------------------

// Warsong Gulch and Twin Peaks
void BattleBotAI::ObjectiveFlags(Battleground* bg, Goal& goal, Player*& forcedEnemy, bool& carrier)
{
    bool tp = bg->GetTypeID(true) == BATTLEGROUND_TP;
    uint32 myTeam = m_me->GetBGTeam();
    uint8 myIdx = TeamIdx(myTeam);
    uint8 enemyIdx = myIdx ^ 1;

    uint64 enemyFlagHolder = 0;     // a member of OUR team holds the enemy flag
    uint64 myFlagHolder = 0;        // an enemy holds OUR flag
    if (tp)
    {
        BattlegroundTP* b = static_cast<BattlegroundTP*>(bg);
        enemyFlagHolder = b->GetFlagPickerGUID(enemyIdx);
        myFlagHolder    = b->GetFlagPickerGUID(myIdx);
    }
    else
    {
        BattlegroundWS* b = static_cast<BattlegroundWS*>(bg);
        enemyFlagHolder = b->GetFlagPickerGUID(enemyIdx);
        myFlagHolder    = b->GetFlagPickerGUID(myIdx);
    }
    Pt const* flags = tp ? TP_FLAG : WS_FLAG;
    Pt ownBase = flags[myIdx];
    Pt enemyBase = flags[enemyIdx];
    uint32 duty = (m_order == ORDER_CAPTURE) ? 0 : Duty();

    // ---- I carry the enemy flag: run home and capture ----
    if (enemyFlagHolder == m_me->GetGUID())
    {
        carrier = true;
        goal.valid = true; goal.x = ownBase.x; goal.y = ownBase.y; goal.z = ownBase.z; goal.stop = 2.0f;
        if (Dist3(m_me->GetPositionX(), m_me->GetPositionY(), m_me->GetPositionZ(), ownBase.x, ownBase.y, ownBase.z) < 12.0f && m_actTimer >= 1000)
        {
            m_actTimer = 0;
            SendAreaTrigger(tp ? TP_CAPTURE_TRIGGER[myIdx] : WS_CAPTURE_TRIGGER[myIdx]);   // only counts while our own flag is at home
        }
        return;
    }

    // ---- the enemy carries our flag: kill him, give back the flag when it drops ----
    if (myFlagHolder)
    {
        if (Player* fc = FindPlayer(myFlagHolder))
        {
            if (duty != 1 || m_me->GetDistance(fc) < 60.0f)
            {
                forcedEnemy = fc;
                goal.valid = true; goal.x = fc->GetPositionX(); goal.y = fc->GetPositionY(); goal.z = fc->GetPositionZ(); goal.stop = 8.0f;
                return;
            }
        }
    }
    // our flag lies on the ground: bring it back
    if (GameObject* dropped = m_me->FindNearestGameObject(ENTRY_FLAG_GROUND[myIdx], 80.0f))
    {
        if (dropped->isSpawned())
        {
            goal.valid = true; goal.x = dropped->GetPositionX(); goal.y = dropped->GetPositionY(); goal.z = dropped->GetPositionZ(); goal.stop = 2.0f;
            if (m_me->GetDistance(dropped) < 6.0f)
                ClickObject(dropped);
            return;
        }
    }

    // ---- our team holds the enemy flag ----
    if (enemyFlagHolder)
    {
        if (Player* fc = FindPlayer(enemyFlagHolder))
        {
            if (duty != 2)      // attackers and healers escort the carrier, defenders stay at home
            {
                goal.valid = true; goal.x = fc->GetPositionX(); goal.y = fc->GetPositionY(); goal.z = fc->GetPositionZ();
                goal.stop = (duty == 1) ? 12.0f : 6.0f;
                return;
            }
        }
    }
    else if (duty == 0)
    {
        // nobody has the flag: the enemy flag lies on the ground (our carrier died) or still stands in the base
        if (GameObject* dropped = m_me->FindNearestGameObject(ENTRY_FLAG_GROUND[enemyIdx], 150.0f))
        {
            if (dropped->isSpawned())
            {
                goal.valid = true; goal.x = dropped->GetPositionX(); goal.y = dropped->GetPositionY(); goal.z = dropped->GetPositionZ(); goal.stop = 2.0f;
                if (m_me->GetDistance(dropped) < 6.0f)
                    ClickObject(dropped);
                return;
            }
        }
        goal.valid = true; goal.x = enemyBase.x; goal.y = enemyBase.y; goal.z = enemyBase.z; goal.stop = 2.5f;
        if (m_me->GetDistance(enemyBase.x, enemyBase.y, enemyBase.z) < 12.0f)
            if (GameObject* stand = m_me->FindNearestGameObject(ENTRY_FLAG_STAND[enemyIdx], 20.0f))
            {
                if (m_me->GetDistance(stand) > 5.0f)
                {
                    goal.x = stand->GetPositionX(); goal.y = stand->GetPositionY(); goal.z = stand->GetPositionZ();
                }
                else
                    ClickObject(stand);
            }
        return;
    }
    else if (duty == 1)
    {
        // raider: fight in the enemy flag room, kill the defenders so the flag taker can work (and the carrier is escorted
        // as soon as there is one)
        uint8 rs = (m_slot == 255) ? 0 : m_slot;
        float ang = float(rs) * 2.1f;
        goal.valid = true;
        goal.x = enemyBase.x + std::cos(ang) * 14.0f;
        goal.y = enemyBase.y + std::sin(ang) * 14.0f;
        goal.z = enemyBase.z;
        goal.stop = 8.0f;
        return;
    }

    // ---- defend: stay around our own flag, every defender at its own spot ----
    uint8 s = (m_slot == 255) ? 0 : m_slot;
    float ang = float(s) * 1.7f;
    float rad = 6.0f + float(s % 3) * 4.0f;
    goal.valid = true;
    goal.x = ownBase.x + std::cos(ang) * rad;
    goal.y = ownBase.y + std::sin(ang) * rad;
    goal.z = ownBase.z;
    goal.stop = 6.0f;
}

// Eye of the Storm
void BattleBotAI::ObjectiveEyeOfTheStorm(Battleground* bg, Goal& goal, Player*& forcedEnemy, bool& carrier)
{
    BattlegroundEY* b = static_cast<BattlegroundEY*>(bg);
    uint64 holder = b->GetFlagPickerGUID();
    uint32 duty = Duty();
    uint8 s = (m_slot == 255) ? 0 : m_slot;

    if (holder == m_me->GetGUID())
    {
        // run to the tower that is closest, try to capture there, rotate when the tower is not ours
        carrier = true;
        if (m_tower < 0)
        {
            float best = 100000.0f;
            for (int i = 0; i < EY_POINTS_MAX; ++i)
            {
                float d = m_me->GetDistance(BG_EY_TriggerPositions[i][0], BG_EY_TriggerPositions[i][1], BG_EY_TriggerPositions[i][2]);
                if (d < best) { best = d; m_tower = i; }
            }
            m_towerSince = m_now;
        }
        float const* tp = BG_EY_TriggerPositions[m_tower];
        goal.valid = true; goal.x = tp[0]; goal.y = tp[1]; goal.z = tp[2]; goal.stop = 3.0f;
        if (m_me->GetDistance(tp[0], tp[1], tp[2]) < 25.0f)
        {
            if (m_actTimer >= 1000)
            {
                m_actTimer = 0;
                SendAreaTrigger(EY_TOWER_TRIGGER[m_tower]);
            }
            if (m_now - m_towerSince > 9000)            // not captured here: our team does not own this tower
            {
                m_tower = (m_tower + 1) % EY_POINTS_MAX;
                m_towerSince = m_now;
            }
        }
        return;
    }
    m_tower = -1;

    if (holder)
    {
        Player* fc = FindPlayer(holder);
        if (fc)
        {
            if (fc->GetBGTeam() != m_me->GetBGTeam())
            {
                forcedEnemy = fc;                       // the enemy has the flag: everybody kills him
                goal.valid = true; goal.x = fc->GetPositionX(); goal.y = fc->GetPositionY(); goal.z = fc->GetPositionZ(); goal.stop = 8.0f;
                return;
            }
            if (duty != 2)                              // our carrier: escort
            {
                goal.valid = true; goal.x = fc->GetPositionX(); goal.y = fc->GetPositionY(); goal.z = fc->GetPositionZ();
                goal.stop = (duty == 1) ? 12.0f : 6.0f;
                return;
            }
        }
    }
    else if (duty == 0)
    {
        // the flag is free: take it (dropped flag first)
        GameObject* flag = m_me->FindNearestGameObject(ENTRY_EY_GROUND, 150.0f);
        if (!flag || !flag->isSpawned())
            flag = m_me->FindNearestGameObject(ENTRY_EY_STAND, 250.0f);
        float fx = EY_FLAG.x, fy = EY_FLAG.y, fz = EY_FLAG.z;
        if (flag && flag->isSpawned())
        {
            fx = flag->GetPositionX(); fy = flag->GetPositionY(); fz = flag->GetPositionZ();
        }
        goal.valid = true; goal.x = fx; goal.y = fy; goal.z = fz; goal.stop = 2.0f;
        if (flag && flag->isSpawned() && m_me->GetDistance(flag) < 6.0f)
            ClickObject(flag);
        return;
    }

    // everybody else stands on a tower (standing next to it is what captures it); a fixed tower per bot
    int t = (m_orderTower >= 0) ? m_orderTower : int(s % EY_POINTS_MAX);
    float const* tp = BG_EY_TriggerPositions[t];
    goal.valid = true; goal.x = tp[0]; goal.y = tp[1]; goal.z = tp[2]; goal.stop = 10.0f;
}

// Arathi Basin and Battle for Gilneas
void BattleBotAI::ObjectiveNodes(Battleground* bg, Goal& goal)
{
    bool gilneas = bg->GetTypeID(true) == BATTLEGROUND_BFG;
    uint32 count = gilneas ? 3 : 5;
    uint32 neutralBase = gilneas ? 208779 : 180087;
    uint32 myTeam = m_me->GetBGTeam();
    bool ally = (myTeam == ALLIANCE);

    uint8 s = (m_slot == 255) ? 0 : m_slot;

    // order "capture": the node next to the commander
    if (m_order == ORDER_CAPTURE && m_orderInit)
    {
        Player* cmd = FindPlayer(m_commander);
        float cx = cmd ? cmd->GetPositionX() : m_me->GetPositionX();
        float cy = cmd ? cmd->GetPositionY() : m_me->GetPositionY();
        float cz = cmd ? cmd->GetPositionZ() : m_me->GetPositionZ();
        float best = 1000000.0f;
        for (uint32 i = 0; i < count; ++i)
        {
            float x, y, z;
            NodePos(gilneas, i, x, y, z);
            float d = Dist3(cx, cy, cz, x, y, z);
            if (d < best) { best = d; m_node = int32(i); }
        }
        m_nodeSince = m_now;
        m_nodeClicks = 0;
        m_orderInit = false;
    }

    // first node: the ones closest to the own start position are shared out by slot
    if (m_node < 0)
    {
        float sx, sy, sz, so;
        bg->GetTeamStartLoc(myTeam, sx, sy, sz, so);
        // defenders and the banner user start at the nodes of the own side, the raiders at the ones of the enemy side
        if (Duty() == 1)
        {
            uint32 enemyTeam = (myTeam == ALLIANCE) ? HORDE : ALLIANCE;
            bg->GetTeamStartLoc(enemyTeam, sx, sy, sz, so);
        }
        std::vector<std::pair<float, uint32> > order;
        for (uint32 i = 0; i < count; ++i)
        {
            float x, y, z;
            NodePos(gilneas, i, x, y, z);
            order.push_back(std::make_pair(Dist3(sx, sy, sz, x, y, z), i));
        }
        std::sort(order.begin(), order.end());
        m_node = int32(order[s % count].second);
        m_nodeSince = m_now;
        m_nodeClicks = 0;
    }

    float nx, ny, nz;
    NodePos(gilneas, uint32(m_node), nx, ny, nz);
    goal.valid = true; goal.x = nx; goal.y = ny; goal.z = nz; goal.stop = 3.0f;

    if (m_me->GetDistance(nx, ny, nz) > 12.0f)
    {
        // on the way: if the walk takes forever (stuck) give up on this node after a while
        if (m_now - m_nodeSince > 120000)
        {
            m_node = (m_node + 1) % int32(count);
            m_nodeSince = m_now;
        }
        return;
    }

    // at the node: what does it look like?
    bool mineOcc  = HasSpawned(m_me, ally ? BANNER_ALLY_OCC  : BANNER_HORDE_OCC, 14.0f);
    bool mineCont = HasSpawned(m_me, ally ? BANNER_ALLY_CONT : BANNER_HORDE_CONT, 14.0f);

    uint32 held = m_now - m_nodeSince;
    if (mineOcc)
    {
        // ours: defenders stay, attackers move on after a short while
        if (Duty() != 2 && held > 25000 + uint32(s) * 4000)
        {
            m_node = (m_node + 1) % int32(count);
            m_nodeSince = m_now;
            m_nodeClicks = 0;
        }
        return;
    }
    if (mineCont)
    {
        // capture running: protect it
        if (held > 90000)
        {
            m_node = (m_node + 1) % int32(count);
            m_nodeSince = m_now;
        }
        return;
    }

    // neutral or enemy owned: click the banner (the enemy states first, then the neutral banner of this node)
    GameObject* banner = m_me->FindNearestGameObject(ally ? BANNER_HORDE_CONT : BANNER_ALLY_CONT, 14.0f);
    if (!banner || !banner->isSpawned())
        banner = m_me->FindNearestGameObject(ally ? BANNER_HORDE_OCC : BANNER_ALLY_OCC, 14.0f);
    if (!banner || !banner->isSpawned())
        banner = m_me->FindNearestGameObject(neutralBase + uint32(m_node), 14.0f);
    if (banner && banner->isSpawned())
    {
        if (m_me->GetDistance(banner) > 4.5f)
        {
            goal.x = banner->GetPositionX(); goal.y = banner->GetPositionY(); goal.z = banner->GetPositionZ(); goal.stop = 2.5f;
        }
        else if (ClickObject(banner))
            ++m_nodeClicks;
    }
    // clicked a lot without result (or nothing to click): try another node
    if (m_nodeClicks > 8 || held > 150000)
    {
        m_node = (m_node + 1) % int32(count);
        m_nodeSince = m_now;
        m_nodeClicks = 0;
    }
}

// ------------------------------------------------------------------------------------------------
// the battleground itself
// ------------------------------------------------------------------------------------------------

// Before the gates open: buff everybody in the start room.
void BattleBotAI::Prepare(Battleground* bg)
{
    Rotation const* rot = m_combat.GetRotation();
    if (!rot)
        return;

    BotCombatContext ctx;
    ctx.now = m_now;
    ctx.allies.push_back(m_me);
    Battleground::BattlegroundPlayerMap const& players = bg->GetPlayers();
    for (Battleground::BattlegroundPlayerMap::const_iterator itr = players.begin(); itr != players.end(); ++itr)
    {
        if (itr->second.Team != m_me->GetBGTeam() || itr->first == m_me->GetGUID())
            continue;
        Player* p = ObjectAccessor::FindPlayer(itr->first);
        if (p && p->IsInWorld() && p->isAlive() && p->GetMap() == m_me->GetMap() && m_me->IsWithinDistInMap(p, 40.0f))
            ctx.allies.push_back(p);
    }
    m_combat.RunList(rot->buffs, ctx, true);
}

// Dalaran Sewers: both teams start inside a pipe high above the arena floor and the real client simply walks off the edge.
// The navigation mesh has no link down there, so the bots would stand in the pipe forever. Jump (and as a last resort
// move) to the arena floor in front of the pipe.
bool BattleBotAI::LeavePipe()
{
    // pipe mouths (where the water spouts stand) and the middle of the arena
    static float const mouths[2][2] = { { 1369.514f, 817.065f }, { 1213.968f, 764.606f } };
    float const centerX = 1291.7f, centerY = 791.0f;
    float px = m_me->GetPositionX(), py = m_me->GetPositionY(), pz = m_me->GetPositionZ();
    if (pz < 10.5f || m_me->HasUnitState(UNIT_STATE_JUMPING))
    {
        if (pz < 10.5f)
        {
            m_pipeSince = 0;
            m_pipeTries = 0;
        }
        return m_me->HasUnitState(UNIT_STATE_JUMPING);
    }
    // the pipe of this team: the closest mouth
    uint32 m = 0;
    {
        float d0 = (px - mouths[0][0]) * (px - mouths[0][0]) + (py - mouths[0][1]) * (py - mouths[0][1]);
        float d1 = (px - mouths[1][0]) * (px - mouths[1][0]) + (py - mouths[1][1]) * (py - mouths[1][1]);
        m = d0 <= d1 ? 0 : 1;
    }
    float mx = mouths[m][0], my = mouths[m][1];
    float dm = std::sqrt((px - mx) * (px - mx) + (py - my) * (py - my));
    if (dm > 45.0f)
        return false;                                   // a raised spot of the arena, not the pipe
    if (!m_pipeSince)
    {
        m_pipeSince = m_now ? m_now : 1;
        m_pipeTries = 0;
    }
    // The gates are still closed: wait in the start room (a bot must not leave before the real players can).
    {
        Battleground* pbg = m_me->GetBattleground();
        if (!pbg || pbg->GetStatus() != STATUS_IN_PROGRESS)
            return true;
    }
    // Gates open: the bot is placed in the arena on the side of its own pipe, the real players are flushed out by the water spout.
    // The height is taken from the map and clamped to the arena floor, so the bot can never end up under the ground.
    if (m_pipeTries == 0)
    {
        float dirx = mx - centerX, diry = my - centerY;
        float dl = std::sqrt(dirx * dirx + diry * diry);
        if (dl < 1.0f)
            dl = 1.0f;
        float tx = centerX + dirx / dl * 10.0f + frand(-4.0f, 4.0f);
        float ty = centerY + diry / dl * 10.0f + frand(-4.0f, 4.0f);
        float tz = 7.8f;
        if (Map* map = m_me->GetMap())
        {
            float h = map->GetHeight(m_me->GetPhaseMask(), tx, ty, 12.0f, true);
            if (h > 5.5f && h < 10.0f)
                tz = h + 0.4f;
        }
        m_pipeTries = 50;                               // teleport tried; a failure falls back to walking + jumping after 3 s
        m_pipeSince = m_now ? m_now : 1;
        m_navIssue = m_now;
        m_me->GetMotionMaster()->Clear();
        m_me->NearTeleportTo(tx, ty, tz, std::atan2(centerY - ty, centerX - tx));
        return true;
    }
    if (m_pipeTries == 50 && m_now - m_pipeSince < 3000)
        return true;
    if (m_pipeTries == 50)
        m_pipeTries = 51;
    if (dm > 2.5f)
    {
        // walk along the pipe to its mouth (straight, a pipe has no navigation mesh worth the name)
        if (!m_me->isMoving() || m_now - m_navIssue > 2500)
        {
            m_navIssue = m_now;
            m_me->GetMotionMaster()->MovePoint(7, mx, my, pz, false);
        }
        return true;
    }
    // at the mouth: jump down into the arena (no teleport: only a real jump keeps the bot on the ground)
    if (m_me->isMoving())
        m_me->StopMoving();
    if (m_now - m_pipeSince < 500 || m_now - m_navIssue < 1800)
        return true;
    float dx = centerX - mx, dy = centerY - my;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1.0f)
        len = 1.0f;
    float dist = 10.0f + float(m_pipeTries % 4) * 3.0f;       // a failed jump is repeated a little further
    float tx = mx + dx / len * dist + frand(-1.5f, 1.5f);
    float ty = my + dy / len * dist + frand(-1.5f, 1.5f);
    float tz = 7.4f;
    if (Map* map = m_me->GetMap())
    {
        float h = map->GetHeight(m_me->GetPhaseMask(), tx, ty, 13.0f, true);
        if (h > -1000.0f && h < 12.0f)
            tz = h;
    }
    ++m_pipeTries;
    m_navIssue = m_now;
    m_me->SetFacingTo(std::atan2(dy, dx));
    m_me->GetMotionMaster()->MoveJump(tx, ty, tz, 11.0f, 7.0f);
    return true;
}

void BattleBotAI::UpdateInBattleground(uint32 diff)
{
    Battleground* bg = m_me->GetBattleground();
    if (!bg)
        return;
    LogBattleground(bg);
    if (m_deathLogged)
    {
        m_deathLogged = false;
        BotLog::Write(1, "DEATH", "%s is alive again after %u s at %.0f %.0f %.0f", m_me->GetName().c_str(), (getMSTime() - m_deathStart) / 1000,
            m_me->GetPositionX(), m_me->GetPositionY(), m_me->GetPositionZ());
    }

    if (bg->GetStatus() == STATUS_WAIT_LEAVE)
    {
        m_leaveTimer += diff;
        if (m_leaveTimer >= 4000)
        {
            m_leaveTimer = 0;
            m_me->LeaveBattleground();
        }
        return;
    }
    m_leaveTimer = 0;
    if (bg->GetStatus() != STATUS_IN_PROGRESS)
    {
        Prepare(bg);                                // preparation phase: wait in the start room
        return;
    }

    Rotation const* rot = m_combat.GetRotation();
    if (!rot)
        return;

    bool arena = bg->isArena();
    if (arena && m_me->GetMapId() == 617 && LeavePipe())
        return;
    m_actTimer += diff;
    m_restoreTimer += diff;

    // bots do not eat or drink: top up health / mana between fights (not in arenas)
    if (!arena && !m_me->isInCombat() && m_restoreTimer > 15000 && sPlayerBotMgr->Cfg().cheatRestore)
    {
        m_restoreTimer = 0;
        if (m_me->GetHealthPct() < 70.0f || (m_me->getPowerType() == POWER_MANA && m_me->GetPower(POWER_MANA) < m_me->GetMaxPower(POWER_MANA) * 0.5f))
            PlayerBotSetup::FullRestore(m_me);
    }

    BotCombatContext ctx;
    ctx.now = m_now;
    ctx.allies.push_back(m_me);

    Battleground::BattlegroundPlayerMap const& players = bg->GetPlayers();
    for (Battleground::BattlegroundPlayerMap::const_iterator itr = players.begin(); itr != players.end(); ++itr)
    {
        if (itr->second.Team != m_me->GetBGTeam() || itr->first == m_me->GetGUID())
            continue;
        Player* p = ObjectAccessor::FindPlayer(itr->first);
        if (!p || !p->IsInWorld() || p->GetMap() != m_me->GetMap() || !m_me->IsWithinDistInMap(p, 40.0f))
            continue;
        if (p->isAlive())
            ctx.allies.push_back(p);
        else
            ctx.deadAllies.push_back(p);
    }

    // ---- objective ----
    m_standStill = false;
    Goal goal;
    Player* forcedEnemy = NULL;
    bool carrier = false;
    if (!arena)
    {
        switch (bg->GetTypeID(true))      // (true) = the real battleground type; a Random Battleground reports BATTLEGROUND_RB otherwise
        {
            case BATTLEGROUND_WS:
            case BATTLEGROUND_TP:  ObjectiveFlags(bg, goal, forcedEnemy, carrier); break;
            case BATTLEGROUND_EY:  ObjectiveEyeOfTheStorm(bg, goal, forcedEnemy, carrier); break;
            case BATTLEGROUND_AB:
            case BATTLEGROUND_BFG: ObjectiveNodes(bg, goal); break;
            case BATTLEGROUND_AV:  ObjectiveBoss(bg, goal); break;
            default: break;
        }
    }

    // ---- priority of the objective: the taker of a flag / banner fights what is close, then goes on ----
    if (goal.valid && !arena && m_order == ORDER_NONE)
    {
        uint32 bt = bg->GetTypeID(true);
        if (bt == BATTLEGROUND_WS || bt == BATTLEGROUND_TP || bt == BATTLEGROUND_EY)
            goal.prio = (Duty() == 0 || carrier) ? 1 : 0;
        else if (bt == BATTLEGROUND_AB || bt == BATTLEGROUND_BFG)
            goal.prio = (m_role == BOT_ROLE_HEALER || Duty() == 1) ? 0 : 1;
    }

    // ---- orders of a real player ----
    bool hold = false;
    Unit* orderUnit = NULL;
    if (m_order != ORDER_NONE)
    {
        Player* cmd = FindPlayer(m_commander);
        if (!cmd)
            m_order = ORDER_NONE;               // the commander left the match or died for good: back to the normal behaviour
        else if (!carrier)
        {
            if (m_order == ORDER_CAPTURE && m_orderInit && bg->GetTypeID(true) == BATTLEGROUND_EY)
            {
                float best = 1000000.0f;
                for (int i = 0; i < EY_POINTS_MAX; ++i)
                {
                    float d = cmd->GetDistance(BG_EY_TriggerPositions[i][0], BG_EY_TriggerPositions[i][1], BG_EY_TriggerPositions[i][2]);
                    if (d < best) { best = d; m_orderTower = i; }
                }
                m_orderInit = false;
            }
            switch (m_order)
            {
                case ORDER_ATTACK:
                case ORDER_ASSIST:
                {
                    Unit* t = NULL;
                    if (m_order == ORDER_ASSIST && cmd->GetVictim())
                        t = cmd->GetVictim();
                    else
                    {
                        if (m_orderTarget)
                        {
                            t = ObjectAccessor::GetUnit(*m_me, m_orderTarget);      // the target of the command stays the target
                            if (t && !t->isAlive())
                            {
                                t = NULL;
                                m_orderTarget = 0;
                            }
                        }
                        if (!t)
                            t = cmd->GetSelectedUnit();
                    }
                    if (t && t != m_me && t->isAlive() && m_me->IsValidAttackTarget(t) && m_me->canSeeOrDetect(t))
                    {
                        if (t->GetTypeId() == TYPEID_PLAYER)
                            forcedEnemy = t->ToPlayer();
                        else
                            orderUnit = t;
                        goal.valid = true; goal.x = t->GetPositionX(); goal.y = t->GetPositionY(); goal.z = t->GetPositionZ(); goal.stop = 8.0f;
                    }
                    else if (m_order == ORDER_ATTACK)
                        goal.valid = false;     // no target: hunt around the enemy base
                    else
                    {
                        goal.valid = true; goal.x = cmd->GetPositionX(); goal.y = cmd->GetPositionY(); goal.z = cmd->GetPositionZ(); goal.stop = 8.0f;
                    }
                    break;
                }
                case ORDER_FOLLOW:
                    goal.valid = true; goal.x = cmd->GetPositionX(); goal.y = cmd->GetPositionY(); goal.z = cmd->GetPositionZ(); goal.stop = 6.0f;
                    break;
                case ORDER_STAY:
                    goal.valid = false;
                    hold = true;
                    break;
                default: break;
            }
        }
    }

    // an order is followed: on the way only what is close is fought (the bots did not leave their fights before)
    if (m_order != ORDER_NONE && goal.valid && m_order != ORDER_STAY)
    {
        if (m_order == ORDER_ATTACK || m_order == ORDER_ASSIST)
            goal.prio = (m_me->GetDistance(goal.x, goal.y, goal.z) > 40.0f) ? 1 : 0;
        else
            goal.prio = 1;
    }

    // ---- target ----
    float engage = arena ? 60.0f : (rot->melee ? 16.0f : 32.0f);
    if (m_role == BOT_ROLE_HEALER)
        engage = 28.0f;
    if (hold)
        engage = rot->melee ? 8.0f : 30.0f;
    if (goal.prio > 0 && goal.valid && m_me->GetDistance(goal.x, goal.y, goal.z) > goal.stop + 6.0f)
        engage = std::min(engage, rot->melee ? 10.0f : 20.0f);     // on the way to the objective: only what is in the way
    Unit* enemy = NULL;
    if (!carrier)
    {
        if (orderUnit && m_me->GetDistance(orderUnit) < 60.0f)
            enemy = orderUnit;
        if (!enemy && forcedEnemy && m_me->GetDistance(forcedEnemy) < 60.0f && m_me->IsValidAttackTarget(forcedEnemy) && m_me->canSeeOrDetect(forcedEnemy))
            enemy = forcedEnemy;
        if (!enemy)
            enemy = FindEnemy(bg, engage, arena);
    }
    else if (m_me->isInCombat())
        enemy = FindEnemy(bg, 8.0f, arena);         // a carrier only fights what is already on top of him
    if (!enemy && !carrier && !arena)
        enemy = FindNpcEnemy(rot->melee ? 20.0f : 30.0f);      // guards, generals and other hostile creatures
    m_target = enemy ? enemy->GetGUID() : 0;

    ctx.enemy = enemy;
    ctx.inCombat = m_me->isInCombat() || enemy != NULL;
    ctx.moving = m_me->isMoving();
    if (enemy)
    {
        ctx.enemiesNearTarget = BotCombat::CountEnemiesAround(m_me, enemy, 10.0f);
        ctx.enemiesNearMe = BotCombat::CountEnemiesAround(m_me, m_me, 8.0f);
    }

    // ---- healers stay with the group ----
    if (m_role == BOT_ROLE_HEALER && !goal.valid && !hold && ctx.allies.size() > 1)
    {
        Unit* buddy = NULL;
        float bd = 1000.0f;
        for (size_t i = 1; i < ctx.allies.size(); ++i)
        {
            float d = m_me->GetDistance(ctx.allies[i]);
            if (d < bd) { bd = d; buddy = ctx.allies[i]; }
        }
        if (buddy && bd > 20.0f)
        {
            goal.valid = true; goal.x = buddy->GetPositionX(); goal.y = buddy->GetPositionY(); goal.z = buddy->GetPositionZ(); goal.stop = 12.0f;
        }
    }

    // ---- report file: what this bot sees and decides ----
    if (BotLog::On(2))
    {
        m_snapTimer += diff;
        if (m_snapTimer >= BotLog::SnapshotMs())
        {
            m_snapTimer = 0;
            char en[120] = "none";
            if (enemy)
                snprintf(en, sizeof(en), "%s (%s %.0f%% hp, %.0f yd, los %u)", enemy->GetName().c_str(), enemy->GetTypeId() == TYPEID_PLAYER ? "player" : "npc", enemy->GetHealthPct(), m_me->GetDistance(enemy), uint32(m_me->IsWithinLOSInMap(enemy)));
            char gl[120] = "none";
            if (goal.valid)
                snprintf(gl, sizeof(gl), "(%.0f %.0f %.0f) %.0f yd away, stop %.0f, prio %d", goal.x, goal.y, goal.z, m_me->GetDistance(goal.x, goal.y, goal.z), goal.stop, goal.prio);
            uint32 nearAlly = 0, nearEnemy = 0;
            for (size_t i = 1; i < ctx.allies.size(); ++i)
                ++nearAlly;
            BotLog::Write(2, "BOT  ", "%s %s %s %s hp %.0f%% pw %.0f%% pos %.0f %.0f %.0f | goal %s | target %s | allies<40yd %u | %s%s%s%s%s order %u duty %u stuck %u route %u idle %u s ignored %u",
                m_me->GetName().c_str(), m_me->GetTeam() == ALLIANCE ? "A" : "H", ClassName(m_me->getClass()), m_role == BOT_ROLE_HEALER ? "HEAL" : (rot->melee ? "melee" : "ranged"),
                m_me->GetHealthPct(), m_me->GetMaxPower(m_me->getPowerType()) ? 100.0f * m_me->GetPower(m_me->getPowerType()) / m_me->GetMaxPower(m_me->getPowerType()) : 0.0f,
                m_me->GetPositionX(), m_me->GetPositionY(), m_me->GetPositionZ(), gl, en, nearAlly,
                m_me->isMoving() ? "moving " : "still ", m_me->IsNonMeleeSpellCasted(false) ? "casting " : "", m_me->isInCombat() ? "combat " : "", carrier ? "CARRIER " : "", hold ? "hold " : "",
                m_order, Duty(), m_stuckLevel, uint32(m_route.size() / 3), m_lastAct ? (m_now - m_lastAct) / 1000 : 0, uint32(IsIgnored(m_target) ? 1 : 0));
            (void)nearEnemy;
        }
        if (BotLog::On(3) && (enemy ? enemy->GetGUID() : 0) != m_logEnemy)
        {
            m_logEnemy = enemy ? enemy->GetGUID() : 0;
            BotLog::Write(3, "AI   ", "%s target -> %s", m_me->GetName().c_str(), enemy ? enemy->GetName().c_str() : "none");
        }
    }

    // ---- act ----
    Watchdog(enemy, goal, hold);
    enemy = (enemy && IsIgnored(enemy->GetGUID())) ? NULL : enemy;
    ctx.enemy = enemy;

    // healers: heal first, everything else second
    if (m_role == BOT_ROLE_HEALER && !carrier)
    {
        bool acted = false;
        if (HealerAct(ctx, rot, enemy, acted))
            return;
        enemy = NULL;                               // too far to hit: no chase, go on with the group / objective
        ctx.enemy = NULL;
    }

    if (enemy)
    {
        CombatMove(enemy, rot);
        ctx.moving = m_me->isMoving();
        if (m_combat.RunList(rot->support, ctx, false))
        {
            m_lastAct = m_now;
            return;
        }
        if (m_combat.RunList(rot->combat, ctx, false))
            m_lastAct = m_now;
        m_combat.RunList(rot->buffs, ctx, true);
        return;
    }

    // nobody to hit: heal / buff, then walk to the objective
    if (!carrier && m_combat.RunList(rot->support, ctx, false))
    {
        m_lastAct = m_now;
        return;
    }
    if (!carrier && !m_me->isMoving() && m_combat.RunList(rot->buffs, ctx, true))
        return;

    m_moveTimer += diff;
    if (hold || m_standStill)
    {
        if (m_me->isMoving())
            m_me->StopMoving();
    }
    else if (goal.valid)
        MoveTo(goal.x, goal.y, goal.z, goal.stop);
    else
        MoveToEnemyBase(bg);
}

void BattleBotAI::UpdateAI(uint32 diff)
{
    m_moveTimer += diff;

    if (m_me->InBattleground())
    {
        UpdateInBattleground(diff);
        return;
    }

    // forget the objective state and the orders of the last match
    m_order = ORDER_NONE;
    m_commander = 0;
    m_route.clear();
    m_stuckLevel = 0;
    m_node = -1;
    m_tower = -1;
    m_target = 0;
    m_lastAct = 0;
    for (int i = 0; i < 4; ++i) { m_ignoreGuid[i] = 0; m_ignoreUntil[i] = 0; }

    // outside: accept invitations, queue when told to
    if (TryAcceptInvite())
        return;

    m_queueTimer += diff;
    if (m_queueTimer >= 3000)
    {
        m_queueTimer = 0;
        TryQueue();
    }
}
