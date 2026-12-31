#include "KeystoneRunProgress.h"
#include "KeystoneCreatureCredit.h"
#include "KeystoneRunRules.h"
#include "KeystoneRunRoster.h"
#include "KeystoneRunState.h"
#include "KeystoneItemCatalog.h"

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

static void TestLargeDeltaDoesNotOverflowTimer()
{
    KeystoneRunState run;
    assert(run.StartCountdown(1, std::numeric_limits<uint32>::max()));
    assert(run.Update(std::numeric_limits<uint32>::max()));
    assert(run.GetStatus() == KEYSTONE_RUN_RUNNING);
    assert(run.GetElapsedMs() == std::numeric_limits<uint32>::max() - 1);
    assert(run.GetTimeRemainingMs() == 1);
    assert(run.Update(10));
    assert(run.GetStatus() == KEYSTONE_RUN_OVERTIME);
    assert(run.GetElapsedMs() == std::numeric_limits<uint32>::max());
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
    uint32 memberGuid = 0;
    assert(roster.GetMemberGuid(0, memberGuid) && memberGuid == 100);
    assert(roster.GetMemberGuid(4, memberGuid) && memberGuid == 104);
    assert(!roster.GetMemberGuid(5, memberGuid));
    assert(roster.CanEnter(100)); // reconnect for an existing roster member
    assert(roster.CanEnter(104));
    assert(!roster.CanEnter(105)); // late join rejected
    assert(!roster.AddMember(106)); // immutable after freeze
    assert(!roster.Freeze());
}

static void TestObjectiveProgress()
{
    KeystoneRunProgress progress(3, 10000);
    assert(progress.IsValid());
    assert(!progress.IsComplete());
    assert(!progress.MarkBossComplete(3));
    assert(progress.MarkBossComplete(0));
    assert(!progress.MarkBossComplete(0)); // duplicate boss event
    assert(progress.MarkBossComplete(2));
    assert(!progress.AreBossesComplete());
    assert(progress.MarkBossComplete(1));
    assert(progress.AreBossesComplete());
    assert(!progress.AreForcesComplete());
    assert(progress.AddForces(4000));
    assert(progress.AddForces(6000));
    assert(progress.AreForcesComplete());
    assert(progress.IsComplete());
    assert(!progress.AddForces(0));
}

static void TestSixBossProgressDeduplication()
{
    KeystoneRunProgress progress(6, 168);
    assert(progress.IsValid());

    // Nalorakk can report through both BossAI and legacy SetData;
    // the same encounter must only occupy its own bit once.
    assert(progress.MarkBossComplete(0));
    assert(!progress.MarkBossComplete(0));
    assert(progress.GetCompletedBossCount() == 1);

    // Hex Lord is a legacy ScriptedAI encounter; it still has a dedicated
    // encounter slot and must be credited as the fifth of six bosses.
    assert(progress.MarkBossComplete(4));
    assert(progress.GetCompletedBossCount() == 2);

    assert(progress.MarkBossComplete(1));
    assert(progress.MarkBossComplete(2));
    assert(progress.MarkBossComplete(3));
    assert(progress.MarkBossComplete(5));
    assert(progress.AreBossesComplete());
    assert(progress.GetCompletedBossCount() == 6);
}

static void TestObjectiveProgressValidationAndSaturation()
{
    KeystoneRunProgress invalidBossCount(0, 100);
    KeystoneRunProgress invalidForceTarget(2, 0);
    KeystoneRunProgress tooManyBosses(33, 100);
    assert(!invalidBossCount.IsValid());
    assert(!invalidBossCount.MarkBossComplete(0));
    assert(!invalidForceTarget.IsValid());
    assert(!tooManyBosses.IsValid());

    KeystoneRunProgress progress(1, 100);
    assert(progress.AddForces(std::numeric_limits<uint32>::max()));
    assert(progress.GetCurrentForces() == std::numeric_limits<uint32>::max());
    assert(progress.AddForces(1));
    assert(progress.GetCurrentForces() == std::numeric_limits<uint32>::max());

    assert(progress.AddDeath());
    assert(progress.GetDeaths() == 1);
}



static void TestScalingMultiplier()
{
    assert(KeystoneCalculateScalingMultiplier(1.08f, 2) == 1.0f);
    assert(KeystoneCalculateScalingMultiplier(1.08f, 3) > 1.079f);
    assert(KeystoneCalculateScalingMultiplier(1.08f, 3) < 1.081f);
    assert(KeystoneCalculateScalingMultiplier(1.08f, 4) > 1.166f);
    assert(KeystoneCalculateScalingMultiplier(1.08f, 4) < 1.167f);
    assert(KeystoneCalculateScalingMultiplier(0.90f, 10) == 1.0f);
}

static void TestDepletedKeystoneLevel()
{
    assert(KeystoneGetDepletedLevel(2) == 2);
    assert(KeystoneGetDepletedLevel(3) == 2);
    assert(KeystoneGetDepletedLevel(4) == 3);
    assert(KeystoneGetDepletedLevel(10) == 9);
    assert(KeystoneGetDepletedLevel(20) == 19);
    assert(KeystoneGetDepletedLevel(25) == 24);
}

static void TestKeystoneCatalogLevel25()
{
    for (uint32 dungeonIndex = 0; dungeonIndex < KEYSTONE_SUPPORTED_DUNGEON_COUNT; ++dungeonIndex)
    {
        uint16 const mapId = KeystoneGetSupportedMap(dungeonIndex);
        assert(mapId != 0);

        for (uint8 level = 2; level <= 20; ++level)
        {
            uint32 const entry = KeystoneGetItemEntry(mapId, level);
            assert(entry == KEYSTONE_FIRST_CATALOG_ITEM_ENTRY +
                dungeonIndex * KEYSTONE_LEGACY_LEVEL_COUNT + (level - 2));

            uint16 decodedMap = 0;
            uint8 decodedLevel = 0;
            assert(KeystoneDecodeItemEntry(entry, decodedMap, decodedLevel));
            assert(decodedMap == mapId && decodedLevel == level);
        }

        for (uint8 level = 21; level <= 25; ++level)
        {
            uint32 const entry = KeystoneGetItemEntry(mapId, level);
            assert(entry == KEYSTONE_FIRST_CATALOG_ITEM_ENTRY +
                KEYSTONE_LEGACY_ITEM_COUNT +
                dungeonIndex * KEYSTONE_EXTENDED_LEVEL_COUNT + (level - 21));

            uint16 decodedMap = 0;
            uint8 decodedLevel = 0;
            assert(KeystoneDecodeItemEntry(entry, decodedMap, decodedLevel));
            assert(decodedMap == mapId && decodedLevel == level);
        }

        assert(KeystoneGetItemEntry(mapId, 26) == 0);
    }

    assert(KEYSTONE_LEVEL_MAX == 25);
    assert(KEYSTONE_CATALOG_ITEM_COUNT == 336);
    assert(KeystoneGetRewardLootTemplateId(33, 16) == 16000154);
    assert(KeystoneGetRewardLootTemplateId(33, 25) == 16000163);
    assert(KeystoneGetRewardLootTemplateId(939, 25) == 16000263);
    assert(KeystoneGetRewardLootTemplateId(33, 26) == 0);
}

static void TestAffixTierGates()
{
    assert(KeystoneGetAffixTier(2) == 0);
    assert(KeystoneGetAffixTier(3) == 0);
    assert(KeystoneGetAffixTier(4) == 1);
    assert(KeystoneGetAffixTier(6) == 1);
    assert(KeystoneGetAffixTier(7) == 2);
    assert(KeystoneGetAffixTier(9) == 2);
    assert(KeystoneGetAffixTier(10) == 3);
    assert(KeystoneGetAffixTier(30) == 3);
}

static void TestTimedUpgradeRules()
{
    // 40% and 60% of the timer remaining are the default +2/+3 thresholds.
    assert(KeystoneCalculateUpgradeLevel(2, 30000, 100000, 40, 60, 30) == 3);
    assert(KeystoneCalculateUpgradeLevel(2, 40000, 100000, 40, 60, 30) == 4);
    assert(KeystoneCalculateUpgradeLevel(2, 60000, 100000, 40, 60, 30) == 5);
    assert(KeystoneCalculateUpgradeLevel(24, 60000, 100000, 40, 60, 25) == 25);
    assert(KeystoneCalculateUpgradeLevel(25, 60000, 100000, 40, 60, 25) == 25);
    assert(KeystoneCalculateUpgradeLevel(2, 100000, 100000, 40, 60, 30) == 5);
    assert(KeystoneCalculateUpgradeLevel(2, 50000, 0, 40, 60, 30) == 2);
    assert(KeystoneCalculateUpgradeLevel(2, 50000, 100000, 70, 60, 30) == 2);
}

static void TestCreatureCreditDeduplication()
{
    KeystoneRunProgress progress(1, 100);
    KeystoneCreatureCredit credit;

    assert(!credit.Credit(0, 10, progress));
    assert(!credit.Credit(1000, 0, progress));
    assert(credit.Credit(1000, 10, progress));
    assert(credit.HasCredited(1000));
    assert(!credit.Credit(1000, 10, progress)); // same spawn/respawn cannot double count
    assert(progress.GetCurrentForces() == 10);
    assert(credit.GetCreditedCount() == 1);

    assert(credit.Credit(1001, 90, progress));
    assert(progress.GetCurrentForces() == 100);
}

int main()
{
    TestCountdownAndTimer();
    TestCountdownDeltaCarry();
    TestLargeDeltaDoesNotOverflowTimer();
    TestInvalidTransitions();
    TestRosterFreezeAndReconnect();
    TestObjectiveProgress();
    TestSixBossProgressDeduplication();
    TestObjectiveProgressValidationAndSaturation();
    TestCreatureCreditDeduplication();
    TestTimedUpgradeRules();
    TestAffixTierGates();
    TestDepletedKeystoneLevel();
    TestKeystoneCatalogLevel25();
    TestScalingMultiplier();
    return 0;
}
