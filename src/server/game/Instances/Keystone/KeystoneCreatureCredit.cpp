#include "KeystoneCreatureCredit.h"
#include "KeystoneDebugLog.h"

bool KeystoneCreatureCredit::Credit(uint64 creatureGuid, uint16 forceValue,
    KeystoneRunProgress& progress)
{
    KeystoneDebugLog("credit", "Credit creatureGuid=%llu forceValue=%u progressValid=%u", (unsigned long long)creatureGuid, uint32(forceValue), progress.IsValid() ? 1 : 0);

    if (!creatureGuid || !forceValue || !progress.IsValid())
        return false;

    if (!_creditedCreatures.insert(creatureGuid).second)
        return false;

    if (!progress.AddForces(forceValue))
    {
        _creditedCreatures.erase(creatureGuid);
        return false;
    }

    return true;
}

bool KeystoneCreatureCredit::HasCredited(uint64 creatureGuid) const
{
    return creatureGuid && _creditedCreatures.find(creatureGuid) != _creditedCreatures.end();
}
