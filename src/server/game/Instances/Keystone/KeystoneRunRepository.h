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

struct KeystoneDungeonConfig
{
    KeystoneDungeonConfig()
        : Enabled(false), TimeLimitSeconds(0), RequiredForces(0),
          HealthDamageMultiplierPerLevel(1.0f), MinKeystoneLevel(0), MaxKeystoneLevel(0)
    {
    }

    bool Enabled;
    uint16 TimeLimitSeconds;
    uint32 RequiredForces;
    float HealthDamageMultiplierPerLevel;
    uint8 MinKeystoneLevel;
    uint8 MaxKeystoneLevel;
};

class KeystoneRunRepository
{
public:
    // Synchronous read. Returns false if the map has no configuration row.
    static bool LoadDungeonConfig(uint16 mapId, KeystoneDungeonConfig& config);

    // Atomically creates a COUNTDOWN run and all five immutable roster rows.
    // Returns true only after a synchronous post-commit verification succeeds.
    static bool CreateRun(uint16 mapId, uint32 instanceId, uint8 difficulty,
        uint8 keystoneLevel, uint32 timeLimitMs, uint32 requiredForces,
        KeystoneRunRoster const& roster, uint64& runId);

    // Queues an asynchronous checkpoint. Only active states can be written;
    // terminal or unknown states are rejected. True means queued, not committed.
    // The SQL update also refuses terminal rows.
    static bool SaveRunSnapshot(uint64 runId, KeystoneRunState const& state,
        uint32 forcesCurrent, uint16 deaths);

    // Startup-only safety recovery: active rows are terminalized as INTERRUPTED.
    // This method is deliberately synchronous to avoid a race with instance load.
    static void InterruptStaleActiveRuns();
};

#endif
