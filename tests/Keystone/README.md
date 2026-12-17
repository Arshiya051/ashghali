# Keystone primitive tests

This standalone test executable covers the dependency-free state, roster, and objective-progress primitives.

## Build and run

From the repository root, using the same compiler standard as the server build:

```bash
g++ -std=c++11 \
  -Isrc/server/shared \
  -Isrc/server/game/Instances/Keystone \
  tests/Keystone/KeystonePrimitivesTests.cpp \
  src/server/game/Instances/Keystone/KeystoneRunState.cpp \
  src/server/game/Instances/Keystone/KeystoneRunRoster.cpp \
  src/server/game/Instances/Keystone/KeystoneRunProgress.cpp \
  src/server/game/Instances/Keystone/KeystoneCreatureCredit.cpp \
  src/server/game/Instances/Keystone/KeystoneRunRules.cpp \
  -o KeystonePrimitivesTests

./KeystonePrimitivesTests
```

If this fork's build uses a different C++ standard or the shared headers require additional include directories, use the configured compiler flags from the existing build directory. The test target is not registered in the production server build.

## Covered cases

- Countdown progression and exact timer boundary.
- Large update-delta carry and uint32 elapsed-time saturation.
- Carrying excess update time across the countdown boundary.
- Valid and invalid terminal transitions.
- Exactly five unique roster members before freeze.
- Duplicate/zero GUID rejection.
- Rejection of late joins after freeze.
- Reconnect authorization by roster GUID.
- Configured boss-slot completion and duplicate boss-event rejection.
- Completion requiring both all bosses and the configured Enemy Forces threshold.
- Invalid objective configuration and saturating force/death counters.
- Per-run creature GUID deduplication, including respawn duplicate rejection.
- +1/+2/+3 timed key-upgrade thresholds, boundary percentages, and max-level cap.
- Affix tier gates at Keystone levels +4, +7, and +10.
- Configurable per-level combat scaling multiplier and baseline 1.08 checks.

These tests do not validate database persistence, map hooks, group membership, item use, eligible creature-kill credit, boss event integration, or reward delivery. They must not be interpreted as an end-to-end Keystone test. They have not been compiled or executed in this environment.
