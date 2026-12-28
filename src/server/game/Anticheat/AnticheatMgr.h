/*
 * Server-side movement anticheat.
 *
 * Every client movement packet is compared with the position the SERVER holds for
 * the player and with the speed the SERVER gave him. Server teleports (portals,
 * GM commands, hearthstone, instant flight, boss mechanics) move the server
 * position first, so they never count as cheating. Server splines (charge, jump,
 * grip, fear, taxi) and knockbacks open a short grace window.
 */

#ifndef SC_ACMGR_H
#define SC_ACMGR_H

#include "Common.h"
#include <ace/Thread_Mutex.h>

class Player;
class ChatHandler;
class MovementInfo;

enum ReportTypes
{
    SPEED_HACK_REPORT = 0,      // speed and teleport
    FLY_HACK_REPORT,            // unexplained climbing / flying
    WALK_WATER_HACK_REPORT,
    JUMP_HACK_REPORT,           // double jump
    NO_FALL_REPORT,
    CLIMB_HACK_REPORT,
    IGNORE_CONTROL_REPORT,      // moving while rooted or stunned
    ANTI_KNOCKBACK_REPORT,
    HOVER_REPORT,               // walking on air
    WALL_CLIP_REPORT,
    UNDERWATER_WALK_REPORT,
    FLY_FLAG_REPORT,
    CLOCK_HACK_REPORT,
    MAX_REPORT_TYPES
};

enum DetectionTypes
{
    SPEED_HACK_DETECTION      = 1,
    FLY_HACK_DETECTION        = 2,
    WALK_WATER_HACK_DETECTION = 4,
    IGNORE_CONTROL_DETECTION  = 8,
    DOUBLE_JUMP_DETECTION     = 16,
    ANTI_KNOCKBACK_DETECTION  = 32,     // this and everything below: log only
    NO_FALL_DETECTION         = 64,
    HOVER_DETECTION           = 128,
    CLIMB_DETECTION           = 256,
    WALL_CLIP_DETECTION       = 512,
    UNDERWATER_WALK_DETECTION = 1024
};

enum AnticheatAction
{
    ANTICHEAT_LOG_ONLY       = 0,
    ANTICHEAT_BLOCK          = 1,
    ANTICHEAT_BLOCK_AND_KICK = 2
};

struct AnticheatPlayerState
{
    AnticheatPlayerState();

    uint32 lastPacket;          // server time of the last packet, 0 = none yet
    float  moveBudget;          // yards allowed by the server clock
    float  peakSpeed;           // highest server speed in the last few seconds
    uint32 peakTime;
    uint32 prevFlags;           // flags and client time of the previous packet
    uint32 prevClientTime;      // 0 = no previous packet
    uint32 graceStart, graceDuration;
    float  knockbackSpeed;
    uint32 knockbackStart, knockbackSent;
    uint32 rootedSince;
    bool   wasAlive;
    uint32 aliveChanged;
    bool   inAir;
    uint32 flyGrant, hoverGrant, waterWalkGrant;    // last time auras allowed it
    float  airBaseZ;            // height at which the player left solid ground
    bool   airKnown;
    bool   fell;
    float  fallTopZ;
    float  safeX, safeY, safeZ; // last accepted position on solid ground
    uint32 safeMap;
    bool   safeKnown;
    bool   ownTeleport;         // the running teleport is our own "send back"
    uint32 lastSendBack;        // when we last sent the player back
    float  graceTravel;         // distance covered inside the current grace window
    uint32 lastExcuseLog;
    uint32 lastLog, windowStart, windowCount, firstReport, totalReports;
    uint32 typeReports[MAX_REPORT_TYPES];
    uint32 suspectStart[MAX_REPORT_TYPES];
    uint32 suspectCount[MAX_REPORT_TYPES];
    uint8  streak[MAX_REPORT_TYPES];
    uint32 score, scoreStart, lastScore;    // evidence collected for the automatic freeze
    uint32 speedChangeTime;     // server changed a speed
    uint32 clockServer, clockClient;    // start of the client clock measurement, 0 = none
    uint8  clockStrikes;
};

class AnticheatMgr
{
    public:
        static AnticheatMgr* instance();

        void LoadConfig();
        void StartScripts();

        // Returns false when the packet must be thrown away (player was sent back).
        // rawFlags are the flags the client sent, before MovementInfo::Sanitize removed the illegal ones
        bool CheckMovement(Player* player, MovementInfo const& movementInfo, uint32 rawFlags, uint16 opcode);

        // Server initiated movement
        void AllowServerMovement(Player* player, uint32 durationMs);
        void AllowKnockback(Player* player, float speedXY);

        void HandleTeleportDone(Player* player);    // the client arrived after a server teleport
        void AllowSpeedChange(Player* player);
        void HandleTeleport(Player* player);   // forget fall and air data
        void HandlePlayerLogin(Player* player);
        void HandlePlayerLogout(Player* player);

        // Used by the .anticheat commands
        uint32 GetTotalReports(uint32 lowGUID);
        float GetAverage(uint32 lowGUID);
        uint32 GetTypeReports(uint32 lowGUID, uint8 type);
        void AnticheatGlobalCommand(ChatHandler* handler);
        void AnticheatDeleteCommand(uint32 guid);

        // Lists characters the anticheat froze and nobody has released yet
        void ShowFrozenPlayers(ChatHandler& handler, bool sayWhenEmpty);

    private:
        AnticheatMgr();

        // true once the condition was seen 'needed' packets in a row
        static bool Confirm(AnticheatPlayerState& state, ReportTypes type, bool condition, uint8 needed);
        // Logged after several hits, never blocks
        void Suspect(AnticheatPlayerState& state, Player* player, ReportTypes type, char const* reason, MovementInfo const& movementInfo, float value);
        // Same effect as the .freeze command, so .unfreeze and .listfreeze work on it
        void Freeze(Player* player, char const* reason);
        void RememberFrozen(Player* player, char const* reason);
        void WriteLog(Player* player, char const* reason, MovementInfo const& movementInfo, float value, float allowed);

        typedef std::map<uint32, AnticheatPlayerState> PlayerStateMap;
        PlayerStateMap m_players;
        ACE_Thread_Mutex m_lock;    // maps are updated by several threads

        uint32 m_action;
        uint32 m_kickThreshold;
        float m_tolerance;
        bool m_blockWallClip;
        bool m_freeze;
        uint32 m_freezeScore;
        uint32 m_exemptLevel;
        std::string m_logFile;
        std::string m_frozenFile;   // survives restarts
};

#define sAnticheatMgr AnticheatMgr::instance()

#endif
