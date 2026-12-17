#include "KeystoneRunRules.h"

uint8 KeystoneCalculateUpgradeLevel(uint8 keyLevel, uint32 remainingMs,
    uint32 timeLimitMs, uint8 twoUpgradeRemainingPercent,
    uint8 threeUpgradeRemainingPercent, uint8 maxLevel)
{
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
