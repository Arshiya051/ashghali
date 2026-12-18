/*
 * Keystone Pilot - deterministic run state machine.
 *
 * This class deliberately has no database, map, player, or item dependencies.
 * Persistence and game-world validation belong to the run manager that owns it.
 */

#ifndef KEYSTONE_RUN_STATE_H
#define KEYSTONE_RUN_STATE_H

#include "Common.h"

enum KeystoneRunStatus
{
    KEYSTONE_RUN_IDLE = 0,
    KEYSTONE_RUN_COUNTDOWN,
    KEYSTONE_RUN_RUNNING,
    KEYSTONE_RUN_OVERTIME,
    KEYSTONE_RUN_COMPLETED,
    KEYSTONE_RUN_FAILED,
    KEYSTONE_RUN_INTERRUPTED
};

class KeystoneRunState
{
public:
    KeystoneRunState();

    bool StartCountdown(uint32 countdownMs, uint32 timeLimitMs);
    bool Update(uint32 diff);
    bool Complete();
    bool Fail();
    bool Interrupt();

    KeystoneRunStatus GetStatus() const { return _status; }
    uint32 GetElapsedMs() const { return _elapsedMs; }
    uint32 GetTimeLimitMs() const { return _timeLimitMs; }
    uint32 GetCountdownRemainingMs() const { return _countdownRemainingMs; }
    uint32 GetTimeRemainingMs() const;

    bool IsActive() const;
    bool IsTerminal() const;

private:
    void AdvanceTimer(uint32 diff);

    KeystoneRunStatus _status;
    uint32 _countdownRemainingMs;
    uint32 _timeLimitMs;
    uint32 _elapsedMs;
};

#endif
