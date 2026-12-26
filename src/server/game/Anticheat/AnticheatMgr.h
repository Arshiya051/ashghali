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
    JUMP_HACK_REPORT,           // unused, kept for .anticheat player output
    TELEPORT_PLANE_HACK_REPORT, // unused
    CLIMB_HACK_REPORT,          // unused
    MAX_REPORT_TYPES
};

enum DetectionTypes
{
    SPEED_HACK_DETECTION      = 1,
    FLY_HACK_DETECTION        = 2,
    WALK_WATER_HACK_DETECTION = 4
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

    uint32 lastPacket;      // server time of the last packet, 0 = none yet
    float  moveBudget;      // yards the player may still move horizontally
    float  climbBudget;     // yards the player may still move upwards
    float  peakSpeed;       // highest server speed in the last few seconds
    uint32 peakTime;
    uint32 graceStart;
    uint32 graceDuration;
    float  knockbackSpeed;
    uint32 knockbackStart;
    bool   wasAlive;
    uint32 aliveChanged;
    uint32 lastLog;
    uint32 windowStart;     // violation window for kicking
    uint32 windowCount;
    uint32 firstReport;
    uint32 totalReports;
    uint32 typeReports[MAX_REPORT_TYPES];
};

class AnticheatMgr
{
    public:
        static AnticheatMgr* instance();

        void LoadConfig();
        void StartScripts();

        // Returns false when the packet must be thrown away (player was sent back).
        bool CheckMovement(Player* player, MovementInfo const& movementInfo);

        // Server initiated movement
        void AllowServerMovement(Player* player, uint32 durationMs);
        void AllowKnockback(Player* player, float speedXY);

        void HandlePlayerLogin(Player* player);
        void HandlePlayerLogout(Player* player);

        // Used by the .anticheat commands
        uint32 GetTotalReports(uint32 lowGUID);
        float GetAverage(uint32 lowGUID);
        uint32 GetTypeReports(uint32 lowGUID, uint8 type);
        void AnticheatGlobalCommand(ChatHandler* handler);
        void AnticheatDeleteCommand(uint32 guid);

    private:
        AnticheatMgr();

        void WriteLog(Player* player, char const* reason, MovementInfo const& movementInfo, float value, float allowed);

        typedef std::map<uint32, AnticheatPlayerState> PlayerStateMap;
        PlayerStateMap m_players;
        ACE_Thread_Mutex m_lock;    // maps are updated by several threads

        uint32 m_action;
        uint32 m_kickThreshold;
        float m_tolerance;
        std::string m_logFile;
};

#define sAnticheatMgr AnticheatMgr::instance()

#endif
