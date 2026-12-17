#include "KeystoneCreatureCredit.h"

bool KeystoneCreatureCredit::Credit(uint64 creatureGuid, uint16 forceValue,
    KeystoneRunProgress& progress)
{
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
