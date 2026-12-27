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
#include "Opcodes.h"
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
    aliveChanged(0), lastLog(0), windowStart(0), windowCount(0), firstReport(0), totalReports(0),
    inAir(false), falling(false), fallTopZ(0.0f), rootedSince(0), knockbackSent(0),
    flyGrant(0), hoverGrant(0), waterWalkGrant(0), airBaseZ(0.0f), airKnown(false), fell(false),
    safeX(0.0f), safeY(0.0f), safeZ(0.0f), safeMap(0), safeTime(0)
{
    for (uint8 i = 0; i < MAX_REPORT_TYPES; ++i)
        typeReports[i] = suspectStart[i] = suspectCount[i] = 0;
    for (uint8 i = 0; i < MAX_REPORT_TYPES; ++i)
        streak[i] = 0;
}

AnticheatMgr::AnticheatMgr() : m_action(ANTICHEAT_BLOCK), m_kickThreshold(15), m_tolerance(1.25f), m_blockWallClip(false), m_logFile("Anticheat.log")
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
    m_blockWallClip = ConfigMgr::GetBoolDefault("Anticheat.BlockWallClip", false);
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

bool AnticheatMgr::CheckMovement(Player* player, MovementInfo const& movementInfo, uint32 rawFlags, uint16 opcode)
{
    if (!sWorld->getBoolConfig(CONFIG_ANTICHEAT_ENABLE))
        return true;

    bool kick = false;
    bool sendBack = false;
    uint32 const detections = sWorld->getIntConfig(CONFIG_ANTICHEAT_DETECTIONS_ENABLED);

    // Map queries are done before taking the lock
    Map* map = player->GetMap();
    float const x = movementInfo.pos.GetPositionX();
    float const y = movementInfo.pos.GetPositionY();
    float const z = movementInfo.pos.GetPositionZ();
    float const oldX = player->GetPositionX();
    float const oldY = player->GetPositionY();
    float const oldZ = player->GetPositionZ();
    float const distance = player->GetExactDist2d(x, y);
    float const climb = z - oldZ;
    bool const inWater = map->IsInWater(x, y, z) || map->IsInWater(oldX, oldY, oldZ);
    bool const onSurface = !(rawFlags & (MOVEMENTFLAG_FALLING | MOVEMENTFLAG_FALLING_FAR | MOVEMENTFLAG_SWIMMING | MOVEMENTFLAG_FLYING));
    bool const deepUnder = onSurface && map->IsUnderWater(x, y, z + 2.5f);
    float const ground = map->GetHeight(player->GetPhaseMask(), x, y, z + 2.0f, true, 200.0f);
    bool const groundKnown = ground > INVALID_HEIGHT;
    bool const onGround = groundKnown && z - ground < 3.0f;
    bool const serverWater = inWater || map->IsInWater(x, y, z - 1.5f);
    // standing on the surface of deep water
    bool const onWaterSurface = onSurface && serverWater && !map->IsUnderWater(x, y, z + 0.5f) && groundKnown && z - ground > 3.0f;
    bool const instanced = map->IsDungeon(); // platforms made of game objects are not in the map files
    bool const blocked = (detections & WALL_CLIP_DETECTION) && distance > 3.0f && distance < 40.0f &&
        !map->isInLineOfSight(oldX, oldY, oldZ + 2.0f, x, y, z + 2.0f, player->GetPhaseMask());
    float fallFrom = 0.0f;          // >0: apply fall damage from this height
    bool applyFall = false;         // the client never sent the landing packet
    bool toSafe = false;
    float safeX = 0.0f, safeY = 0.0f, safeZ = 0.0f;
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
            state.inAir = state.falling = false;
            state.rootedSince = state.knockbackSent = 0;
            state.airKnown = state.fell = false;
            state.safeTime = 0;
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

        bool const grace = state.graceDuration && getMSTimeDiff(state.graceStart, now) < state.graceDuration;
        bool const justDied = state.aliveChanged && getMSTimeDiff(state.aliveChanged, now) < DEATH_GRACE;
        uint32 const latency = player->GetSession()->GetLatency();
        bool const fallingNow = (rawFlags & (MOVEMENTFLAG_FALLING | MOVEMENTFLAG_FALLING_FAR)) != 0;
        bool const swimOrFly = (rawFlags & (MOVEMENTFLAG_SWIMMING | MOVEMENTFLAG_FLYING)) != 0 || inWater || canFly;

        // Landing / leaving the air
        if (opcode == MSG_MOVE_FALL_LAND || swimOrFly || !fallingNow || state.knockbackStart)
            if (opcode != MSG_MOVE_JUMP)
                state.inAir = false;

        // Root and stun, with time for the client to receive them
        if (player->HasAuraType(SPELL_AURA_MOD_ROOT) || player->HasAuraType(SPELL_AURA_MOD_STUN))
        {
            if (!state.rootedSince)
                state.rootedSince = now;
        }
        else
            state.rootedSince = 0;

        if (opcode == CMSG_MOVE_KNOCK_BACK_ACK)
            state.knockbackSent = 0;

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
        else if ((detections & IGNORE_CONTROL_DETECTION) && !grace && !state.knockbackStart && !fallingNow &&
            state.rootedSince && getMSTimeDiff(state.rootedSince, now) > 1000 + latency && distance > 1.5f)
        {
            report = IGNORE_CONTROL_REPORT;
            reason = "MoveWhileRooted";
            value = distance;
        }
        else if ((detections & DOUBLE_JUMP_DETECTION) && opcode == MSG_MOVE_JUMP && state.inAir && !grace && !swimOrFly)
        {
            report = JUMP_HACK_REPORT;
            reason = "DoubleJump";
        }
        else if ((detections & FLY_HACK_DETECTION) && !grace && !canFly && !state.knockbackStart && !inWater &&
            climb > state.climbBudget)
        {
            report = FLY_HACK_REPORT;
            reason = "Fly/Height";
            toSafe = true;
            value = climb;
            allowed = state.climbBudget;
        }

        if (opcode == MSG_MOVE_JUMP && report < 0)
            state.inAir = true;

        bool const excused = grace || state.knockbackStart;

        if (canFly)
            state.flyGrant = now;
        if (player->HasAuraType(SPELL_AURA_HOVER))
            state.hoverGrant = now;
        if (player->HasAuraType(SPELL_AURA_WATER_WALK) || player->HasAuraType(SPELL_AURA_GHOST) || !alive || justDied)
            state.waterWalkGrant = now;

        uint32 const memory = 3000 + latency;
        bool const mayFly = state.flyGrant && getMSTimeDiff(state.flyGrant, now) < memory;
        bool const mayHover = state.hoverGrant && getMSTimeDiff(state.hoverGrant, now) < memory;
        bool const mayWaterWalk = state.waterWalkGrant && getMSTimeDiff(state.waterWalkGrant, now) < memory;
        bool const airAllowed = excused || mayFly || mayHover || serverWater;

        if (airAllowed || onGround || opcode == MSG_MOVE_FALL_LAND || !state.airKnown)
        {
            state.airBaseZ = z;
            state.airKnown = true;
        }
        else
            state.airBaseZ = std::min(state.airBaseZ, z);

        if (report < 0 && !excused)
        {
            // flags a normal client can not send without a server aura
            bool const badFlags =
                ((rawFlags & (MOVEMENTFLAG_FLYING | MOVEMENTFLAG_CAN_FLY)) && !mayFly) ||
                ((rawFlags & MOVEMENTFLAG_HOVER) && !mayHover) ||
                (!instanced && (rawFlags & (MOVEMENTFLAG_DISABLE_GRAVITY | MOVEMENTFLAG_DISABLE_COLLISION)) && !mayFly && !mayHover);
            bool const fakeSwim = !instanced && (rawFlags & MOVEMENTFLAG_SWIMMING) && !serverWater && !mayFly && !mayHover;
            bool const waterWalk = !mayWaterWalk && !mayFly && !mayHover &&
                ((rawFlags & MOVEMENTFLAG_WATERWALKING) || (onWaterSurface && distance > 1.0f));
            bool const airWalk = !airAllowed && !fallingNow && groundKnown && z - ground > 8.0f && distance > 1.0f && climb > -0.3f;

            if (Confirm(state, FLY_FLAG_REPORT, (detections & FLY_HACK_DETECTION) && (badFlags || fakeSwim), 3))
            {
                report = FLY_FLAG_REPORT;
                reason = fakeSwim ? "FakeSwim" : "IllegalFlags";
            }
            else if ((detections & FLY_HACK_DETECTION) && !airAllowed && z - state.airBaseZ > 6.0f)
            {
                report = FLY_HACK_REPORT;
                reason = "FlyUp";
                value = z - state.airBaseZ;
                toSafe = true;
            }
            else if (Confirm(state, WALK_WATER_HACK_REPORT, (detections & WALK_WATER_HACK_DETECTION) && waterWalk, 3))
            {
                report = WALK_WATER_HACK_REPORT;
                reason = "WaterWalk";
                toSafe = true;
            }
            else if (Confirm(state, UNDERWATER_WALK_REPORT, (detections & UNDERWATER_WALK_DETECTION) && deepUnder && alive && distance > 1.0f, 3))
            {
                report = UNDERWATER_WALK_REPORT;
                reason = "NoWater";
            }
            else if (Confirm(state, HOVER_REPORT, (detections & HOVER_DETECTION) && airWalk, 3))
            {
                if (!instanced)
                {
                    report = HOVER_REPORT;
                    reason = "Hover/AirWalk";
                    value = z - ground;
                    toSafe = true;
                }
                else
                    Suspect(state, player, HOVER_REPORT, "Hover/AirWalk", movementInfo, z - ground);
            }
            else if ((detections & CLIMB_DETECTION) && onSurface && !serverWater && !mayFly && opcode != MSG_MOVE_FALL_LAND &&
                distance > 1.0f && climb > 1.5f && climb > distance * 1.43f) // steeper than 55 degrees
            {
                // third steep step inside ten seconds
                if (!state.suspectCount[CLIMB_HACK_REPORT] || getMSTimeDiff(state.suspectStart[CLIMB_HACK_REPORT], now) > 10000)
                {
                    state.suspectStart[CLIMB_HACK_REPORT] = now;
                    state.suspectCount[CLIMB_HACK_REPORT] = 0;
                }
                if (++state.suspectCount[CLIMB_HACK_REPORT] >= 3)
                {
                    report = CLIMB_HACK_REPORT;
                    reason = "Climb";
                    value = climb;
                }
            }
            else if (blocked)
            {
                // corners can look like a wall: block only when configured
                if (m_blockWallClip)
                {
                    report = WALL_CLIP_REPORT;
                    reason = "WallClip";
                    value = distance;
                }
                else
                    Suspect(state, player, WALL_CLIP_REPORT, "WallClip", movementInfo, distance);
            }
        }

        // Fall damage from the height the server saw, even if the client "stopped" falling
        if (excused || mayFly || mayHover || serverWater || player->HasAuraType(SPELL_AURA_FEATHER_FALL))
        {
            state.fell = false;
        }
        else if (report < 0)
        {
            if (fallingNow)
            {
                if (!state.fell || z > state.fallTopZ)
                    state.fallTopZ = std::max(z, oldZ);
                state.fell = true;
            }
            if (state.fell && (opcode == MSG_MOVE_FALL_LAND || (!fallingNow && onGround)))
            {
                if ((detections & NO_FALL_DETECTION) && state.fallTopZ - z > 15.0f)
                {
                    fallFrom = state.fallTopZ;
                    applyFall = opcode != MSG_MOVE_FALL_LAND;
                    if (applyFall)
                        WriteLog(player, "NoFallDamage", movementInfo, state.fallTopZ - z, 0.0f);
                }
                state.fell = false;
            }
        }

        // Knockback that the client never confirmed
        if (state.knockbackSent && getMSTimeDiff(state.knockbackSent, now) > 4000 + latency)
        {
            state.knockbackSent = 0;
            if (detections & ANTI_KNOCKBACK_DETECTION)
            {
                ++state.totalReports;
                ++state.typeReports[ANTI_KNOCKBACK_REPORT];
                WriteLog(player, "Suspect:AntiKnockback", movementInfo, 0.0f, 0.0f);
            }
        }

        if (report < 0)
        {
            state.moveBudget = std::max(state.moveBudget - distance, 0.0f);
            if (climb > 0.0f)
                state.climbBudget = std::max(state.climbBudget - climb, 0.0f);

            if (onGround && !fallingNow && !state.streak[FLY_FLAG_REPORT])
            {
                state.safeX = x;
                state.safeY = y;
                state.safeZ = z;
                state.safeMap = player->GetMapId();
                state.safeTime = now;
            }
        }
        else
        {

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

            if (m_action != ANTICHEAT_LOG_ONLY)
            {
                sendBack = true;

                // cheats in the air or on water go back to solid ground
                if (toSafe && state.safeTime && state.safeMap == player->GetMapId() && getMSTimeDiff(state.safeTime, now) < 30000 &&
                    player->GetExactDist2d(state.safeX, state.safeY) < 100.0f)
                {
                    safeX = state.safeX;
                    safeY = state.safeY;
                    safeZ = state.safeZ;
                    state.airBaseZ = safeZ;
                }
                else
                    toSafe = false;

                if (m_action == ANTICHEAT_BLOCK_AND_KICK && m_kickThreshold && state.windowCount >= m_kickThreshold)
                {
                    kick = true;
                    state.windowCount = 0;
                    WriteLog(player, "Kick", movementInfo, value, allowed);
                }
            }
        }
    }

    // Outside the lock: these call back into server code
    if (fallFrom > 0.0f && !sendBack)
    {
        player->SetFallInformation(0, fallFrom);
        if (applyFall)
        {
            player->HandleFall(movementInfo);
            player->SetFallInformation(0, z);
        }
    }

    if (kick)
        player->GetSession()->KickPlayer("Anticheat");
    else if (sendBack)
        player->TeleportTo(player->GetMapId(), toSafe ? safeX : oldX, toSafe ? safeY : oldY, toSafe ? safeZ : oldZ,
            player->GetOrientation(), TELE_TO_NOT_LEAVE_TRANSPORT | TELE_TO_NOT_LEAVE_COMBAT | TELE_TO_NOT_UNSUMMON_PET);

    return !sendBack && !kick;
}

bool AnticheatMgr::Confirm(AnticheatPlayerState& state, ReportTypes type, bool condition, uint8 needed)
{
    if (!condition)
        state.streak[type] = 0;
    else if (state.streak[type] < needed)
        ++state.streak[type];

    return condition && state.streak[type] >= needed;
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
    state.knockbackSent = state.knockbackStart;
    state.inAir = false;
}

void AnticheatMgr::Suspect(AnticheatPlayerState& state, Player* player, ReportTypes type, char const* reason, MovementInfo const& movementInfo, float value)
{
    uint32 const now = getMSTime();
    if (!state.suspectCount[type] || getMSTimeDiff(state.suspectStart[type], now) > 10000)
    {
        state.suspectStart[type] = now;
        state.suspectCount[type] = 0;
    }

    // one log line when the third hit happens inside ten seconds
    if (++state.suspectCount[type] != 3)
        return;

    if (!state.totalReports)
        state.firstReport = now;
    ++state.totalReports;
    ++state.typeReports[type];
    WriteLog(player, (std::string("Suspect:") + reason).c_str(), movementInfo, value, 0.0f);
}

void AnticheatMgr::HandleTeleport(Player* player)
{
    Guard guard(m_lock);
    PlayerStateMap::iterator it = m_players.find(player->GetGUIDLow());
    if (it == m_players.end())
        return;

    it->second.fell = it->second.falling = it->second.inAir = it->second.airKnown = false;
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
