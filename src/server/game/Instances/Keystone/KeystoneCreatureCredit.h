/*
 * Per-run creature spawn credit deduplication.
 *
 * The caller must first resolve a validated creature-entry force value from
 * dungeon configuration. A creature GUID is credited at most once per run,
 * including after a creature respawns with the same GUID.
 */

#ifndef KEYSTONE_CREATURE_CREDIT_H
#define KEYSTONE_CREATURE_CREDIT_H

#include "Common.h"
#include "KeystoneRunProgress.h"

#include <set>

class KeystoneCreatureCredit
{
public:
    bool Credit(uint64 creatureGuid, uint16 forceValue, KeystoneRunProgress& progress);
    bool HasCredited(uint64 creatureGuid) const;
    size_t GetCreditedCount() const { return _creditedCreatures.size(); }

private:
    std::set<uint64> _creditedCreatures;
};

#endif
