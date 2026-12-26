/*
 * Server-side movement anticheat. See AnticheatMgr.h
 */

#include "AnticheatMgr.h"
#include "AnticheatScripts.h"
#include "Chat.h"
#include "Config.h"
#include "Log.h"
#include "Map.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "SpellAuraDefines.h"
#include "Timer.h"
#include "World.h"
#include "WorldSession.h"
#include <ace/Guard_T.h>
#include <cstdio>
#include <ctime>

namespace
{
    // Limits, in milliseconds and yards
    uint32 const MAX_ELAPSED       = 2500;  // lag that can be saved up
    uint32 const PEAK_SPEED_MEMORY = 3000;  // after a sprint/flight aura fades
    uint32 const GRACE_EXTRA       = 2000;  // after a server spline ends
    uint32 const KNOCKBACK_TIME    = 6000;
    uint32 const DEATH_GRACE       = 5000;
    float const BASE_SLACK         = 12.0f; // jitter allowance
    float const GRACE_MAX_STEP     = 80.0f; // even during grace, nothing further
    float const CLIMB_SLACK        = 12.0f;

    typedef ACE_Guard<ACE_Thread_Mutex> Guard;
}

AnticheatPlayerState::AnticheatPlayerState() :
    lastPacket(0), moveBudget(BASE_SLACK), climbBudget(CLIMB_SLACK), peakSpeed(0.0f), peakTime(0),
    graceStart(0), graceDuration(0), knockbackSpeed(0.0f), knockbackStart(0), wasAlive(true),
    aliveChanged(0), lastLog(0), windowStart(0), windowCount(0), firstReport(0), totalReports(0)
{
    for (uint8 i = 0; i < MAX_REPORT_TYPES; ++i)
        typeReports[i] = 0;
}

AnticheatMgr::AnticheatMgr() : m_action(ANTICHEAT_BLOCK), m_kickThreshold(15), m_tolerance(1.25f), m_logFile("Anticheat.log")
{
}

AnticheatMgr* AnticheatMgr::instance()
{
    static AnticheatMgr* instance = new AnticheatMgr();
    return instance;
}

void AnticheatMgr::LoadConfig()
{
    Guard guard(m_lock);
    m_action = ConfigMgr::GetIntDefault("Anticheat.Action", ANTICHEAT_BLOCK);
    m_kickThreshold = ConfigMgr::GetIntDefault("Anticheat.KickThreshold", 15);
    m_tolerance = ConfigMgr::GetFloatDefault("Anticheat.SpeedTolerance", 1.25f);
    if (m_tolerance < 1.0f)
        m_tolerance = 1.0f;

    std::string dir = ConfigMgr::GetStringDefault("LogsDir", "");
    if (!dir.empty() && dir[dir.size() - 1] != '/' && dir[dir.size() - 1] != '\\')
        dir += '/';
    m_logFile = dir + "Anticheat.log";
}

void AnticheatMgr::StartScripts()
{
    new AnticheatScripts();
}

bool AnticheatMgr::CheckMovement(Player* player, MovementInfo const& movementInfo)
{
    if (!sWorld->getBoolConfig(CONFIG_ANTICHEAT_ENABLE))
        return true;

    bool kick = false;
    bool sendBack = false;
    {
        Guard guard(m_lock);
        AnticheatPlayerState& state = m_players[player->GetGUIDLow()];
        uint32 const now = getMSTime();
        bool const alive = player->isAlive();

        if (alive != state.wasAlive)
        {
            state.wasAlive = alive;
            state.aliveChanged = now;
        }

        // Movement the server does not judge: staff, taxi, vehicle, boat/elevator, possession
        if (player->GetSession()->GetSecurity() > SEC_PLAYER || player->isInFlight() ||
            player->GetVehicle() || player->GetTransport() || movementInfo.t_guid ||
            player->m_mover != player)
        {
            state.graceStart = now;
            state.graceDuration = GRACE_EXTRA;
            state.lastPacket = now;
            return true;
        }

        bool const canFly = player->HasAuraType(SPELL_AURA_FLY) ||
            player->HasAuraType(SPELL_AURA_MOD_INCREASE_FLIGHT_SPEED) ||
            player->HasAuraType(SPELL_AURA_MOD_INCREASE_MOUNTED_FLIGHT_SPEED);

        // Speed as the server knows it. Covers mounts, sprint, dash, ghost, forms, auras.
        float speed = std::max(player->GetSpeed(MOVE_RUN), player->GetSpeed(MOVE_SWIM));
        if (canFly)
            speed = std::max(speed, player->GetSpeed(MOVE_FLIGHT));

        if (speed >= state.peakSpeed || getMSTimeDiff(state.peakTime, now) > PEAK_SPEED_MEMORY)
        {
            state.peakSpeed = speed;
            state.peakTime = now;
        }
        speed = state.peakSpeed;

        if (state.knockbackStart && getMSTimeDiff(state.knockbackStart, now) < KNOCKBACK_TIME)
            speed = std::max(speed, state.knockbackSpeed);
        else
            state.knockbackStart = 0;

        // Refill the budgets by the SERVER clock, so a faked client time changes nothing
        uint32 elapsed = state.lastPacket ? std::min(getMSTimeDiff(state.lastPacket, now), MAX_ELAPSED) : MAX_ELAPSED;
        state.lastPacket = now;
        float const gain = speed * m_tolerance * elapsed / 1000.0f;
        float const moveCap = speed * m_tolerance * MAX_ELAPSED / 1000.0f + BASE_SLACK;
        state.moveBudget = std::min(state.moveBudget + gain, moveCap);
        state.climbBudget = std::min(state.climbBudget + gain, CLIMB_SLACK + speed);

        float const distance = player->GetExactDist2d(movementInfo.pos.GetPositionX(), movementInfo.pos.GetPositionY());
        float const climb = movementInfo.pos.GetPositionZ() - player->GetPositionZ();

        bool const grace = state.graceDuration && getMSTimeDiff(state.graceStart, now) < state.graceDuration;
        bool const justDied = state.aliveChanged && getMSTimeDiff(state.aliveChanged, now) < DEATH_GRACE;
        uint32 const detections = sWorld->getIntConfig(CONFIG_ANTICHEAT_DETECTIONS_ENABLED);

        int32 report = -1;
        char const* reason = NULL;
        float value = 0.0f, allowed = 0.0f;

        if ((detections & SPEED_HACK_DETECTION) && distance > (grace ? std::max(state.moveBudget, GRACE_MAX_STEP) : state.moveBudget))
        {
            report = SPEED_HACK_REPORT;
            reason = distance > moveCap ? "Teleport" : "Speed";
            value = distance;
            allowed = state.moveBudget;
        }
        else if ((detections & FLY_HACK_DETECTION) && !grace && !canFly && !state.knockbackStart &&
            climb > state.climbBudget &&
            !player->GetMap()->IsInWater(player->GetPositionX(), player->GetPositionY(), player->GetPositionZ()) &&
            !player->GetMap()->IsInWater(movementInfo.pos.GetPositionX(), movementInfo.pos.GetPositionY(), movementInfo.pos.GetPositionZ()))
        {
            report = FLY_HACK_REPORT;
            reason = "Fly/Height";
            value = climb;
            allowed = state.climbBudget;
        }
        // Log only. Never for ghosts or right after death/resurrection.
        else if ((detections & WALK_WATER_HACK_DETECTION) && alive && !justDied && !grace &&
            (movementInfo.flags & MOVEMENTFLAG_WATERWALKING) &&
            !player->HasAuraType(SPELL_AURA_WATER_WALK) && !player->HasAuraType(SPELL_AURA_GHOST) &&
            !player->HasAuraType(SPELL_AURA_FEATHER_FALL))
        {
            if (getMSTimeDiff(state.lastLog, now) >= 10000)
            {
                state.lastLog = now;
                ++state.totalReports;
                ++state.typeReports[WALK_WATER_HACK_REPORT];
                WriteLog(player, "WaterWalk", movementInfo, 0.0f, 0.0f);
            }
        }

        if (report < 0)
        {
            state.moveBudget = std::max(state.moveBudget - distance, 0.0f);
            if (climb > 0.0f)
                state.climbBudget = std::max(state.climbBudget - climb, 0.0f);
            return true;
        }

        if (!state.totalReports)
            state.firstReport = now;
        ++state.totalReports;
        ++state.typeReports[report];

        if (!state.windowCount || getMSTimeDiff(state.windowStart, now) > 60000)
        {
            state.windowStart = now;
            state.windowCount = 0;
        }
        ++state.windowCount;

        // A cheat can send many packets per second: keep the log readable
        if (!state.lastLog || getMSTimeDiff(state.lastLog, now) >= 1000)
        {
            state.lastLog = now;
            WriteLog(player, reason, movementInfo, value, allowed);
        }

        if (m_action == ANTICHEAT_LOG_ONLY)
            return true;

        sendBack = true;
        if (m_action == ANTICHEAT_BLOCK_AND_KICK && m_kickThreshold && state.windowCount >= m_kickThreshold)
        {
            kick = true;
            state.windowCount = 0;
            WriteLog(player, "Kick", movementInfo, value, allowed);
        }
    }

    // Outside the lock: these call back into server code
    if (kick)
        player->GetSession()->KickPlayer("Anticheat");
    else if (sendBack)
        player->TeleportTo(player->GetMapId(), player->GetPositionX(), player->GetPositionY(), player->GetPositionZ(),
            player->GetOrientation(), TELE_TO_NOT_LEAVE_TRANSPORT | TELE_TO_NOT_LEAVE_COMBAT | TELE_TO_NOT_UNSUMMON_PET);

    return false;
}

void AnticheatMgr::AllowServerMovement(Player* player, uint32 durationMs)
{
    Guard guard(m_lock);
    AnticheatPlayerState& state = m_players[player->GetGUIDLow()];
    uint32 const now = getMSTime();
    uint32 duration = durationMs + GRACE_EXTRA;

    // never shorten a window that is already open
    if (state.graceDuration)
    {
        uint32 const passed = getMSTimeDiff(state.graceStart, now);
        if (passed < state.graceDuration)
            duration = std::max(duration, state.graceDuration - passed);
    }

    state.graceStart = now;
    state.graceDuration = duration;
}

void AnticheatMgr::AllowKnockback(Player* player, float speedXY)
{
    Guard guard(m_lock);
    AnticheatPlayerState& state = m_players[player->GetGUIDLow()];
    state.knockbackStart = getMSTime();
    state.knockbackSpeed = fabs(speedXY);
}

void AnticheatMgr::WriteLog(Player* player, char const* reason, MovementInfo const& movementInfo, float value, float allowed)
{
    FILE* file = fopen(m_logFile.c_str(), "a");
    if (!file)
        return;

    time_t const t = time(NULL);
    char date[32];
    strftime(date, sizeof(date), "%Y-%m-%d %H:%M:%S", localtime(&t));

    fprintf(file, "%s [%s] player=%s guid=%u account=%u map=%u zone=%u latency=%u from=(%.1f %.1f %.1f) to=(%.1f %.1f %.1f) value=%.1f allowed=%.1f\n",
        date, reason, player->GetName().c_str(), player->GetGUIDLow(), player->GetSession()->GetAccountId(),
        player->GetMapId(), player->GetZoneId(), player->GetSession()->GetLatency(),
        player->GetPositionX(), player->GetPositionY(), player->GetPositionZ(),
        movementInfo.pos.GetPositionX(), movementInfo.pos.GetPositionY(), movementInfo.pos.GetPositionZ(),
        value, allowed);
    fclose(file);
}

void AnticheatMgr::HandlePlayerLogin(Player* player)
{
    Guard guard(m_lock);
    AnticheatPlayerState& state = m_players[player->GetGUIDLow()];
    state = AnticheatPlayerState();
    state.wasAlive = player->isAlive();
    state.graceStart = getMSTime();
    state.graceDuration = DEATH_GRACE;
}

void AnticheatMgr::HandlePlayerLogout(Player* player)
{
    Guard guard(m_lock);
    m_players.erase(player->GetGUIDLow());
}

uint32 AnticheatMgr::GetTotalReports(uint32 lowGUID)
{
    Guard guard(m_lock);
    return m_players[lowGUID].totalReports;
}

float AnticheatMgr::GetAverage(uint32 lowGUID)
{
    Guard guard(m_lock);
    AnticheatPlayerState const& state = m_players[lowGUID];
    if (!state.totalReports)
        return 0.0f;
    uint32 const seconds = std::max<uint32>(getMSTimeDiff(state.firstReport, getMSTime()) / IN_MILLISECONDS, 1);
    return float(state.totalReports) / float(seconds);
}

uint32 AnticheatMgr::GetTypeReports(uint32 lowGUID, uint8 type)
{
    Guard guard(m_lock);
    return type < MAX_REPORT_TYPES ? m_players[lowGUID].typeReports[type] : 0;
}

void AnticheatMgr::AnticheatGlobalCommand(ChatHandler* handler)
{
    std::multimap<uint32, uint32> top; // reports -> guid
    {
        Guard guard(m_lock);
        for (PlayerStateMap::const_iterator it = m_players.begin(); it != m_players.end(); ++it)
            if (it->second.totalReports)
                top.insert(std::make_pair(it->second.totalReports, it->first));
    }

    if (top.empty())
    {
        handler->PSendSysMessage("No players found.");
        return;
    }

    uint32 count = 0;
    for (std::multimap<uint32, uint32>::reverse_iterator it = top.rbegin(); it != top.rend() && count < 10; ++it, ++count)
        if (Player* player = sObjectMgr->GetPlayerByLowGUID(it->second))
            handler->PSendSysMessage("Player: %s Total Reports: %u", player->GetName().c_str(), it->first);
}

void AnticheatMgr::AnticheatDeleteCommand(uint32 guid)
{
    Guard guard(m_lock);
    for (PlayerStateMap::iterator it = m_players.begin(); it != m_players.end(); ++it)
    {
        if (guid && it->first != guid)
            continue;

        it->second.totalReports = 0;
        it->second.windowCount = 0;
        for (uint8 i = 0; i < MAX_REPORT_TYPES; ++i)
            it->second.typeReports[i] = 0;
    }
}
