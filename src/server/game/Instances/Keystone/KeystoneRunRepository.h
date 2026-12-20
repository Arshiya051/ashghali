/*
 * Keystone Pilot - CharacterDatabase repository.
 *
 * Uses this fork's registered prepared-statement IDs and synchronous pool APIs.
 * Call startup recovery once during worldserver initialization, before maps/runs
 * are exposed. Do not call it from an instance constructor.
 */

#ifndef KEYSTONE_RUN_REPOSITORY_H
#define KEYSTONE_RUN_REPOSITORY_H

#include "Common.h"
#include "KeystoneRunState.h"
#include "KeystoneRunRoster.h"

#include <map>
#include <set>

struct KeystoneDungeonConfig
{
    KeystoneDungeonConfig()
        : Enabled(false), TimeLimitSeconds(0), RequiredForces(0),
          HealthDamageMultiplierPerLevel(1.0f), MinKeystoneLevel(0), MaxKeystoneLevel(0), TwoUpgradeRemainingPercent(40), ThreeUpgradeRemainingPercent(60)
    {
    }

    bool Enabled;
    uint16 TimeLimitSeconds;
    uint32 RequiredForces;
    float HealthDamageMultiplierPerLevel;
    uint8 MinKeystoneLevel;
    uint8 MaxKeystoneLevel;
    uint8 TwoUpgradeRemainingPercent;
    uint8 ThreeUpgradeRemainingPercent;
};

struct KeystoneItemRecord
{
    KeystoneItemRecord() : MapId(0), Level(0), IsDepleted(false), ActiveRunId(0) {}
    uint16 MapId;
    uint8 Level;
    bool IsDepleted;
    uint64 ActiveRunId;
};

struct KeystoneCreatureForceData
{
    KeystoneCreatureForceData() : Value(0), IsBoss(false) {}
    uint16 Value;
    bool IsBoss;
};

struct KeystoneDungeonObjectives
{
    std::map<uint8, uint32> BossEntries;
    std::map<uint32, KeystoneCreatureForceData> CreatureForces;
    std::set<uint32> BossCreatureEntries;
};

class KeystoneRunRepository
{
public:
    // Synchronous read. Returns false if the map has no configuration row.
    static bool LoadDungeonConfig(uint16 mapId, KeystoneDungeonConfig& config);

    // Loads a character's keystone item record by owner and item GUID.
    static bool LoadKeystoneForItem(uint32 ownerGuid, uint32 itemGuid, KeystoneItemRecord& record);

    // Loads the validated boss-slot and creature-force data for one difficulty.
    static bool LoadDungeonObjectives(uint16 mapId, uint8 difficultyMask,
        KeystoneDungeonObjectives& objectives);

    // Atomically creates a COUNTDOWN run and all five immutable roster rows.
    // Returns true only after a synchronous post-commit verification succeeds.
    static bool CreateRun(uint16 mapId, uint32 instanceId, uint8 difficulty,
        uint8 keystoneLevel, uint32 timeLimitMs, uint32 requiredForces,
        uint32 keyOwnerGuid, uint32 keyItemGuid,
        KeystoneRunRoster const& roster, uint64& runId);

    // Atomically completes a run, claims its reward, updates/unlocks its key,
    // and optionally records best-run data for all five roster members.
    static bool CompleteRunWithReward(uint64 runId, uint32 ownerGuid, uint32 itemGuid,
        uint8 newKeyLevel, bool depleted, uint32 elapsedMs,
        uint32 forcesCurrent, uint16 deaths, uint8 bestLevel);

    // Idempotently terminalizes a failed or interrupted run and verifies the stored state.
    static bool TerminalizeRun(uint64 runId, KeystoneRunStatus terminalState,
        bool hasResultLevel, uint8 resultLevel, uint32 elapsedMs = 0,
        uint32 forcesCurrent = 0, uint16 deaths = 0, bool depleteKey = false);

    // Performs a bounded synchronous checkpoint. Only active states are
    // accepted; elapsed time, forces, deaths, and persisted state are monotonic.
    // This fork's DirectExecute returns void, so true means validated/issued,
    // not that the database reported a successful commit.
    static bool SaveRunSnapshot(uint64 runId, KeystoneRunState const& state,
        uint32 forcesCurrent, uint16 deaths);

    // Startup-only safety recovery: active rows are terminalized as INTERRUPTED.
    // This method is deliberately synchronous to avoid a race with instance load.
    static bool InterruptStaleActiveRuns();
};

#endif
