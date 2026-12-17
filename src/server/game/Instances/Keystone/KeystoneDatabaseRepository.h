/*
 * Keystone Pilot - CharacterDatabase repository.
 *
 * This layer uses only the prepared statements registered by this fork.
 * It does not own Player, Item, Group, Map, or InstanceScript objects.
 */

#ifndef KEYSTONE_DATABASE_REPOSITORY_H
#define KEYSTONE_DATABASE_REPOSITORY_H

#include "Common.h"

#include <vector>

struct KeystoneDungeonConfig
{
    KeystoneDungeonConfig()
        : enabled(false), timeLimitSeconds(0), requiredForces(0),
          healthDamageMultiplierPerLevel(1.0f), minKeystoneLevel(2),
          maxKeystoneLevel(30), twoUpgradeRemainingPercent(40),
          threeUpgradeRemainingPercent(60) { }

    bool enabled;
    uint16 timeLimitSeconds;
    uint32 requiredForces;
    float healthDamageMultiplierPerLevel;
    uint8 minKeystoneLevel;
    uint8 maxKeystoneLevel;
    uint8 twoUpgradeRemainingPercent;
    uint8 threeUpgradeRemainingPercent;
};

struct KeystoneBossDefinition
{
    uint8 bossId;
    uint32 creatureEntry;
};

struct KeystoneForceDefinition
{
    uint32 creatureEntry;
    uint16 forcesValue;
    bool isBoss;
};

struct KeystoneKeyRecord
{
    KeystoneKeyRecord()
        : mapId(0), level(0), depleted(false), activeRunId(0) { }

    uint16 mapId;
    uint8 level;
    bool depleted;
    uint64 activeRunId;
};

class KeystoneDatabaseRepository
{
public:
    static bool IsSchemaReady();

    static bool LoadDungeonConfig(uint16 mapId, KeystoneDungeonConfig& config);
    static bool LoadBosses(uint16 mapId, uint8 difficultyMask, std::vector<KeystoneBossDefinition>& bosses);
    static bool LoadForces(uint16 mapId, uint8 difficultyMask, std::vector<KeystoneForceDefinition>& forces);

    static bool LoadKey(uint32 ownerGuid, uint32 itemGuid, KeystoneKeyRecord& key);
    static bool GetActiveRun(uint16 mapId, uint32 instanceId, uint64& runId);

    // Creates the active-instance reservation, item lock, run record and all
    // five immutable roster rows in one CharacterDatabase transaction.
    static bool CreateRun(uint16 mapId, uint32 instanceId, uint8 difficulty,
        uint8 keystoneLevel, uint32 ownerGuid, uint32 itemGuid,
        uint32 timeLimitMs, uint32 requiredForces,
        std::vector<uint32> const& memberGuids, uint64& runId);

    // Exactly-once reward transaction: terminalizes the run, updates the
    // owner's key, updates each member's best record, and releases the lock.
    static bool CompleteRun(uint64 runId, uint32 ownerGuid, uint32 itemGuid,
        uint8 resultLevel, bool depleted, uint32 elapsedMs,
        uint32 forces, uint16 deaths);

    // FAILED/INTERRUPTED terminalization without a reward. Repeated calls are safe.
    static bool FinishRunWithoutReward(uint64 runId, uint32 ownerGuid,
        uint32 itemGuid, char const* terminalState, uint32 elapsedMs,
        uint32 forces, uint16 deaths);

    // Called once during worldserver startup, before instances can be entered.
    static void RecoverInterruptedRuns();

    // Snapshot writes are asynchronous and must be checkpointed, not called
    // every map update tick.
    static bool SaveSnapshot(uint64 runId, char const* state,
        uint32 elapsedMs, uint32 forces, uint16 deaths);
};

#endif
