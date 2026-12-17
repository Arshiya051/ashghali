#include "KeystoneRunRoster.h"
#include "KeystoneRunState.h"

#include <cassert>
#include <limits>

static void TestCountdownAndTimer()
{
    KeystoneRunState run;
    assert(run.GetStatus() == KEYSTONE_RUN_IDLE);
    assert(run.StartCountdown(10000, 60000));
    assert(run.GetStatus() == KEYSTONE_RUN_COUNTDOWN);
    assert(!run.Update(4000));
    assert(run.GetCountdownRemainingMs() == 6000);
    assert(run.Update(6000));
    assert(run.GetStatus() == KEYSTONE_RUN_RUNNING);
    assert(run.GetElapsedMs() == 0);
    assert(!run.Update(59999));
    assert(run.GetTimeRemainingMs() == 1);
    assert(run.Update(1));
    assert(run.GetStatus() == KEYSTONE_RUN_OVERTIME);
    assert(run.GetTimeRemainingMs() == 0);
    assert(run.Complete());
    assert(run.GetStatus() == KEYSTONE_RUN_COMPLETED);
    assert(!run.Complete());
    assert(!run.Fail());
    assert(!run.Interrupt());
}

static void TestCountdownDeltaCarry()
{
    KeystoneRunState run;
    assert(run.StartCountdown(10000, 5000));
    assert(run.Update(11000));
    assert(run.GetStatus() == KEYSTONE_RUN_RUNNING);
    assert(run.GetElapsedMs() == 1000);
    assert(run.Update(4000));
    assert(run.GetStatus() == KEYSTONE_RUN_OVERTIME);
}

static void TestInvalidTransitions()
{
    KeystoneRunState run;
    assert(!run.Complete());
    assert(!run.Fail());
    assert(!run.Interrupt());
    assert(run.StartCountdown(10000, 60000));
    assert(!run.Complete());
    assert(run.Fail());
    assert(run.GetStatus() == KEYSTONE_RUN_FAILED);
    assert(!run.Fail());
    assert(!run.Interrupt());
}

static void TestRosterFreezeAndReconnect()
{
    KeystoneRunRoster roster;
    assert(!roster.CanEnter(100));
    assert(!roster.AddMember(0));
    assert(roster.AddMember(100));
    assert(!roster.AddMember(100));
    assert(roster.AddMember(101));
    assert(roster.AddMember(102));
    assert(roster.AddMember(103));
    assert(!roster.Freeze());
    assert(roster.AddMember(104));
    assert(!roster.AddMember(105));
    assert(roster.Freeze());
    assert(roster.IsFrozen());
    assert(roster.GetMemberCount() == 5);
    assert(roster.CanEnter(100)); // reconnect for an existing roster member
    assert(roster.CanEnter(104));
    assert(!roster.CanEnter(105)); // late join rejected
    assert(!roster.AddMember(106)); // immutable after freeze
    assert(!roster.Freeze());
}

int main()
{
    TestCountdownAndTimer();
    TestCountdownDeltaCarry();
    TestInvalidTransitions();
    TestRosterFreezeAndReconnect();
    return 0;
}
