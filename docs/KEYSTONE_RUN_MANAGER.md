# Keystone Run Manager — Core Implementation Plan

## Goal

Implement the first playable Keystone lifecycle without affixes or combat scaling. The pilot must be safe to run on a staging realm before any dungeon is enabled on a live realm.

## Core ownership

- The live run is associated with one concrete `InstanceMap` and its `InstanceScript`.
- The persistent identity is `keystone_runs.run_id`; `(map_id, instance_id)` is not a durable identity because instance IDs can be reused after unload/reset.
- The manager must not retain raw `Player*` or `Creature*` pointers across updates. Resolve online players from their GUIDs and the current map when needed.
- Instance lifecycle hooks own ticking and entry checks. Persistent records survive instance destruction, but an interrupted process must never resume a timer or award a result after restart.

## States and allowed transitions

```
IDLE -> COUNTDOWN -> RUNNING -> OVERTIME -> COMPLETED
                         |          |
                         +----------+-> FAILED
COUNTDOWN/RUNNING/OVERTIME -> INTERRUPTED (startup recovery only)
```

- `COUNTDOWN`: roster is frozen; countdown is ten seconds. No timer or kill credit yet.
- `RUNNING`: timer and eligible kill credit are active.
- `OVERTIME`: timer expired; completion may continue, but the key is depleted.
- `COMPLETED`: all required bosses are complete and required forces are met.
- `FAILED`: explicit unrecoverable run failure; no upgrade reward.
- `INTERRUPTED`: server restart/crash recovery terminal state; no completion reward.

Reject every transition not explicitly listed. Terminal transitions must be idempotent.

## Start validation

Before consuming/locking a Keystone, validate all of the following:

1. Player is inside the intended supported heroic dungeon instance.
2. Dungeon config exists and is enabled.
3. Item exists, belongs to the activating player, is the configured Keystone item, and has a valid non-depleted record.
4. The group is non-raid and contains exactly five players, matching the agreed pilot roster size.
5. Every roster member is online, in the same group, on the same map/instance, and eligible for the selected difficulty.
6. No active run already owns the target instance.
7. Boss and force configuration for the exact difficulty is available.

Do not delete the item at activation. Lock it to the run and consume/update it only inside the terminal reward transaction. This avoids item loss if activation fails.

## Roster and entry policy

- Persist the immutable roster before countdown begins.
- Reject non-roster entry while a run is COUNTDOWN/RUNNING/OVERTIME.
- A roster member may reconnect and re-enter the same run.
- GM bypass must remain explicit and must not add the GM to the reward roster.
- A player leaving the instance does not remove them from the roster or grant a replacement slot.
- A party/group change after activation must not silently rewrite the roster.

## Timer and persistence

- Use the map update delta for live elapsed time; do not rely on wall-clock time for per-tick countdown.
- Persist elapsed time at state transitions and on a bounded checkpoint interval (recommended five seconds), plus every force/death update.
- Store `started_at` and `finished_at` for audit/reporting, but do not use wall-clock subtraction as the only in-process timer.
- On startup, atomically transition every stale COUNTDOWN/RUNNING/OVERTIME row to INTERRUPTED. Never restore an active run from a previous process.
- Avoid writing one SQL update every map tick.

## Exactly-once completion and reward

- Terminalization must be a conditional database update from an active state to a terminal state.
- Reward claiming must use a compare-and-set update (`reward_claimed = 0` to `1`) scoped to `run_id`; only the worker that changes exactly one row may proceed.
- The run result, key level/depleted flag, and best-run rows must be committed transactionally where the core's item persistence allows it.
- If item persistence cannot participate in the same transaction, use a durable reward-outbox/claim record and reconcile it on login. Do not issue an in-memory-only reward.
- Never award a reward for INTERRUPTED or FAILED.

## Boss completion

- Use the InstanceScript encounter state as the source of truth where available.
- Blackrock Caverns uses custom SetData/encounter state; The Stonecore uses SetBossState. Adapt both scripts to report the same normalized boss completion event.
- A boss counts once per configured boss slot. Repeated DONE notifications must not increment completion twice.
- A boss entry alone is not sufficient evidence of completion.

## Enemy Forces (deferred from this stage)

- Force credit is a separate, audited kill-event pipeline.
- A spawn/creature must be credited at most once per run; respawns, evade/reset, summons, owner/pet kills, and encounter adds need explicit policy.
- Never derive force value from database spawn_count.
- Do not enable either dungeon until the eligible-entry list and values have been validated in-game.

## Implementation order

1. Correct/upgrade SQL schema (this branch).
2. [Implemented in this branch] Add a deterministic, dependency-free run state machine in `Instances/Keystone/KeystoneRunState.{h,cpp}`.
3. [Implemented as persistence primitives] Add CharacterDatabase repository methods using this fork's prepared statements and SQLTransaction API.
4. [Implemented foundation] Register the database-bound item activation script and validate the five-player group, item ownership, heroic instance, and frozen roster. The actual item entry/script-name row and per-character key records still require deployment configuration.
5. [Implemented foundation] Tick the controller from InstanceMap, lock entry to the immutable roster, support roster reconnect, and route boss/creature/player-death events.
6. [Implemented] Emit the addon's START/TICK/STATE/END protocol through CHAT_MSG_SYSTEM.
7. [Source tests added] Restart, database failure/replay, and live staging tests remain to be run on the maintainer's VS2013 realm build.
8. Remaining work: validate live Enemy Forces entries/values, implement individual affix mechanics, and only then enable the two pilot maps.

## Current codebase integration points verified

- `InstanceScript::Update(uint32)` is called by `InstanceMap::Update`.
- `InstanceScript` already exposes `OnPlayerEnter`, `OnPlayerLeave`, and `SetBossState`.
- `InstanceMap` exposes `CanEnter`, `GetInstanceId`, `GetDifficulty`, and `GetInstanceScript`.
- A default no-op Keystone boss-state callback is now emitted by the base SetBossState path; Blackrock Caverns' custom SetData slots bridge to the same callback.

## State-machine behavior added in this branch

`KeystoneRunState` is a deterministic in-memory state primitive. It handles:
- IDLE to COUNTDOWN/RUNNING initialization.
- Countdown expiration, including carrying an oversized update delta into the run timer.
- RUNNING to OVERTIME at the exact configured time limit.
- Idempotency through rejecting invalid/repeated terminal transitions.
- COMPLETED, FAILED, and INTERRUPTED terminal states.
- Saturating elapsed-time arithmetic to avoid unsigned overflow.

The run controller composes the state primitive with the frozen roster, objective counters, creature-credit deduplicator, and CharacterDatabase repository. InstanceMap owns ticking and entry checks; InstanceScript owns the controller and routes the normalized encounter/kill/death callbacks.

## Validation still required

The repository connector can write source files but cannot run this fork's CMake build or realm tests. The new C++ state primitive has therefore **not** been compiled or runtime-tested in this environment. Before integration, compile the worldserver and add deterministic tests for:
- Countdown shorter than, equal to, and longer than one update delta.
- Update delta crossing the countdown and part/all of the timer.
- Timer boundary entering OVERTIME exactly once.
- Completion from RUNNING and OVERTIME.
- Rejection of completion from IDLE/COUNTDOWN and all repeated terminal transitions.
- Saturation at the maximum `uint32` elapsed value.

The repository and controller are now called by the registered item script and InstanceScript lifecycle. The controller creates and locks the run, persists the five-member roster transactionally, advances countdown/timer, counts configured forces/bosses/deaths, and completes with an atomic reward/key/best-run transaction. The pilot item still requires an administrator-provided item_template/item_script_names binding and a character_keystone record. Dungeon configs remain disabled; the nine boss slots are seeded from the checked-in instance-script constants, while Enemy Forces rows remain unseeded.


## Immutable roster primitive added

`KeystoneRunRoster` stores character GUIDs only and provides:
- A hard maximum of five members.
- Rejection of zero GUIDs, duplicate GUIDs, and additions after freeze.
- Freeze only when exactly five unique members have been added.
- Entry authorization only for frozen roster members.
- Reconnect authorization by GUID membership without retaining online Player pointers.

The class deliberately does not inspect Group, Player, Map, GM permissions, or database state. Its caller must validate that all five characters are online, in the same non-raid party, in the target instance, and eligible for the selected dungeon difficulty before adding them. It must also persist the roster before starting the countdown.

## Current implementation boundary

The controller is now attached to every InstanceScript, ticked by InstanceMap, and reached by the item activation script. It enforces roster entry, supports reconnect UI resynchronization, and routes creature kills, boss completions, and player deaths into objective progress. The run/reward database methods are wired. However, the item entry binding and character key rows are deployment-specific, boss slots are seeded from the instance scripts, but Enemy Forces data and enabled dungeon configs are still unseeded; the C++ changes have not been compiled or runtime-tested in this environment.


## Verified source integration locations

The fork was inspected directly and the following extension points exist:
- `InstanceMap::Update(uint32)` calls `InstanceScript::Update(uint32)` after `Map::Update`.
- `InstanceScript` exposes virtual `Update`, `OnPlayerEnter`, and `OnPlayerLeave`.
- `InstanceMap::CanEnter(Player*)` performs existing player-cap, encounter, and party checks; its current GM bypass occurs before normal restrictions.
- `ItemScript::OnUse(Player*, Item*, SpellCastTargets const&)` is available.
- `src/server/game/CMakeLists.txt` recursively includes `Instances/*.cpp` and headers.
- Script registration is in `src/server/game/Scripting/ScriptLoader.cpp`; custom registrations are declared in its `#ifdef SCRIPTS` block and invoked from `AddCustomScripts()`.

These are verified extension points, not proof that Keystone is connected to them.

## Why the live integration is intentionally not guessed

Before a safe end-to-end integration, the implementation needs the real Keystone item entry and script-name mapping, exact character-database connection access and prepared-statement registration conventions for this fork, plus an explicit policy for GM entry and existing instance binds. The uploaded world SQL dump did not include the live item-template/script-name rows. Hardcoding an unknown item entry or inventing DB statement IDs would produce code that may compile but cannot activate reliably, or worse, can interfere with normal dungeon entry.

The next implementation patch must:
1. Add a configured Keystone item entry and a matching `item_script_names` row, then register its ItemScript in `AddCustomScripts()`.
2. Validate the entire five-player group and the target InstanceMap before mutating the item.
3. Persist the run and all five roster members transactionally before countdown starts.
4. Store the active run ID in the owning instance script/manager and reject non-roster entry in the existing CanEnter path, while preserving the explicit GM policy.
5. Checkpoint elapsed time and state transitions without per-tick SQL writes.
6. On startup, mark all persisted active runs INTERRUPTED before any instance can resume them.
7. Add exactly-once reward processing only after item persistence and character database transactions have been traced end-to-end.

## Primitive test coverage added

A standalone test source is provided at `tests/Keystone/KeystonePrimitivesTests.cpp`, with build instructions in `tests/Keystone/README.md`. It covers timer boundaries, countdown delta carry, terminal transitions, five-member freeze, duplicate rejection, reconnect membership, and late-join rejection. These tests have not been executed in this environment.


## Objective progress primitive added

`KeystoneRunProgress.{h,cpp}` now provides deterministic, configuration-driven objective counters:
- Boss completion is tracked by zero-based configured slots (up to 32) in a bit mask.
- Duplicate completion notifications for the same boss slot are ignored.
- Enemy Forces are accumulated with saturating `uint32` arithmetic.
- Deaths are counted with saturating `uint16` arithmetic.
- Completion is true only when every configured boss slot is complete and the configured force threshold has been reached.
- Invalid configurations (zero bosses, more than 32 bosses, or zero required forces) are rejected.

Important integration boundary: this primitive does **not** decide whether a creature kill is eligible and does not deduplicate creature spawns. The future event bridge must validate eligible entries and maintain per-run credited-spawn identity before calling `AddForces`. Boss slot mappings must come from the validated per-difficulty configuration. No map IDs, creature entries, force values, or boss ordering are hardcoded here.

Standalone test source now also covers invalid objective configuration, duplicate boss notifications, completion requirements, and force-counter saturation. These tests are source-only and have not been executed or compiled in this environment.


## CharacterDatabase repository groundwork added

The fork's database integration was inspected before adding repository code:
- Character statement IDs are declared in `src/server/shared/Database/Implementation/CharacterDatabase.h`.
- Statements are registered in `CharacterDatabaseConnection::DoPrepareStatements()` in the matching `.cpp`.
- The global pool is `CharacterDatabase`, exposed by `DatabaseEnv.h`.
- Synchronous reads use `CharacterDatabase.Query(preparedStatement)`; asynchronous writes use `CharacterDatabase.Execute(preparedStatement)`; direct synchronous SQL uses `CharacterDatabase.DirectExecute(const char*)`.
- `SQLTransaction`, `BeginTransaction`, and synchronous `DirectCommitTransaction` exist; the new repository uses them to persist a run and its five roster rows atomically.

Added files:
- `KeystoneRunRepository.{h,cpp}`: loads dungeon configuration, item records and per-difficulty objectives; atomically creates a run, locks the key and instance, persists the five-player roster, checkpoints progress, terminalizes runs, and claims completion rewards.
- Registered all Keystone statements in this fork's real CharacterDatabase statement enum and preparation function.
- `keystone_active_instances` provides unique reservations by map/instance, run ID, and owner/item pair.

Important semantics and remaining work:
- `LoadDungeonConfig` is synchronous and validates nonzero timer/force target, a valid bounded level range, upgrade thresholds, and a bounded per-level scaling multiplier (at least 1.0, with cumulative maximum capped at 100). It returns false for a missing or invalid row.
- `SaveRunSnapshot` performs a synchronous prepared update at bounded checkpoints. The SQL uses monotonic state/time/forces/death updates and only touches active rows, preventing delayed snapshots from regressing a run or overwriting terminal state.
- `InterruptStaleActiveRuns` performs a synchronous recovery transaction and is called from `World::SetInitialWorldSettings` after the CharacterDatabase pool is open and before instance saves are loaded.
- Run creation now reserves the active map/instance and exact Keystone item, inserts the run, and inserts all five unique roster members in one transaction. Post-commit checks verify all reservations and rows.
- Completion now uses the reward_claimed compare-and-set, key update/depletion, best-run upserts, and active-instance release in one transaction. FAILED/INTERRUPTED runs release their key and instance locks without a reward.
- Fresh-install schema 001 includes the active-instance guard; existing Keystone installations add it with migration 004. Production item and instance hooks now call the repository through the controller.


### Atomic run creation and roster persistence added

The repository now also exposes `CreateRun(...)`:
- It refuses an unfrozen roster, any roster size other than five, zero identifiers/limits, or a zero required-force target.
- It obtains a candidate 64-bit identifier from MySQL `UUID_SHORT()` using a synchronous query, and checks for an existing row before attempting creation.
- It appends the run row and all five character GUID rows to one `SQLTransaction`.
- Both INSERT statements are registered with `CONNECTION_BOTH`, because this fork's `DirectCommitTransaction` executes on a synchronous connection.
- After the synchronous transaction call, it verifies that the run row exists and exactly five member rows were committed before returning the run ID.
- The item is not consumed or changed by this operation.

The pool's `DirectCommitTransaction` API returns no success flag. The repository therefore performs post-commit verification instead of assuming that a void return means success. A candidate ID collision causes a safe failure; the caller must not begin countdown unless `CreateRun` returns true.

The item script validates the live Group/Player/InstanceMap and frozen roster before calling the controller. The repository then performs the durable item/instance reservation. The synchronous calls execute on the world thread; callers must not invoke them from a database worker callback.


## SQL CI result

The GitHub Actions workflow validates both the fresh-install schema (001 applied twice) and the legacy upgrade path (002 through 005) against disposable MySQL 5.7. It checks all eight tables, the required safety columns, the nine verified boss slots, and that no dungeon configuration or Enemy Forces rows are seeded. This is SQL-only validation and does not compile or exercise the C++ repository.


## Instance creature-death event bridge added

- `InstanceScript` now has a default no-op `OnKeystoneCreatureKill(Creature*, Unit*, Player*)` callback.
- The central `Unit::Kill` path invokes this callback for an instance creature death when the death is reward-eligible and a responsible player can be resolved.
- The responsible player is resolved by the existing owner/charmer/player logic, so controlled-unit and pet kills reach the same instance callback. The callback is not invoked for non-reward-eligible kills or when no responsible player is available.
- Existing dungeon scripts inherit a no-op implementation, so this hook alone does not change their encounter or loot behavior.
- The callback is an event source only. The instance-specific Keystone controller must still check that a run is active, verify roster membership, look up the exact difficulty's eligible creature entry and force value, and call the deduplication primitive.

## Per-run creature credit deduplication added

`KeystoneCreatureCredit` records full creature GUIDs in a per-run set and applies a configured force value to `KeystoneRunProgress` at most once per GUID. Repeated death callbacks for the same spawn/respawn are rejected. Zero GUIDs, zero force values, and invalid progress objects are rejected. The tracker intentionally does not query the database, infer force values, or decide whether summons/adds should count; those policies remain in the validated dungeon configuration/event bridge.


## Boss completion event bridge added

- `InstanceScript::OnKeystoneBossStateChange(bossId, state)` is a default no-op callback.
- The base `InstanceScript::SetBossState` invokes it only after a real state transition to `DONE`; repeated DONE updates and load-time initialization do not emit a duplicate completion.
- The Stonecore uses the standard `SetBossState` path and therefore reaches the callback without a dungeon-specific gameplay change.
- Blackrock Caverns uses its custom `SetData` encounter array. Its five boss slots now notify the same callback only when a slot transitions to DONE, after updating the stored encounter value.
- Callback boss IDs are the zero-based encounter slots in each instance script. The future Keystone controller must match them against validated per-dungeon/difficulty boss configuration; it must not infer boss order from creature entry alone.
- No active Keystone controller currently overrides these callbacks, so the existing dungeons retain their normal behavior.


## Per-difficulty objective configuration loading added

The CharacterDatabase repository now loads the configured boss slots and eligible creature-force rows for one concrete difficulty:
- Difficulty mask 1 selects Normal-compatible rows; mask 2 selects Heroic-compatible rows. Rows marked 3 (both) are included by the SQL bitmask predicate.
- Boss IDs must be in the supported 0–31 range, entries must be nonzero, and duplicate boss IDs or duplicate boss creature entries are rejected.
- Force entries and values must be nonzero; duplicate creature entries after difficulty filtering are rejected rather than silently choosing one row.
- The result is returned as explicit boss-slot and creature-entry maps. No map-specific IDs or force values are embedded in C++.
- The caller must load this configuration before activating a run and must not proceed when the configuration is absent or ambiguous.

The controller loads this configuration before creating a run. Boss slot mappings for maps 645 and 725 are seeded from their checked-in scripts; Enemy Forces rows and enabled dungeon configs remain unseeded until live World DB data and force values are validated.


## Guarded terminal-state persistence added

`KeystoneRunRepository::TerminalizeRun` accepts only COMPLETED, FAILED, or INTERRUPTED. It issues a conditional update that can change only COUNTDOWN/RUNNING/OVERTIME rows, sets `finished_at`, and optionally stores `result_level`. It then reads the stored state back synchronously because this fork's `DirectCommitTransaction` API has no success return value. Repeating the same terminalization is safe and verifies the already stored state; a different or missing state is rejected.

Terminalization is paired with the atomic `CompleteRunWithReward` path. Completion updates the run, claims the reward once, updates/depletes the key, writes best-run rows, and releases the active-instance reservation in one transaction. FAILED/INTERRUPTED terminalization releases reservations without rewards. No separate outbox is needed for these same-database updates because they commit together.


## Runtime controller and item activation added

- Every `InstanceScript` now owns a `KeystoneRunController`; `InstanceMap::Update` ticks it independently of dungeon-specific Update overrides.
- The controller validates enabled dungeon config, the actual character/item keystone record, level range, and per-difficulty boss/force configuration before creating a run.
- The registered `ItemScript` name is `item_keystone_pilot`. It only activates inside a supported Heroic dungeon with a non-raid party of exactly five online, alive, out-of-combat players, all in the same map/instance. It rejects GM roster members and rejects any non-roster occupant already inside.
- The item remains in inventory. The character record is reserved by `active_run_id`; the same transaction also inserts the run, five roster members, and a unique active-instance guard.
- `InstanceMap::CanEnter` applies the roster lock before the normal GM bypass. Only frozen roster members can re-enter; a successful reconnect receives START/STATE/TICK UI resynchronization.
- Active runs are interrupted and their item reservations released when an instance unloads. On worldserver startup, `World::SetInitialWorldSettings` checks the required schema columns and atomically interrupts stale runs/unlocks their keys before instances are created.
- The controller sends the addon protocol through `ChatHandler::SendSysMessage`, which produces `CHAT_MSG_SYSTEM` messages.
- Timed completion applies configurable +1/+2/+3 upgrades based on remaining-time thresholds, capped at the configured maximum. Overtime completion keeps the current key level, marks it depleted, and does not create a best-run row.

## Atomic completion and reward persistence added

`CompleteRunWithReward` performs the run terminal transition, `reward_claimed` compare-and-set, key depletion/level update and unlock, and optional five-member best-run upserts in one CharacterDatabase transaction. It verifies the committed run and key state afterward. Replaying the same completion is idempotent. Failed/interrupted terminalization releases the item lock in its transaction; startup recovery releases reservations for stale active runs.

## Deployment-only item binding

The source intentionally does not invent an item template entry. To make the script callable on the realm:
1. Choose/create the actual Keystone item template in the World database.
2. Add its entry to `item_script_names` with script name `item_keystone_pilot`.
3. Create a matching row in the Character database's `character_keystone` table for each issued item, using the character GUID low and item GUID low, the intended map ID, and the initial key level.

Example shape only (replace the values with real IDs; do not execute the placeholders):

```sql
INSERT INTO item_script_names (Id, ScriptName)
VALUES (<YOUR_ITEM_TEMPLATE_ENTRY>, 'item_keystone_pilot');

INSERT INTO character_keystone (guid, item_guid, map_id, keystone_level)
VALUES (<CHARACTER_GUID_LOW>, <ITEM_GUID_LOW>, 645, 2);
```

The item must already exist in the player's inventory and the World DB item-script binding must match its template entry. No item template entry, trash spawn list, or Enemy Forces value has been guessed. The nine boss-slot entries are seeded from the checked-in instance-script constants. Neither pilot dungeon is enabled by the migrations.


## Timed key upgrades implemented

The dungeon config stores two configurable remaining-time thresholds. Defaults are 40% remaining for a +2 upgrade and 60% remaining for a +3 upgrade; any in-time completion below the +2 threshold receives +1. The computed key level is capped at the configured maximum. Overtime completion does not upgrade the key, marks it depleted, and is excluded from best-run records. These thresholds are configuration defaults and can be tuned per dungeon without changing C++.


## Affix tier gates added

The run rules expose the agreed Classic thresholds: no affix tier below +4, tier 1 at +4, tier 2 at +7, and tier 3 at +10. The controller sends the tier to the addon on start and roster reconnect. This is tier selection/UI groundwork only; individual affix mechanics and their combat hooks remain deferred until the pilot run lifecycle is staged.


A depleted key remains reusable at its current level for another attempt. The next successful reservation clears the depleted marker while locking the item to the new run; a later overtime result marks it depleted again. This avoids permanently bricking a pilot key while retaining the overtime result state for the UI and run history.


## Experimental combat scaling added

The configured `health_damage_multiplier_per_level` is now applied as `multiplier^(keystoneLevel - 2)`; the default baseline is 1.08 and the value must be at least 1.0. Creature health is scaled at spawn, and already-loaded NPC creatures are scaled lazily before their first damage interaction. NPC creature outgoing damage is multiplied in the central `Unit::DealDamage` path, covering melee and spell damage. Player-controlled pets are deliberately excluded. This remains an experimental per-dungeon setting and should be tuned only after staging tests.

Individual affix effects (the mechanics behind tiers 1/2/3) are still deferred; only the +4/+7/+10 tier gates and addon display are implemented.


## CharacterDatabase repository groundwork added

The existing `KeystoneRunRepository.{h,cpp}` now uses this fork's real CharacterDatabase API and registered prepared statements:
- Reads schema readiness, enabled dungeon configuration, difficulty-specific boss/forces mappings, key records, and active-instance reservations.
- Creates a run ID using the fork's registered `UUID_SHORT()` query.
- Creates the active-instance reservation, locks the exact non-depleted key, inserts the run, and inserts all five unique roster GUIDs in one `SQLTransaction`.
- Verifies the run row, all five member rows, key lock, and active-instance reservation after commit because this fork's `DirectCommitTransaction` returns `void`.
- Compensates a failed/incomplete creation by releasing only the key lock and active-instance row associated with the generated run ID.
- Provides startup recovery that releases stale key locks, marks persisted active runs `INTERRUPTED`, and clears ephemeral active-instance reservations.
- Provides a bounded snapshot write method; callers must checkpoint on state changes and a modest interval, not every map tick.

The active-instance guard is now a separate additive table with unique constraints on (map, instance), run ID, and key owner/item. This closes the race where two different items could otherwise attempt to start runs in the same live instance, or one item could be reserved by two instances. Fresh installs receive it in migration 001; existing Keystone installs receive it through migration 004.

This repository is invoked by worldserver startup recovery, the item/controller activation flow, and instance lifecycle terminal handling. The item template entry and per-character item rows remain deployment configuration; no item ID is hardcoded.

- Implements atomic completion persistence: one conditional reward-claim update, key level/depleted update, per-member best-run upsert, and active-instance release in the same transaction.
- Implements idempotent FAILED/INTERRUPTED terminalization without issuing a reward.
- Makes snapshot writes synchronous-capable and monotonic: elapsed time, forces, and deaths cannot regress, and persisted state cannot move backwards from RUNNING/OVERTIME.

The startup recovery method is registered in `World::SetInitialWorldSettings`, after CharacterDatabase initialization and before instance-save loading. Run creation is called by the registered item script through the instance controller; terminal and snapshot methods are called by the controller.

Objective completion callbacks are recorded during the map update, but the first completion/reward decision is deferred until the controller has advanced the timer for that update. This avoids granting an in-time completion using the previous tick's elapsed value when a kill lands on the timer boundary. As with most map-tick timers, the boundary is resolved at the server update granularity.


## Current pilot data and feature boundary

- Migration 001 and migration 005 seed the nine boss slots verified from the checked-in Blackrock Caverns and The Stonecore instance scripts. Migration 005 is for installations that already have the current schema but predate those seeds; the legacy upgrade path is 002 → 003 → 004 → 005.
- Enemy Forces values are not seeded. The live World DB must be inspected to choose eligible trash entries and per-entry force values; spawn counts are not used as a substitute.
- No `keystone_dungeon_config` rows are inserted, so both maps remain disabled until a maintainer supplies validated time limits and force targets.
- Timed +1/+2/+3 upgrades, configurable health/damage scaling, and +4/+7/+10 affix tier selection/UI are implemented. Individual affix effects remain deferred.
- The addon now receives boss progress as well as Enemy Forces, deaths, timer, run state, and affix tier.
- A depleted key remains reusable at its current level; reserving it for a new attempt clears the depleted marker. An overtime completion marks it depleted again.


## Post-foundation hardening after DBC upload

The Enemy Forces event path now rejects creatures unless they are database-spawned and are not temporary summons, triggers, totems, pets, critters, spirit-service units, or guards. The exact creature entry must still exist in the per-map/per-difficulty force configuration, and the credited character must belong to the frozen roster. Per-run creature GUID deduplication remains in place.

The read-only inventory SQL now targets the user's `world` schema and includes individual spawn GUIDs as well as template-level metadata. It deliberately does not seed force values or required-force totals; these must come from the live World database and a staging route audit.

Keystone reads and reward claims now verify that the physical item still exists in `item_instance` and is still owned by the registered character. The reward-claim SQL only permits RUNNING/OVERTIME runs, not COUNTDOWN. The key record is updated only in the same transaction as the successful reward claim.

The DBC files are tracked with Git LFS. Affix implementation remains gated on a reviewed list of actual 4.3.4 spell/effect IDs; the source exposes `sSpellMgr->GetSpellInfo(uint32)` for runtime existence validation, but existence alone is not sufficient. Effect type, aura, target selectors, duration, and trigger behavior must also be checked before an affix is enabled.
