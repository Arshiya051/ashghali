#include "KeystoneRunRules.h"
#include "KeystoneDebugLog.h"

float KeystoneCalculateScalingMultiplier(float multiplierPerLevel, uint8 keystoneLevel)
{
    KeystoneDebugLog("rules", "CalculateScaling multiplierPerLevel=%.4f level=%u", multiplierPerLevel, keystoneLevel);

    if (multiplierPerLevel < 1.0f || keystoneLevel <= 2)
        return 1.0f;

    float multiplier = 1.0f;
    for (uint8 level = 2; level < keystoneLevel; ++level)
        multiplier *= multiplierPerLevel;

    return multiplier;
}

uint8 KeystoneGetAffixTier(uint8 keystoneLevel)
{
    // Four cumulative weekly-affix unlocks. Legacy Raging/Sanguine are
    // independent and retain their existing +6/+11 thresholds.
    if (keystoneLevel >= 20)
        return 4;
    if (keystoneLevel >= 15)
        return 3;
    if (keystoneLevel >= 10)
        return 2;
    if (keystoneLevel >= 5)
        return 1;
    return 0;
}

uint8 KeystoneCalculateUpgradeLevel(uint8 keyLevel, uint32 remainingMs,
    uint32 timeLimitMs, uint8 twoUpgradeRemainingPercent,
    uint8 threeUpgradeRemainingPercent, uint8 maxLevel)
{
    KeystoneDebugLog("rules", "CalculateUpgradeLevel keyLevel=%u remainingMs=%u timeLimitMs=%u two=%u three=%u max=%u", keyLevel, remainingMs, timeLimitMs, twoUpgradeRemainingPercent, threeUpgradeRemainingPercent, maxLevel);

    if (!keyLevel || !timeLimitMs || maxLevel < keyLevel ||
        !twoUpgradeRemainingPercent || twoUpgradeRemainingPercent > 100 ||
        threeUpgradeRemainingPercent < twoUpgradeRemainingPercent ||
        threeUpgradeRemainingPercent > 100)
        return keyLevel;

    uint64 remainingPercent = uint64(remainingMs) * 100 / timeLimitMs;
    if (remainingPercent > 100)
        remainingPercent = 100;

    uint8 upgrades = 1;
    if (remainingPercent >= threeUpgradeRemainingPercent)
        upgrades = 3;
    else if (remainingPercent >= twoUpgradeRemainingPercent)
        upgrades = 2;

    uint16 resultLevel = uint16(keyLevel) + upgrades;
    if (resultLevel > maxLevel)
        resultLevel = maxLevel;

    return uint8(resultLevel);
}
