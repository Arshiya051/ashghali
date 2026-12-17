/*
 * Keystone Pilot - deterministic objective progress.
 *
 * Boss slots and force values are supplied by validated dungeon configuration.
 * This class does not inspect creatures or decide whether a kill is eligible.
 */

#ifndef KEYSTONE_RUN_PROGRESS_H
#define KEYSTONE_RUN_PROGRESS_H

#include "Common.h"

class KeystoneRunProgress
{
public:
    KeystoneRunProgress(uint8 bossCount = 0, uint32 requiredForces = 0);

    bool IsValid() const { return _valid; }

    // Boss slots are zero-based and must be within the configured boss count.
    // Repeated completion notifications for the same slot are ignored.
    bool MarkBossComplete(uint8 bossSlot);

    // The caller must guarantee that this creature/run credit has not already
    // been applied. Spawn-level deduplication belongs to the event bridge.
    bool AddForces(uint32 value);
    bool AddDeath();

    uint8 GetBossCount() const { return _bossCount; }
    uint8 GetCompletedBossCount() const { return _completedBossCount; }
    uint32 GetCompletedBossMask() const { return _completedBossMask; }
    uint32 GetCurrentForces() const { return _currentForces; }
    uint32 GetRequiredForces() const { return _requiredForces; }
    uint16 GetDeaths() const { return _deaths; }

    bool AreBossesComplete() const;
    bool AreForcesComplete() const;
    bool IsComplete() const;

private:
    bool _valid;
    uint8 _bossCount;
    uint8 _completedBossCount;
    uint32 _completedBossMask;
    uint32 _currentForces;
    uint32 _requiredForces;
    uint16 _deaths;
};

#endif
