# Keystone Pilot — Final readiness and staging handoff

## Scope

This branch prepares the first playable pilot for Cataclysm 4.3.4:
- Blackrock Caverns (map 645)
- The Stonecore (map 725)
- Heroic five-player parties
- Physical Keystone item + Keystone Steward NPC
- +4 / +7 / +10 affix tiers
- Existing run controller, Enemy Forces, boss objectives, reward and recovery pipeline

This document distinguishes source/database preparation from tests that require the maintainer's live realm.

## Implemented source behavior

### Raging affix — spell 8599

The first runtime affix is implemented in `KeystoneRunController`.

- Active at Keystone level +7 and above (tier 2 and tier 3).
- Triggered immediately in the central damage path when a non-lethal hit crosses the 30% health threshold; a one-second instance scan is retained as a fallback for scripted health changes.
- Only creatures in the run's audited `keystone_creature_forces` entry set are candidates.
- Requires a live, database-spawned creature; summons, pets, totems, triggers, critters, spirit-service NPCs and guards are excluded.
- Boss entries are not eligible.
- At 30% health or below, the creature receives spell 8599 if it does not already have it.
- Affected creature GUIDs are retained by the controller; the aura is removed when the run completes, fails, or is interrupted.
- If spell 8599 is absent from the server SpellInfo store, the affix fails closed and does not apply.

DBC audit evidence for 8599: 120,000 ms duration, damage modifier aura +10 and melee haste aura +30. It is the safer source candidate compared with 52461, which also includes a mechanic-immunity aura. This is a source-level implementation; exact client display and combat balance still require in-game validation.

### Item and Steward

- Item script: `item_keystone_pilot`, entry 28769.
- Steward: creature entry 900001, script `npc_keystone_steward`.
- Steward grants +2 for either pilot map, persists the physical item, registers its exact item GUID, and can reforge an existing depleted key.
- The item activation script validates ownership, heroic instance, exact five-player roster, group/instance membership, and key-map match before starting.
- Item and NPC SQL migrations are additive and include read-back checks.

Important: the repository cannot inspect the maintainer's live `world.item_template` row. Entry 28769 must pass the new item audit, including bind-on-pickup and client-side use-spell checks. If it does not, do not enable the pilot with that item entry.

## Enemy Forces data and activation gate

The pilot seed migration contains the entry/value configuration derived from the supplied spawn exports. It does not prove that the same spawn inventory exists in the live World database.

The seed now keeps both maps disabled by default. This is intentional.

1. Import the character schema and the pilot seed migrations.
2. Run `sql/keystone/world/005_pilot_readiness_audit.sql` against the live databases.
3. Review the item, NPC, boss-template, per-entry spawn and computed force-pool result sets.
4. Run `sql/keystone/characters/006_enable_pilot_after_audit.sql`. It enables a map only when both difficulty pools meet the configured force target, all force templates exist, the item is bind-on-pickup and client-usable with the expected script, the Steward is correctly scripted, and all boss templates exist.
5. Confirm `enabled = 1` for both map rows before starting the in-game test.

Configured target values remain 140 for Blackrock Caverns and 223 for The Stonecore. The audit computes available forces from actual live `world.creature` spawns multiplied by the per-entry force value; it does not assume the CSV export still matches the live realm.

## Scaling lifecycle

- Creature health scaling is applied lazily when a creature participates in combat, and outgoing creature damage uses the same run multiplier.
- Countdown damage remains blocked, but the scaling multiplier is active only in RUNNING/OVERTIME.
- Creatures whose health was scaled are tracked by GUID. On completion, failure, interruption, or controller shutdown, their health values are returned to the unscaled baseline where the creature is still loaded.
- The scaling controller no longer treats COMPLETED as an active scaling state.

## Reward and restart/recovery path

The source contains:
- Transactional run creation with a physical item lock and active-instance reservation.
- Immutable five-member roster persistence.
- Bounded progress checkpoints.
- Transactional completion/reward claim, key level/depletion update, best-run update and active-instance unlock.
- Conditional terminalization for failed/interrupted runs.
- Startup recovery in `World.cpp`, before instance creation, calling `InterruptStaleActiveRuns()`. Stale COUNTDOWN/RUNNING/OVERTIME runs are marked INTERRUPTED, item reservations are released, and active-instance guards are cleared.
- Post-transaction verification reads because this fork's direct transaction API does not return a commit status.

The startup recovery code path is present in source. It has not been exercised against the maintainer's live MySQL server in this environment.

## Required staging test sequence

After the VS2013 build succeeds and the SQL gate reports both maps enabled:

1. Verify Steward gossip for both maps and receive one +2 key.
2. Verify a second key cannot be issued while a healthy key exists.
3. Reforge a depleted key and verify the exact item GUID remains registered.
4. Enter Heroic Blackrock Caverns with exactly five eligible players; reject four-player, six-player, raid, outsider and wrong-dungeon cases.
5. Start the key; verify 10-second countdown, roster lock, timer and UI messages.
6. On a +7 key, verify creature health/damage scaling while RUNNING, and verify no scaling during COUNTDOWN. Take an eligible trash mob below 30% health and verify Raging spell 8599 applies once. Confirm a boss, summon, pet and unconfigured creature do not receive it.
7. Complete/fail/interrupt the run and verify tracked creature scaling and Raging aura are removed.
8. Complete the objectives in time and verify the upgraded key, one reward claim, best-run rows and released instance lock.
9. Complete in overtime and verify the key is depleted and cannot be reused until reforged.
10. Restart worldserver with a deliberately active staging run. Verify startup marks it INTERRUPTED, unlocks the key and removes the active-instance reservation without awarding a completion reward.
11. Repeat the objective and reward checks for The Stonecore.

## Explicit validation boundary

This repository-writing environment cannot connect to the user's private VPS/MySQL database, launch the realm/client, or run the user's VS2013 toolchain. Therefore:
- The source changes are committed to this feature branch, not claimed as compiled.
- The live Enemy Forces pool is not claimed as verified until the maintainer runs the supplied audit and activation gate.
- Reward/restart correctness is source-reviewed but still needs the staging sequence above.
- Do not merge this branch into `main` or enable the maps on a live realm until the VS2013 build and in-game tests pass.
