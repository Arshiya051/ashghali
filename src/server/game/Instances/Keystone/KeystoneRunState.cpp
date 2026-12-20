#include "KeystoneRunState.h"
#include "KeystoneDebugLog.h"

#include <limits>

KeystoneRunState::KeystoneRunState()
    : _status(KEYSTONE_RUN_IDLE),
      _countdownRemainingMs(0),
      _timeLimitMs(0),
      _elapsedMs(0)
{
}

bool KeystoneRunState::StartCountdown(uint32 countdownMs, uint32 timeLimitMs)
{
    KeystoneDebugLog("state", "StartCountdown status=%u countdownMs=%u timeLimitMs=%u", uint32(_status), countdownMs, timeLimitMs);

    if (_status != KEYSTONE_RUN_IDLE || !timeLimitMs)
        return false;

    _countdownRemainingMs = countdownMs;
    _timeLimitMs = timeLimitMs;
    _elapsedMs = 0;

    if (!_countdownRemainingMs)
        _status = KEYSTONE_RUN_RUNNING;
    else
        _status = KEYSTONE_RUN_COUNTDOWN;

    return true;
}

bool KeystoneRunState::Update(uint32 diff)
{
    if (!diff)
        return false;

    if (_status == KEYSTONE_RUN_COUNTDOWN)
    {
        if (diff < _countdownRemainingMs)
        {
            _countdownRemainingMs -= diff;
            return false;
        }

        uint32 overflow = diff - _countdownRemainingMs;
        _countdownRemainingMs = 0;
        _status = KEYSTONE_RUN_RUNNING;
        KeystoneDebugLog("state", "Countdown finished; RUNNING elapsed=%u timeLimit=%u", _elapsedMs, _timeLimitMs);
        AdvanceTimer(overflow);
        return true;
    }

    if (_status == KEYSTONE_RUN_RUNNING || _status == KEYSTONE_RUN_OVERTIME)
    {
        KeystoneRunStatus previousStatus = _status;
        AdvanceTimer(diff);
        return previousStatus != _status;
    }

    return false;
}

void KeystoneRunState::AdvanceTimer(uint32 diff)
{
    uint32 maxValue = std::numeric_limits<uint32>::max();
    if (diff > maxValue - _elapsedMs)
        _elapsedMs = maxValue;
    else
        _elapsedMs += diff;

    if (_status == KEYSTONE_RUN_RUNNING && _elapsedMs >= _timeLimitMs)
    {
        _status = KEYSTONE_RUN_OVERTIME;
        KeystoneDebugLog("state", "Timer entered OVERTIME elapsed=%u limit=%u", _elapsedMs, _timeLimitMs);
    }
}

bool KeystoneRunState::Complete()
{
    KeystoneDebugLog("state", "Complete status=%u elapsed=%u", uint32(_status), _elapsedMs);

    if (_status != KEYSTONE_RUN_RUNNING && _status != KEYSTONE_RUN_OVERTIME)
        return false;

    _status = KEYSTONE_RUN_COMPLETED;
    KeystoneDebugLog("state", "Run state changed to COMPLETED elapsed=%u", _elapsedMs);
    return true;
}

bool KeystoneRunState::Fail()
{
    KeystoneDebugLog("state", "Fail status=%u elapsed=%u", uint32(_status), _elapsedMs);

    if (!IsActive())
        return false;

    _status = KEYSTONE_RUN_FAILED;
    KeystoneDebugLog("state", "Run state changed to FAILED elapsed=%u", _elapsedMs);
    return true;
}

bool KeystoneRunState::Interrupt()
{
    KeystoneDebugLog("state", "Interrupt status=%u elapsed=%u", uint32(_status), _elapsedMs);

    if (!IsActive())
        return false;

    _status = KEYSTONE_RUN_INTERRUPTED;
    KeystoneDebugLog("state", "Run state changed to INTERRUPTED elapsed=%u", _elapsedMs);
    return true;
}

uint32 KeystoneRunState::GetTimeRemainingMs() const
{
    if (_status != KEYSTONE_RUN_RUNNING || _elapsedMs >= _timeLimitMs)
        return 0;

    return _timeLimitMs - _elapsedMs;
}

bool KeystoneRunState::IsActive() const
{
    return _status == KEYSTONE_RUN_COUNTDOWN ||
           _status == KEYSTONE_RUN_RUNNING ||
           _status == KEYSTONE_RUN_OVERTIME;
}

bool KeystoneRunState::IsTerminal() const
{
    return _status == KEYSTONE_RUN_COMPLETED ||
           _status == KEYSTONE_RUN_FAILED ||
           _status == KEYSTONE_RUN_INTERRUPTED;
}
