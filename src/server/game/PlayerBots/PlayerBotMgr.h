/*
 * PlayerBots for TrinityCore based WoW 4.3.4 (15595) cores.
 *
 * Re-implementation for Cataclysm of the vmangos "PlayerBots" / "vBots" idea:
 *   - bots are real Player objects running on socket-less WorldSessions
 *   - every bot has its own (auto created) account, so no login queue / kick problems
 *   - party bots are temporary characters: created on demand, deleted when removed
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 */

#ifndef PLAYERBOTMGR_H
#define PLAYERBOTMGR_H

#include "Common.h"
#include <ace/Singleton.h>
#include <map>
#include <set>
#include <string>
#include <vector>

class Player;
class WorldSession;
class PlayerBotAI;

enum BotRole
{
    BOT_ROLE_INVALID    = 0,
    BOT_ROLE_TANK       = 1,
    BOT_ROLE_HEALER     = 2,
    BOT_ROLE_MELEE_DPS  = 3,
    BOT_ROLE_RANGE_DPS  = 4,
    BOT_ROLE_AUTO       = 5     // pick a sensible role for the class
};

enum BotKind
{
    BOT_KIND_PARTY      = 0,
    BOT_KIND_BATTLE     = 1
};

enum BotState
{
    BOT_STATE_LOGIN     = 0,    // session created, character loading from DB
    BOT_STATE_ACTIVE    = 1,    // in world, AI running
    BOT_STATE_REMOVING  = 2
};

struct PlayerBotConfig
{
    PlayerBotConfig() { Reset(); }
    void Reset()
    {
        enabled         = true;
        maxPerPlayer    = 9;
        maxTotal        = 200;
        autoGear        = true;
        gearMaxQuality  = 4;        // epic
        gearMaxIlvl     = 0;        // 0 = no cap
        autoTalents     = true;
        cheatRestore    = true;
        combatManaCheat = true;
        restoreDelaySec = 8;
        reviveDelaySec  = 6;
        followMinDist   = 3.0f;
        followMaxDist   = 6.0f;
        teleportDist    = 55.0f;
        debug           = false;
        battleBotsEnable= true;
        battlePermanent = true;
        battlePerTeam   = 5;
        battleLevel     = 85;
        battleStartDelaySec = 60;
        battleIdleSec   = 20;
        battleQueueTimeoutSec = 300;
        battleActivities = "RBG";
        arenaEnable     = true;
        arenaPerTeam    = 5;
        arenaWaitSec    = 15;
        arenaConvertRated = true;
        repairOnResurrect = true;
        gearPvp           = true;
        gearPvpSeason     = "Cataclysmic Gladiator's";
        lfrEnable         = true;
        lfrWaitSec        = 3;
        lfrRaidSize       = 10;
        lfrGatherSec      = 60;
        lfrTeleportDelaySec = 3;
        lfrDifficulty     = -1;
        lfrDismissSec     = 300;
    }

    bool   enabled;
    uint32 maxPerPlayer;
    uint32 maxTotal;
    bool   autoGear;
    uint32 gearMaxQuality;
    uint32 gearMaxIlvl;
    bool   autoTalents;
    bool   cheatRestore;
    bool   gearPvp;             // battleground / arena bots wear PvP gear
    std::string gearPvpSeason;  // name part of the PvP season they wear (epic items only), default: last Cataclysm season
    bool   repairOnResurrect;   // repair all items when a bot comes back to life
    bool   combatManaCheat;     // refill a nearly empty mana pool during long fights (bots do not drink)
    uint32 restoreDelaySec;
    uint32 reviveDelaySec;
    float  followMinDist;
    float  followMaxDist;
    float  teleportDist;
    bool   debug;
    bool   battleBotsEnable;
    // permanent battleground / arena population
    bool        battlePermanent;        // keep PerTeam bots of each faction online and let them play battlegrounds / arenas forever
    uint32      battlePerTeam;
    uint32      battleLevel;
    uint32      battleStartDelaySec;    // wait after server start before the first bot is created
    uint32      battleIdleSec;          // pause between two matches
    uint32      battleQueueTimeoutSec;  // give up a queue that does not pop after this time
    std::string battleActivities;       // comma list: RBG (random battleground), WSG,AB,EOTS,BFG,TP,SOTA,IOC,AV,ARENA2,ARENA3,ARENA5
    // arena: a permanent pool of arena bots that answers real players / groups waiting in the skirmish queue
    bool        arenaEnable;
    uint32      arenaPerTeam;           // bots per faction in the arena pool (5 = enough for 5v5)
    bool        arenaConvertRated;      // a real group waiting in the RATED (Conquest) queue is turned into a skirmish so bots can fight it
    // on demand: bots are created when real players wait in a queue and removed after the match
    bool        odEnable;
    uint32      odBgWaitSec;            // real players wait this long in a battleground queue before bots are created
    uint32      odArenaSpawnSec;        // real arena group waits this long before the bot team is created (0 = at once)
    uint32      odArenaJoinMs;          // the created arena bots queue this long after they were created
    bool        lfgEnable;              // dungeon finder: bots fill the missing places of a real player's queue
    uint32      lfgWaitSec;             // quiet time (since the last real player joined) before the bots are created
    uint32      odCmdWaitSec;           // .1v1/.3v3/.5v5 join: wait this long for a real opponent, then bots are added
    uint32      odMaxBotsPerTeam;       // cap of created bots per faction and battleground
    uint32      arenaWaitSec;           // a real group waits this long, then bots of the other faction are queued against it
    // raid finder: a real player queues for a raid, bots complete the group to a raid, everybody is teleported in
    bool        lfrEnable;              // PlayerBots.LFR.Enable
    uint32      lfrWaitSec;             // quiet time after "Join Raid Finder" before the bots are created
    uint32      lfrRaidSize;            // total size of the raid (player + bots): 10 or 25
    uint32      lfrGatherSec;           // give up waiting for bots that do not come online after this time
    uint32      lfrTeleportDelaySec;    // pause between "raid complete" and the teleport into the raid
    int32       lfrDifficulty;          // raid difficulty id (0 = 10 normal, 1 = 25 normal, 2 = 10 heroic, 3 = 25 heroic), -1 = normal of the size
    uint32      lfrDismissSec;          // the bots are dismissed when the player stayed out of the raid this long
};

struct BotMarks
{
    BotMarks() : cc(-1), focus(-1) { }
    int8 cc;        // raid target icon (0-7) that bots with crowd control abilities should control, -1 = none
    int8 focus;     // raid target icon that all bots attack first, -1 = none
};

struct PlayerBotEntry
{
    PlayerBotEntry() : accountId(0), guidLow(0), ownerGuid(0), ownerAccount(0), session(NULL), ai(NULL),
        kind(BOT_KIND_PARTY), state(BOT_STATE_LOGIN), classId(0), level(0), role(BOT_ROLE_AUTO), specIndex(-1), age(0),
        team(0), slot(255), permanent(false), pool(0), odKey(0), odUsed(false), odIdle(0),
        lfgBot(false), lfgUsed(false), lfgTries(0), lfgRoles(0), lfrBot(false), lfrDismiss(false) {}

    uint32        accountId;
    uint32        guidLow;
    uint64        ownerGuid;
    uint32        ownerAccount;
    WorldSession* session;
    PlayerBotAI*  ai;
    BotKind       kind;
    BotState      state;
    uint8         classId;
    uint8         level;
    BotRole       role;
    int8          specIndex;      // -1 = automatic from role
    uint32        age;            // ms since creation
    uint32        team;           // ALLIANCE / HORDE (battle bots)
    uint8         slot;           // index inside the team (permanent battle bots), decides class / role / duty
    bool          permanent;      // belongs to the permanent battleground population
    uint8         pool;           // 0 = battleground pool, 1 = arena pool, 2 = created on demand
    uint32        odKey;          // on demand: the queue / request the bot was created for
    bool          odUsed;         // on demand: has been in a queue / battleground
    uint32        odIdle;         // on demand: ms spent idle after its match
    // dungeon finder bot (kind PARTY): queued alone, the core builds the group
    bool          lfgBot;
    bool          lfgUsed;        // has been in a proposal / dungeon
    uint8         lfgTries;
    uint8         lfgRoles;       // lfg::PLAYER_ROLE_*
    std::vector<uint32> lfgDungeons;
    // raid finder bot (kind PARTY, owned by the real player): joins the owner's raid, follows him into the instance
    bool          lfrBot;
    bool          lfrDismiss;       // dismissed while still logging in: removed as soon as the login is complete (never in the middle of it)
};

class PlayerBotMgr
{
    friend class ACE_Singleton<PlayerBotMgr, ACE_Null_Mutex>;

    private:
        PlayerBotMgr();
        ~PlayerBotMgr();

    public:
        void LoadConfig();
        void Load();                                    // after DB / DBC / templates are loaded
        void Update(uint32 diff);
        void Shutdown();

        PlayerBotConfig const& Cfg() const { return m_config; }

        // ---- commands API ----
        // Each returns an empty string on success or a human readable error.
        std::string AddPartyBot(Player* owner, uint8 classId, uint8 race, uint8 level, BotRole role, int8 specIndex);
        std::string CloneBot(Player* owner, Player* source);
        // Completes the owner's group to a balanced party (size 5: 1 tank, 1 healer, 3 dps; 10: 2/2/6; 25: 2/5/18) according to the
        // role the owner plays. Returns an error text ("" = ok); 'added' is the number of bots created.
        // 'humanRoles' (optional, key = character guid low) overrides the role a real group member is counted as
        // (the raid finder passes the role the player chose in the raid finder window).
        std::string FillParty(Player* owner, uint8 size, uint32& added, std::string& summary, std::map<uint32, BotRole> const* humanRoles = NULL);
        bool        RemoveBot(Player* bot);
        uint32      RemoveAllBots(Player* owner);
        uint32      CountBots(uint64 ownerGuid) const;
        uint32      TotalBots() const { return uint32(m_bots.size()); }

        bool        IsBot(Player const* player) const;
        PlayerBotAI* GetAI(Player const* player) const;
        void        GetOwnedBots(uint64 ownerGuid, std::vector<Player*>& out) const;
        void        GetAllBots(std::vector<Player*>& out) const;

        // Resolves a class name ("warrior", "dk", "deathknight" ...) to a class id, 0 on failure.
        static uint8 ClassFromString(std::string const& s);
        static BotRole RoleFromString(std::string const& s);
        static char const* RoleName(BotRole role);
        static char const* ClassName(uint8 classId);

        // Picks a random race of the right team that can be this class. 0 on failure.
        static uint8 RandomRaceFor(uint8 classId, uint32 team);

        BotMarks    GetMarks(uint64 ownerGuid) const;
        void        SetCcMark(uint64 ownerGuid, int8 icon);
        void        SetFocusMark(uint64 ownerGuid, int8 icon);

        // Spawns a battle bot owned by the server (not by a player); used by battleground filling.
        std::string AddBattleBot(uint32 team, uint8 classId, uint8 level, BotRole role, uint32 bgTypeId = 0, uint8 slot = 255, bool permanent = false, uint8 pool = 0, uint32 odKey = 0);

        // permanent battleground / arena population (see BotBattleSystem.cpp)
        void        UpdateBattleSystem(uint32 diff);
        std::string BattleSystemStatus() const;
        void        UpdateArenaSystem(uint32 diff);
        void        UpdateOnDemand(uint32 diff);
        void        UpdateLfgAssist(uint32 diff);
        void        UpdateLfrAssist(uint32 diff);               // raid finder (see PlayerBotMgr.cpp)
        // .2v2 / .3v3 / .5v5 join: the missing team mates are created as bots, the opponents follow from the on-demand arena system
        std::string ArenaFillJoin(Player* player, uint8 arenaType);
        std::string ArenaFillLeave(Player* player);
        std::string BgJoin(Player* player, uint32 bgTypeId);                 // .bg join <name>
        std::string BgLeave(Player* player);
        std::string ArenaTeamJoin(Player* player, uint8 arenaType);          // rated queue of a real arena team (group = team)
        std::string ArenaTeamRatingText(Player* player, uint8 arenaType);
        std::string ArenaSoloRating(Player* player, uint8 arenaType);
        void        Arena1v1Watch(Player* player);              // .1v1 join: a bot opponent is added when nobody real joined in time
        void        RestartBattleSystem();                       // .battlebot restart: disband everybody and start over

    private:
        PlayerBotEntry* FindEntry(uint32 guidLow);
        PlayerBotEntry const* FindEntry(uint32 guidLow) const;
        uint32          AcquireAccount();
        void            ReleaseAccount(uint32 accountId);
        std::string     GenerateName() const;
        void            FinishLogin(PlayerBotEntry& entry);
        void            DestroyEntry(PlayerBotEntry& entry);
        void            CleanupOrphans();
        Player*         GetOwner(PlayerBotEntry const& entry, bool& ownerGone) const;
        std::string     StartRaidFinder(Player* owner, uint32 dungeonId, uint32 mapId);
        uint32          RemoveRaidFinderBots(uint64 ownerGuid);

        // one raid finder run: from "Join Raid Finder" to the dismissal of the bots
        struct LfrSession
        {
            LfrSession() : owner(0), ownerAccount(0), dungeon(0), map(0), size(0), difficulty(0), stage(0), stageMs(0), insideSince(0), awayMs(0) {}
            uint64 owner;
            uint32 ownerAccount;
            uint32 dungeon;         // LFGDungeons.dbc id
            uint32 map;             // map of the raid
            uint32 size;            // raid size (player + bots)
            uint8  difficulty;
            uint8  stage;           // 0 = gathering bots, 1 = waiting for / doing the teleport, 2 = inside
            uint32 stageMs;
            uint32 insideSince;     // m_lfrClock when the teleport was done
            uint32 awayMs;          // ms the owner spent outside the raid map
            std::set<uint64> teleported;
        };

        PlayerBotConfig                 m_config;
        std::map<uint32, PlayerBotEntry> m_bots;        // by character guid (low)
        std::vector<uint32>             m_freeAccounts;
        std::set<uint32>                m_botAccounts;
        std::map<uint64, BotMarks>      m_marks;
        std::map<uint32, uint32>        m_pendingBg;     // bot guid (low) -> battleground type to queue for
        std::map<uint32, uint64>        m_cloneSource;   // bot guid (low) -> source player guid for .partybot clone
        // battle system state
        uint32                          m_bsClock;
        uint32                          m_bsSpawnTimer;
        uint32                          m_bsIdleTimer;
        uint32                          m_bsActStart;           // m_bsClock when the running activity was started, 0 = none
        uint32                          m_bsIndex;
        std::string                     m_bsActivity;
        uint32                          m_bsMatches;
        uint32                          m_bsBgType;             // battleground type of the running activity (0 = arena activity)
        uint32                          m_bsLaunched;           // squads already queued in the running activity
        uint32                          m_bsLastLaunch;
        uint32                          m_arClock;
        uint32      m_lfgClock;
        uint32      m_lfrClock;
        struct LfgNext { LfgNext() : active(false), roles(0), key(0) {} bool active; std::vector<uint32> dungeons; uint8 roles; uint32 key; };
        LfgNext     m_lfgNext;              // consumed by the next AddPartyBot
        std::map<uint64, LfrSession> m_lfr;     // raid finder runs by owner guid
        uint32                          m_arSpawnTimer;
        uint32                          m_arLastLog;
        std::map<uint32, uint32>        m_arIdle;               // arena bot guid -> ms spent idle while still grouped
        std::vector<std::string>        m_bsList;
        uint32                          m_nextAccountNum;
        uint32                          m_tick;
        bool                            m_loaded;
};

#define sPlayerBotMgr ACE_Singleton<PlayerBotMgr, ACE_Null_Mutex>::instance()

#endif
