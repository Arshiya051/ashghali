/*
 * Server-side movement anticheat. See AnticheatMgr.h
 */

#include "AnticheatMgr.h"
#include "AnticheatScripts.h"
#include "Chat.h"
#include "Config.h"
#include "DatabaseEnv.h"
#include "Language.h"
#include "Log.h"
#include "Map.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "SpellAuras.h"
#include "SpellMgr.h"
#include "SpellAuraDefines.h"
#include "Timer.h"
#include "World.h"
#include "WorldSession.h"
#include <ace/Guard_T.h>
#include <cstdio>
#include <ctime>
#include <set>
#include <vector>

namespace
{
    // Limits, in milliseconds and yards
    uint32 const BUDGET_TIME       = 2000;  // lag that can be saved up
    uint32 const CLIENT_STEP_TIME  = 1000;  // a moving client reports every 500 ms
    uint32 const PEAK_SPEED_MEMORY = 3000;  // after a sprint/flight aura fades
    uint32 const GRACE_EXTRA       = 1000;  // after a server spline ends
    uint32 const KNOCKBACK_TIME    = 5000;
    uint32 const LOGIN_GRACE       = 5000;
    uint32 const FREEZE_SPELL      = 9454;
    uint32 const SPELL_MOVE_GRACE  = 2000;
    uint32 const SPEED_CHANGE_TIME = 4000;
    uint32 const CLOCK_WINDOW      = 30000;

    // sprint, dash, darkflight, roar, boss buffs: speed auras that run out
    bool HasTemporarySpeedBuff(Player* player)
    {
        AuraType const types[3] = { SPELL_AURA_MOD_INCREASE_SPEED, SPELL_AURA_MOD_SPEED_ALWAYS, SPELL_AURA_MOD_SPEED_NOT_STACK };
        for (uint8 i = 0; i < 3; ++i)
        {
            Unit::AuraEffectList const& effects = player->GetAuraEffectsByType(types[i]);
            for (Unit::AuraEffectList::const_iterator itr = effects.begin(); itr != effects.end(); ++itr)
            {
                int32 const duration = (*itr)->GetBase()->GetMaxDuration();
                if (duration > 0 && duration <= 60000 && (*itr)->GetAmount() > 0)
                    return true;
            }
        }
        return false;
    }
    float const STEP_SLACK         = 1.0f;
    float const BUDGET_SLACK       = 6.0f;
    float const GRACE_MAX_STEP     = 60.0f;
    float const GRACE_MAX_TRAVEL   = 120.0f;

    uint32 const MOVING_FLAGS = MOVEMENTFLAG_FORWARD | MOVEMENTFLAG_BACKWARD | MOVEMENTFLAG_STRAFE_LEFT |
        MOVEMENTFLAG_STRAFE_RIGHT | MOVEMENTFLAG_FALLING | MOVEMENTFLAG_FALLING_FAR | MOVEMENTFLAG_SWIMMING |
        MOVEMENTFLAG_ASCENDING | MOVEMENTFLAG_DESCENDING | MOVEMENTFLAG_FLYING;
    uint32 const FALL_FLAGS = MOVEMENTFLAG_FALLING | MOVEMENTFLAG_FALLING_FAR;

    typedef ACE_Guard<ACE_Thread_Mutex> Guard;

    struct FrozenEntry
    {
        uint32 guid;
        std::string reason;
        std::string date;
    };

    // one line per character: guid reason date time
    std::vector<FrozenEntry> ReadFrozen(std::string const& path)
    {
        std::vector<FrozenEntry> list;
        FILE* file = fopen(path.c_str(), "r");
        if (!file)
            return list;

        unsigned int guid = 0;
        char reason[64], day[16], clock[16];
        while (fscanf(file, "%u %63s %15s %15s", &guid, reason, day, clock) == 4)
        {
            FrozenEntry entry;
            entry.guid = guid;
            entry.reason = reason;
            entry.date = std::string(day) + " " + clock;
            list.push_back(entry);
        }
        fclose(file);
        return list;
    }

    void WriteFrozen(std::string const& path, std::vector<FrozenEntry> const& list)
    {
        FILE* file = fopen(path.c_str(), "w");
        if (!file)
            return;

        for (size_t i = 0; i < list.size(); ++i)
            fprintf(file, "%u %s %s\n", list[i].guid, list[i].reason.c_str(), list[i].date.c_str());
        fclose(file);
    }
}

AnticheatPlayerState::AnticheatPlayerState()
{
    memset(this, 0, sizeof(*this));
    moveBudget = BUDGET_SLACK;
    wasAlive = true;
}

AnticheatMgr::AnticheatMgr() : m_action(ANTICHEAT_BLOCK), m_kickThreshold(15), m_tolerance(1.10f), m_blockWallClip(true), m_freeze(true), m_freezeScore(4), m_exemptLevel(SEC_MODERATOR), m_logFile("Anticheat.log"), m_frozenFile("AnticheatFrozen.txt")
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
    m_tolerance = ConfigMgr::GetFloatDefault("Anticheat.SpeedTolerance", 1.10f);
    m_blockWallClip = ConfigMgr::GetBoolDefault("Anticheat.BlockWallClip", true);
    m_freeze = ConfigMgr::GetBoolDefault("Anticheat.Freeze", true);
    m_freezeScore = ConfigMgr::GetIntDefault("Anticheat.FreezeScore", 4);
    m_exemptLevel = ConfigMgr::GetIntDefault("Anticheat.ExemptGMLevel", SEC_MODERATOR);
    if (m_exemptLevel < SEC_MODERATOR)
        m_exemptLevel = SEC_MODERATOR;     // never exempt normal players
    if (m_tolerance < 1.0f)
        m_tolerance = 1.0f;

    std::string dir = ConfigMgr::GetStringDefault("LogsDir", "");
    if (!dir.empty() && dir[dir.size() - 1] != '/' && dir[dir.size() - 1] != '\\')
        dir += '/';
    m_logFile = dir + "Anticheat.log";
    m_frozenFile = dir + "AnticheatFrozen.txt";

    // proves which build and which settings are running
    if (FILE* file = fopen(m_logFile.c_str(), "a"))
    {
        fprintf(file, "Anticheat v10 loaded: Enable=%d Action=%u Detections=%u SpeedTolerance=%.2f BlockWallClip=%d Freeze=%d ExemptGMLevel=%u\n",
            ConfigMgr::GetBoolDefault("Anticheat.Enable", true) ? 1 : 0, m_action,
            uint32(ConfigMgr::GetIntDefault("Anticheat.DetectionsEnabled", 2047)), m_tolerance, m_blockWallClip ? 1 : 0, m_freeze ? 1 : 0, m_exemptLevel);
        fclose(file);
    }
}

void AnticheatMgr::StartScripts()
{
    new AnticheatScripts();
}

bool AnticheatMgr::CheckMovement(Player* player, MovementInfo const& movementInfo, uint32 rawFlags, uint16 opcode)
{
    if (!sWorld->getBoolConfig(CONFIG_ANTICHEAT_ENABLE))
        return true;

    uint32 const detections = sWorld->getIntConfig(CONFIG_ANTICHEAT_DETECTIONS_ENABLED);
    Map* map = player->GetMap();
    uint32 const phase = player->GetPhaseMask();
    float const x = movementInfo.pos.GetPositionX();
    float const y = movementInfo.pos.GetPositionY();
    float const z = movementInfo.pos.GetPositionZ();
    float const oldX = player->GetPositionX();
    float const oldY = player->GetPositionY();
    float const oldZ = player->GetPositionZ();
    float const distance = player->GetExactDist2d(x, y);
    float const climb = z - oldZ;

    // Facts from the server's own map files, gathered before taking the lock
    bool const serverWater = map->IsInWater(x, y, z) || map->IsInWater(oldX, oldY, oldZ) || map->IsInWater(x, y, z - 1.5f);
    bool const fallingNow = (rawFlags & FALL_FLAGS) != 0;
    bool const onSurface = !(rawFlags & (FALL_FLAGS | MOVEMENTFLAG_SWIMMING | MOVEMENTFLAG_FLYING));
    float const ground = map->GetHeight(phase, x, y, z + 2.0f, true, 200.0f);
    bool const groundKnown = ground > INVALID_HEIGHT;
    bool const onGround = groundKnown && z - ground < 3.0f;
    bool const deepUnder = onSurface && map->IsUnderWater(x, y, z + 2.5f);
    bool const onWaterSurface = onSurface && serverWater && !map->IsUnderWater(x, y, z + 0.5f) && groundKnown && z - ground > 3.0f;
    bool const instanced = map->IsDungeon(); // platforms made of game objects are not in the map files
    bool const throughWall = (detections & WALL_CLIP_DETECTION) && distance > 0.5f && distance < GRACE_MAX_STEP &&
        !map->isInLineOfSight(oldX, oldY, oldZ + 1.2f, x, y, z + 1.2f, phase) &&
        !map->isInLineOfSight(oldX, oldY, oldZ + 2.2f, x, y, z + 2.2f, phase);

    // Frozen (by the anticheat or by .freeze): nothing but standing or falling is accepted
    if (player->HasAura(FREEZE_SPELL) && uint32(player->GetSession()->GetSecurity()) < m_exemptLevel)
    {
        if (distance <= 0.5f && climb <= 0.5f)
            return true;

        {
            Guard guard(m_lock);
            m_players[player->GetGUIDLow()].ownTeleport = true;
        }
        player->TeleportTo(player->GetMapId(), oldX, oldY, oldZ, player->GetOrientation(),
            TELE_TO_NOT_LEAVE_TRANSPORT | TELE_TO_NOT_LEAVE_COMBAT | TELE_TO_NOT_UNSUMMON_PET);
        return false;
    }

    char const* freezeReason = NULL;
    bool kick = false, sendBack = false, toSafe = false, applyFall = false;
    float safeX = 0.0f, safeY = 0.0f, safeZ = 0.0f, fallFrom = 0.0f;
    {
        Guard guard(m_lock);
        AnticheatPlayerState& state = m_players[player->GetGUIDLow()];
        uint32 const now = getMSTime();
        bool const alive = player->isAlive();

        // Movement the server does not judge: staff, taxi, vehicle, boat/elevator, possession
        if (uint32(player->GetSession()->GetSecurity()) >= m_exemptLevel || player->isInFlight() ||
            player->GetVehicle() || player->GetTransport() || movementInfo.t_guid || player->m_mover != player)
        {
            state.graceStart = now;
            state.graceDuration = GRACE_EXTRA;
            state.lastPacket = 0;
            state.prevClientTime = 0;
            state.airKnown = state.fell = state.safeKnown = state.inAir = false;
            state.rootedSince = state.knockbackSent = 0;
            return true;
        }

        if (alive != state.wasAlive)
        {
            state.wasAlive = alive;
            state.aliveChanged = now;
        }

        bool const canFly = player->HasAuraType(SPELL_AURA_FLY) ||
            player->HasAuraType(SPELL_AURA_MOD_INCREASE_FLIGHT_SPEED) ||
            player->HasAuraType(SPELL_AURA_MOD_INCREASE_MOUNTED_FLIGHT_SPEED);
        uint32 const latency = player->GetSession()->GetLatency();

        if (canFly)
            state.flyGrant = now;
        if (player->HasAuraType(SPELL_AURA_HOVER))
            state.hoverGrant = now;
        if (player->HasAuraType(SPELL_AURA_WATER_WALK) || player->HasAuraType(SPELL_AURA_GHOST) || !alive ||
            (state.aliveChanged && getMSTimeDiff(state.aliveChanged, now) < LOGIN_GRACE))
            state.waterWalkGrant = now;

        uint32 const memory = 3000 + latency;
        bool const mayFly = state.flyGrant && getMSTimeDiff(state.flyGrant, now) < memory;
        bool const mayHover = state.hoverGrant && getMSTimeDiff(state.hoverGrant, now) < memory;
        bool const mayWaterWalk = state.waterWalkGrant && getMSTimeDiff(state.waterWalkGrant, now) < memory;

        // Speed as the server knows it. Covers mounts, sprint, dash, ghost, forms, auras.
        float speed = std::max(player->GetSpeed(MOVE_RUN), player->GetSpeed(MOVE_SWIM));
        if (mayFly)
            speed = std::max(speed, player->GetSpeed(MOVE_FLIGHT));
        if (speed >= state.peakSpeed || getMSTimeDiff(state.peakTime, now) > PEAK_SPEED_MEMORY)
        {
            state.peakSpeed = speed;
            state.peakTime = now;
        }
        speed = state.peakSpeed;

        if (state.knockbackStart && getMSTimeDiff(state.knockbackStart, now) > KNOCKBACK_TIME)
            state.knockbackStart = 0;
        if (state.knockbackStart)
            speed = std::max(speed, state.knockbackSpeed);

        // A speed spell or a server speed change gets more room
        bool const speedChanged = state.speedChangeTime && getMSTimeDiff(state.speedChangeTime, now) < SPEED_CHANGE_TIME + latency;
        float tolerance = m_tolerance;
        if (speedChanged)
            tolerance = std::max(tolerance, 1.5f);
        else if (HasTemporarySpeedBuff(player))
            tolerance = std::max(tolerance, 1.35f);

        bool const speedSpell = speedChanged || HasTemporarySpeedBuff(player);

        // Limit 1, server clock: a faked client time changes nothing
        uint32 const elapsed = state.lastPacket ? std::min(getMSTimeDiff(state.lastPacket, now), BUDGET_TIME) : BUDGET_TIME;
        state.lastPacket = now;
        float const budgetCap = speed * tolerance * BUDGET_TIME / 1000.0f + BUDGET_SLACK;
        state.moveBudget = std::min(state.moveBudget + speed * tolerance * elapsed / 1000.0f, budgetCap);

        // Limit 2, one step: from the previous packet to this one. A standing client can not be somewhere else.
        uint32 stepTime = CLIENT_STEP_TIME;
        if (state.prevClientTime)
        {
            if (!(state.prevFlags & MOVING_FLAGS))
                stepTime = 0;
            else
                stepTime = movementInfo.time > state.prevClientTime ?
                    std::min(movementInfo.time - state.prevClientTime, CLIENT_STEP_TIME) : 0;
        }
        float const stepLimit = speed * tolerance * stepTime / 1000.0f + STEP_SLACK;

        bool const grace = state.graceDuration && getMSTimeDiff(state.graceStart, now) < state.graceDuration;
        bool const prevFalling = (state.prevFlags & FALL_FLAGS) != 0;
        bool const swimming = serverWater;
        bool const excused = grace || state.knockbackStart;
        bool const airAllowed = excused || mayFly || mayHover || serverWater;

        if (player->HasAuraType(SPELL_AURA_MOD_ROOT) || player->HasAuraType(SPELL_AURA_MOD_STUN))
        {
            if (!state.rootedSince)
                state.rootedSince = now;
        }
        else
            state.rootedSince = 0;

        if (opcode == CMSG_MOVE_KNOCK_BACK_ACK)
            state.knockbackSent = 0;
        if (opcode != MSG_MOVE_JUMP && (opcode == MSG_MOVE_FALL_LAND || !fallingNow || swimming || mayFly))
            state.inAir = false;

        int32 report = -1;
        char const* reason = NULL;
        float value = 0.0f, allowed = 0.0f;

        #define DETECT(type, why, shown) { report = type; reason = why; value = shown; }

        bool const badFlags =
            ((rawFlags & (MOVEMENTFLAG_FLYING | MOVEMENTFLAG_CAN_FLY)) && !mayFly) ||
            ((rawFlags & MOVEMENTFLAG_HOVER) && !mayHover) ||
            (!instanced && (rawFlags & (MOVEMENTFLAG_DISABLE_GRAVITY | MOVEMENTFLAG_DISABLE_COLLISION)) && !mayFly && !mayHover);
        bool const fakeSwim = !instanced && (rawFlags & MOVEMENTFLAG_SWIMMING) && !serverWater && !mayFly && !mayHover;

        if ((detections & FLY_HACK_DETECTION) && badFlags)
        {
            DETECT(FLY_FLAG_REPORT, "IllegalFlags", float(rawFlags))
            toSafe = true;
        }
        else if (Confirm(state, FLY_FLAG_REPORT, (detections & FLY_HACK_DETECTION) && fakeSwim, 2))
        {
            DETECT(FLY_FLAG_REPORT, "FakeSwim", 0.0f)
            toSafe = true;
        }
        else if ((detections & WALK_WATER_HACK_DETECTION) && (rawFlags & MOVEMENTFLAG_WATERWALKING) && !mayWaterWalk && !mayFly && !mayHover)
        {
            DETECT(WALK_WATER_HACK_REPORT, "WaterWalk", 0.0f)
            toSafe = true;
        }

        if (report >= 0)
        {
        }
        else if (grace)
        {
            // a spell or boss moves the player: more room, but not unlimited
            if ((detections & SPEED_HACK_DETECTION) && (distance > GRACE_MAX_STEP || state.graceTravel + distance > GRACE_MAX_TRAVEL))
                DETECT(SPEED_HACK_REPORT, "Teleport", distance)
            else
            {
                state.graceTravel += distance;
                if (distance > stepLimit && getMSTimeDiff(state.lastExcuseLog, now) >= 5000)
                {
                    state.lastExcuseLog = now;
                    WriteLog(player, "Excused:SpellOrBoss", movementInfo, distance, stepLimit);
                }
            }
        }
        else
        {
            bool const waterWalk = !mayWaterWalk && !mayFly && !mayHover &&
                ((rawFlags & MOVEMENTFLAG_WATERWALKING) || (onWaterSurface && distance > 0.5f));
            // not falling down and nothing under the feet
            bool const floating = !airAllowed && groundKnown && z - ground > 4.0f && distance > 0.7f && climb > -0.15f;

            if ((detections & SPEED_HACK_DETECTION) && (distance > stepLimit && !state.knockbackStart))
            {
                DETECT(SPEED_HACK_REPORT, distance > stepLimit * 2.0f ? "Teleport" : "Speed", distance)
                allowed = stepLimit;
            }
            else if ((detections & SPEED_HACK_DETECTION) && distance > state.moveBudget)
            {
                DETECT(SPEED_HACK_REPORT, "Speed", distance)
                allowed = state.moveBudget;
            }
            else if ((detections & SPEED_HACK_DETECTION) && !excused && !swimming && !mayFly &&
                (climb > distance * 1.6f + 3.0f || (-climb > distance * 2.0f + 8.0f && !fallingNow && !prevFalling)))
            {
                DETECT(SPEED_HACK_REPORT, "VerticalTeleport", climb)
                toSafe = true;
            }
            else if ((detections & IGNORE_CONTROL_DETECTION) && !state.knockbackStart && !fallingNow &&
                state.rootedSince && getMSTimeDiff(state.rootedSince, now) > 1000 + latency && distance > 1.0f)
                DETECT(IGNORE_CONTROL_REPORT, "MoveWhileRooted", distance)
            else if ((detections & DOUBLE_JUMP_DETECTION) && opcode == MSG_MOVE_JUMP && state.inAir && !excused && !swimming && !mayFly)
                DETECT(JUMP_HACK_REPORT, "DoubleJump", 0.0f)
            else if (!excused)
            {
                if ((detections & FLY_HACK_DETECTION) && !airAllowed && state.airKnown && z - state.airBaseZ > 5.0f)
                {
                    DETECT(FLY_HACK_REPORT, "FlyUp", z - state.airBaseZ)
                    toSafe = true;
                }
                else if (Confirm(state, HOVER_REPORT, (detections & HOVER_DETECTION) && floating, 3))
                {
                    if (instanced)
                        Suspect(state, player, HOVER_REPORT, "Hover/AirWalk", movementInfo, z - ground);
                    else
                    {
                        DETECT(HOVER_REPORT, "Hover/AirWalk", z - ground)
                        toSafe = true;
                    }
                }
                else if (Confirm(state, WALK_WATER_HACK_REPORT, (detections & WALK_WATER_HACK_DETECTION) && waterWalk, 2))
                {
                    DETECT(WALK_WATER_HACK_REPORT, "WaterWalk", 0.0f)
                    toSafe = true;
                }
                else if (Confirm(state, UNDERWATER_WALK_REPORT, (detections & UNDERWATER_WALK_DETECTION) && deepUnder && alive && distance > 0.5f, 3))
                    DETECT(UNDERWATER_WALK_REPORT, "NoWater", 0.0f)
                else if ((detections & CLIMB_DETECTION) && onSurface && !serverWater && !mayFly && opcode != MSG_MOVE_FALL_LAND &&
                    distance > 0.7f && climb > 1.2f && climb > distance * 1.43f) // steeper than 55 degrees
                {
                    if (!state.suspectCount[CLIMB_HACK_REPORT] || getMSTimeDiff(state.suspectStart[CLIMB_HACK_REPORT], now) > 10000)
                    {
                        state.suspectStart[CLIMB_HACK_REPORT] = now;
                        state.suspectCount[CLIMB_HACK_REPORT] = 0;
                    }
                    if (++state.suspectCount[CLIMB_HACK_REPORT] >= 2)
                        DETECT(CLIMB_HACK_REPORT, "Climb", climb)
                }
            }

            if (report < 0 && throughWall && !state.knockbackStart && !speedSpell)
            {
                if (m_blockWallClip)
                    DETECT(WALL_CLIP_REPORT, "WallClip", distance)
                else
                    Suspect(state, player, WALL_CLIP_REPORT, "WallClip", movementInfo, distance);
            }
        }

        #undef DETECT

        bool const blocked = report >= 0 && m_action != ANTICHEAT_LOG_ONLY;

        if (report >= 0)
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
        }

        // Collect evidence: certain cheats count double, one point per half second at most
        bool const bossFight = instanced && player->isInCombat();

        bool const certain = report == FLY_FLAG_REPORT || report == FLY_HACK_REPORT || report == HOVER_REPORT ||
            report == WALK_WATER_HACK_REPORT || report == IGNORE_CONTROL_REPORT ||
            (report == SPEED_HACK_REPORT && distance > std::max(40.0f, allowed * 3.0f));
        // Map geometry is not reliable enough to freeze on, and while a speed spell
        // runs only certain cheats count
        // no spell produces twice the allowed distance
        bool const gross = report == SPEED_HACK_REPORT && allowed > 0.0f && distance > allowed * 2.0f + 2.0f;
        bool const impossible = report == FLY_FLAG_REPORT || report == WALK_WATER_HACK_REPORT;
        bool const countsForFreeze = report != WALL_CLIP_REPORT && (certain || gross || !speedSpell) &&
            (!bossFight || impossible);

        if (blocked && m_freeze && countsForFreeze && (!state.lastScore || getMSTimeDiff(state.lastScore, now) >= 500))
        {
            if (!state.score || getMSTimeDiff(state.scoreStart, now) > 60000)
            {
                state.score = 0;
                state.scoreStart = now;
            }
            state.lastScore = now;

            state.score += certain ? 2 : 1;

            if (state.score >= m_freezeScore)
            {
                freezeReason = reason;
                state.score = 0;
                WriteLog(player, "Freeze", movementInfo, value, allowed);
            }
        }

        // the next step is measured from this packet (a sent back client continues from the old spot)
        state.prevFlags = rawFlags;
        state.prevClientTime = movementInfo.time;

        if (blocked)
        {
            sendBack = true;
            state.lastSendBack = now;
            state.ownTeleport = true;   // keeps fall and air data through our own teleport

            if (toSafe && state.safeKnown && state.safeMap == player->GetMapId() &&
                player->GetExactDist2d(state.safeX, state.safeY) < 150.0f)
            {
                safeX = state.safeX;
                safeY = state.safeY;
                safeZ = state.safeZ;
                state.airBaseZ = safeZ;
                state.fell = false;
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
        else
        {
            // only accepted packets move the reference points
            state.moveBudget = std::max(state.moveBudget - distance, 0.0f);
            if (opcode == MSG_MOVE_JUMP)
                state.inAir = true;

            if (airAllowed || onGround || !state.airKnown)
            {
                state.airBaseZ = z;
                state.airKnown = true;
            }
            else
                state.airBaseZ = std::min(state.airBaseZ, z);

            if (onGround && !fallingNow && !state.streak[FLY_FLAG_REPORT])
            {
                state.safeX = x;
                state.safeY = y;
                state.safeZ = z;
                state.safeMap = player->GetMapId();
                state.safeKnown = true;
            }

            // Fall damage from the height the server saw, even if the client "stopped" falling
            if (excused || mayFly || mayHover || serverWater || player->HasAuraType(SPELL_AURA_FEATHER_FALL))
                state.fell = false;
            else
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
        }

        // the knockback ends AFTER its landing packet was judged
        if (opcode == MSG_MOVE_FALL_LAND && state.knockbackStart && getMSTimeDiff(state.knockbackStart, now) > 100)
            state.knockbackStart = 0;

        // Modified client: its clock runs faster than the server clock (time based speed hacks)
        if (detections & SPEED_HACK_DETECTION)
        {
            if (!state.clockServer || movementInfo.time < state.clockClient)
            {
                state.clockServer = now;
                state.clockClient = movementInfo.time;
                state.clockStrikes = 0;
            }
            else if (getMSTimeDiff(state.clockServer, now) >= CLOCK_WINDOW)
            {
                float const ratio = float(movementInfo.time - state.clockClient) / float(getMSTimeDiff(state.clockServer, now));
                // two windows in a row, so one lag spike is not enough
                state.clockStrikes = ratio > 1.15f ? state.clockStrikes + 1 : 0;
                state.clockServer = now;
                state.clockClient = movementInfo.time;
                if (state.clockStrikes >= 2)
                {
                    state.clockStrikes = 0;
                    ++state.totalReports;
                    ++state.typeReports[CLOCK_HACK_REPORT];
                    WriteLog(player, "ClockHack", movementInfo, ratio, 1.0f);
                    if (m_freeze && m_action != ANTICHEAT_LOG_ONLY)
                        freezeReason = "ClockHack";
                }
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
    }

    // Outside the lock: these call back into server code
    if (fallFrom > 0.0f)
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

    if (freezeReason && !kick)
        Freeze(player, freezeReason);

    return !sendBack;
}

void AnticheatMgr::Freeze(Player* player, char const* reason)
{
    player->setFaction(35);
    player->CombatStop();
    if (player->IsNonMeleeSpellCasted(true))
        player->InterruptNonMeleeSpells(true);
    player->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
    player->UnsummonPetTemporaryIfAny();

    if (SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(FREEZE_SPELL))
        Aura::TryRefreshStackOrCreate(spellInfo, MAX_EFFECT_MASK, player, player);

    player->SaveToDB();     // the freeze survives a relog
    RememberFrozen(player, reason);

    std::string const text = std::string("Anticheat froze ") + player->GetName() + " (" + reason +
        "). Check the player, then use .unfreeze " + player->GetName();
    sWorld->SendGMText(LANG_GM_BROADCAST, text.c_str());
}

void AnticheatMgr::RememberFrozen(Player* player, char const* reason)
{
    time_t const t = time(NULL);
    char date[32];
    strftime(date, sizeof(date), "%Y-%m-%d %H:%M", localtime(&t));

    Guard guard(m_lock);
    std::vector<FrozenEntry> list = ReadFrozen(m_frozenFile);
    for (size_t i = 0; i < list.size(); ++i)
        if (list[i].guid == player->GetGUIDLow())
        {
            list.erase(list.begin() + i);
            break;
        }

    FrozenEntry entry;
    entry.guid = player->GetGUIDLow();
    entry.reason = reason;
    entry.date = date;
    list.push_back(entry);
    WriteFrozen(m_frozenFile, list);
}

void AnticheatMgr::ShowFrozenPlayers(ChatHandler& handler, bool sayWhenEmpty)
{
    std::vector<FrozenEntry> list;
    {
        Guard guard(m_lock);
        list = ReadFrozen(m_frozenFile);
    }

    std::set<uint32> released;
    bool header = false;
    for (size_t i = 0; i < list.size(); ++i)
    {
        std::string name;
        bool online = false;
        if (Player* target = sObjectMgr->GetPlayerByLowGUID(list[i].guid))
        {
            if (target->HasAura(FREEZE_SPELL))
            {
                name = target->GetName().c_str();
                online = true;
            }
        }
        else if (QueryResult result = CharacterDatabase.PQuery("SELECT c.name FROM characters c "
            "INNER JOIN character_aura a ON a.guid = c.guid WHERE c.guid = %u AND a.spell = %u", list[i].guid, FREEZE_SPELL))
            name = result->Fetch()[0].GetString().c_str();

        if (name.empty())       // unfrozen or deleted: drop it from the list
        {
            released.insert(list[i].guid);
            continue;
        }

        if (!header)
        {
            handler.SendSysMessage("Anticheat: these characters are still frozen:");
            header = true;
        }
        handler.PSendSysMessage("- %s (%s): %s, %s. Use .unfreeze %s", name.c_str(), online ? "online" : "offline",
            list[i].reason.c_str(), list[i].date.c_str(), name.c_str());
    }

    if (!header && sayWhenEmpty)
        handler.SendSysMessage("Anticheat: no character is waiting for a GM.");

    if (released.empty())
        return;

    Guard guard(m_lock);
    std::vector<FrozenEntry> current = ReadFrozen(m_frozenFile), kept;
    for (size_t i = 0; i < current.size(); ++i)
        if (!released.count(current[i].guid))
            kept.push_back(current[i]);
    WriteFrozen(m_frozenFile, kept);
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
    uint32 duration = durationMs + GRACE_EXTRA + player->GetSession()->GetLatency();

    // never shorten a window that is already open
    if (state.graceDuration)
    {
        uint32 const passed = getMSTimeDiff(state.graceStart, now);
        if (passed < state.graceDuration)
            duration = std::max(duration, state.graceDuration - passed);
    }

    state.graceStart = now;
    state.graceDuration = duration;
    state.graceTravel = 0.0f;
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

    AnticheatPlayerState& state = it->second;
    if (state.ownTeleport)
    {
        state.ownTeleport = false;
        return;
    }

    // a real teleport: old positions mean nothing now
    state.prevClientTime = 0;
    state.prevFlags = 0;
    state.fell = state.inAir = state.airKnown = state.safeKnown = false;
}

void AnticheatMgr::HandleTeleportDone(Player* player)
{
    {
        Guard guard(m_lock);
        PlayerStateMap::iterator it = m_players.find(player->GetGUIDLow());
        // no grace after our own "send back", or every cheat attempt would open a window
        if (it == m_players.end() ||
            (it->second.lastSendBack && getMSTimeDiff(it->second.lastSendBack, getMSTime()) < 3000 + player->GetSession()->GetLatency()))
            return;
        it->second.prevClientTime = 0;
        it->second.clockServer = 0;
    }
    AllowServerMovement(player, SPELL_MOVE_GRACE);

    // after an arrival only normal movement is expected: a few seconds at the player's own speed
    float const speed = player->GetSpeed(player->HasAuraType(SPELL_AURA_MOD_INCREASE_MOUNTED_FLIGHT_SPEED) ? MOVE_FLIGHT : MOVE_RUN);
    Guard guard(m_lock);
    m_players[player->GetGUIDLow()].graceTravel = std::max(GRACE_MAX_TRAVEL - speed * 4.0f, 0.0f);
}

void AnticheatMgr::AllowSpeedChange(Player* player)
{
    Guard guard(m_lock);
    m_players[player->GetGUIDLow()].speedChangeTime = getMSTime();
}

void AnticheatMgr::WriteLog(Player* player, char const* reason, MovementInfo const& movementInfo, float value, float allowed)
{
    FILE* file = fopen(m_logFile.c_str(), "a");
    if (!file)
        return;

    time_t const t = time(NULL);
    char date[32];
    strftime(date, sizeof(date), "%Y-%m-%d %H:%M:%S", localtime(&t));

    fprintf(file, "%s [%s] player=%s guid=%u account=%u map=%u zone=%u latency=%u from=(%.1f %.1f %.1f) to=(%.1f %.1f %.1f) value=%.1f allowed=%.1f speed=%.1f combat=%d\n",
        date, reason, player->GetName().c_str(), player->GetGUIDLow(), player->GetSession()->GetAccountId(),
        player->GetMapId(), player->GetZoneId(), player->GetSession()->GetLatency(),
        player->GetPositionX(), player->GetPositionY(), player->GetPositionZ(),
        movementInfo.pos.GetPositionX(), movementInfo.pos.GetPositionY(), movementInfo.pos.GetPositionZ(),
        value, allowed, player->GetSpeed(MOVE_RUN), player->isInCombat() ? 1 : 0);
    fclose(file);
}

void AnticheatMgr::HandlePlayerLogin(Player* player)
{
    if (player->GetSession()->GetSecurity() >= SEC_MODERATOR && uint32(player->GetSession()->GetSecurity()) >= m_exemptLevel)
    {
        ChatHandler handler(player->GetSession());
        ShowFrozenPlayers(handler, false);
    }

    if (uint32(player->GetSession()->GetSecurity()) >= m_exemptLevel)
        if (FILE* file = fopen(m_logFile.c_str(), "a"))
        {
            fprintf(file, "%s is a GM account: movement is NOT checked\n", player->GetName().c_str());
            fclose(file);
        }

    Guard guard(m_lock);
    AnticheatPlayerState& state = m_players[player->GetGUIDLow()];
    state = AnticheatPlayerState();
    state.wasAlive = player->isAlive();
    state.graceStart = getMSTime();
    state.graceDuration = LOGIN_GRACE;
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
