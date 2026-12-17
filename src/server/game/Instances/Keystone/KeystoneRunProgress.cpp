#include "KeystoneRunProgress.h"

#include <limits>

KeystoneRunProgress::KeystoneRunProgress(uint8 bossCount, uint32 requiredForces)
    : _valid(bossCount > 0 && bossCount <= 32 && requiredForces > 0),
      _bossCount(bossCount),
      _completedBossCount(0),
      _completedBossMask(0),
      _currentForces(0),
      _requiredForces(requiredForces),
      _deaths(0)
{
}

bool KeystoneRunProgress::MarkBossComplete(uint8 bossSlot)
{
    if (!_valid || bossSlot >= _bossCount)
        return false;

    uint32 const bossBit = uint32(1) << bossSlot;
    if (_completedBossMask & bossBit)
        return false;

    _completedBossMask |= bossBit;
    ++_completedBossCount;
    return true;
}

bool KeystoneRunProgress::AddForces(uint32 value)
{
    if (!_valid || !value)
        return false;

    uint32 const maxValue = std::numeric_limits<uint32>::max();
    if (value > maxValue - _currentForces)
        _currentForces = maxValue;
    else
        _currentForces += value;

    return true;
}

bool KeystoneRunProgress::AddDeath()
{
    if (!_valid || _deaths == std::numeric_limits<uint16>::max())
        return false;

    ++_deaths;
    return true;
}

bool KeystoneRunProgress::AreBossesComplete() const
{
    return _valid && _completedBossCount == _bossCount;
}

bool KeystoneRunProgress::AreForcesComplete() const
{
    return _valid && _currentForces >= _requiredForces;
}

bool KeystoneRunProgress::IsComplete() const
{
    return AreBossesComplete() && AreForcesComplete();
}
