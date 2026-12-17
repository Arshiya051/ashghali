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
