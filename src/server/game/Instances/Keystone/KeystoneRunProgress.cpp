#include "KeystoneRunProgress.h"
#include "KeystoneDebugLog.h"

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
    KeystoneDebugLog("progress", "MarkBossComplete slot=%u valid=%u completed=%u/%u", bossSlot, _valid ? 1 : 0, uint32(_completedBossCount), uint32(_bossCount));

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
    KeystoneDebugLog("progress", "AddForces value=%u current=%u required=%u", value, _currentForces, _requiredForces);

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
    KeystoneDebugLog("progress", "AddDeath current=%u", uint32(_deaths));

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
