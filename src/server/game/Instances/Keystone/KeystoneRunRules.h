#ifndef KEYSTONE_RUN_RULES_H
#define KEYSTONE_RUN_RULES_H

#include "Common.h"

// Calculates the in-time key upgrade using the configured remaining-time
// thresholds. Overtime handling is performed by the run controller.
uint8 KeystoneGetAffixTier(uint8 keystoneLevel);
float KeystoneCalculateScalingMultiplier(float multiplierPerLevel, uint8 keystoneLevel);

uint8 KeystoneCalculateUpgradeLevel(uint8 keyLevel, uint32 remainingMs,
    uint32 timeLimitMs, uint8 twoUpgradeRemainingPercent,
    uint8 threeUpgradeRemainingPercent, uint8 maxLevel);

#endif
