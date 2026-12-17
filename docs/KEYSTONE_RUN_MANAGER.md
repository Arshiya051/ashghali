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
4. Connect item activation and group validation.
5. Connect InstanceMap ticking, entry lock, player reconnect, and boss events.
6. Add chat-message emitter consumed by the existing addon.
7. Add staging tests for restart, duplicate terminal events, roster lock, reconnect, and reward replay.
8. Only then add forces, scaling, affixes, and enable the two pilot maps.

## Current codebase integration points verified

- `InstanceScript::Update(uint32)` is called by `InstanceMap::Update`.
- `InstanceScript` already exposes `OnPlayerEnter`, `OnPlayerLeave`, and `SetBossState`.
- `InstanceMap` exposes `CanEnter`, `GetInstanceId`, `GetDifficulty`, and `GetInstanceScript`.
- Existing Blackrock Caverns and The Stonecore encounter implementations must be adapted separately; their state reporting is not identical.

## State-machine behavior added in this branch

`KeystoneRunState` is a deterministic in-memory state primitive. It handles:
- IDLE to COUNTDOWN/RUNNING initialization.
- Countdown expiration, including carrying an oversized update delta into the run timer.
- RUNNING to OVERTIME at the exact configured time limit.
- Idempotency through rejecting invalid/repeated terminal transitions.
- COMPLETED, FAILED, and INTERRUPTED terminal states.
- Saturating elapsed-time arithmetic to avoid unsigned overflow.

It intentionally does not own maps, players, database connections, items, rewards, or Enemy Forces. It is not yet wired into `InstanceMap` or `InstanceScript`.

## Validation still required

The repository connector can write source files but cannot run this fork's CMake build or realm tests. The new C++ state primitive has therefore **not** been compiled or runtime-tested in this environment. Before integration, compile the worldserver and add deterministic tests for:
- Countdown shorter than, equal to, and longer than one update delta.
- Update delta crossing the countdown and part/all of the timer.
- Timer boundary entering OVERTIME exactly once.
- Completion from RUNNING and OVERTIME.
- Rejection of completion from IDLE/COUNTDOWN and all repeated terminal transitions.
- Saturation at the maximum `uint32` elapsed value.

The CharacterDatabase repository primitives are now present, but no production call site invokes them yet. Item activation, group validation, map timer integration, live roster entry lock/reconnect, boss bridge, reward transaction, and full staging tests remain unimplemented. Dungeon configs remain disabled.


## Immutable roster primitive added

`KeystoneRunRoster` stores character GUIDs only and provides:
- A hard maximum of five members.
- Rejection of zero GUIDs, duplicate GUIDs, and additions after freeze.
- Freeze only when exactly five unique members have been added.
- Entry authorization only for frozen roster members.
- Reconnect authorization by GUID membership without retaining online Player pointers.

The class deliberately does not inspect Group, Player, Map, GM permissions, or database state. Its caller must validate that all five characters are online, in the same non-raid party, in the target instance, and eligible for the selected dungeon difficulty before adding them. It must also persist the roster before starting the countdown.

## Current implementation boundary

The run state and roster are not yet connected to a live InstanceMap, item activation, or ScriptMgr hook. The roster can now be persisted through the repository, and active run snapshots can be queued, but no production call site invokes these methods yet. No dungeon is enabled by these changes. The primitives have not been compiled or runtime-tested in this environment.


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
- `KeystoneRunRepository.{h,cpp}`: loads a dungeon configuration row, queues a guarded run snapshot update, and provides a synchronous startup recovery operation that marks stale COUNTDOWN/RUNNING/OVERTIME rows INTERRUPTED.
- Registered the config SELECT and run snapshot UPDATE using this fork's real CharacterDatabase statement enum and preparation function.

Important semantics and remaining work:
- `LoadDungeonConfig` is synchronous and validates nonzero timer/force target, a valid level range, and a positive scaling multiplier. It returns false for a missing or invalid row.
- `SaveRunSnapshot` queues an asynchronous prepared statement and returns true only to indicate that the call passed local validation and was queued; it does **not** report database commit success. The SQL itself updates only rows still in an active state, preventing a late checkpoint from overwriting a terminal state.
- `InterruptStaleActiveRuns` performs a synchronous constant SQL update. It must be called exactly once during startup, before any Keystone instance can be resumed or created. It is not called automatically by this repository class.
- The repository now creates a candidate run ID, persists the run and five roster members in one transaction, and verifies the committed rows. It does not yet claim rewards or reconcile asynchronous checkpoint failures.
- No SQL schema change was needed for this layer. No production code calls this repository yet; it is an integration-ready persistence primitive, not an activated feature.


### Atomic run creation and roster persistence added

The repository now also exposes `CreateRun(...)`:
- It refuses an unfrozen roster, any roster size other than five, zero identifiers/limits, or a zero required-force target.
- It obtains a candidate 64-bit identifier from MySQL `UUID_SHORT()` using a synchronous query, and checks for an existing row before attempting creation.
- It appends the run row and all five character GUID rows to one `SQLTransaction`.
- Both INSERT statements are registered with `CONNECTION_BOTH`, because this fork's `DirectCommitTransaction` executes on a synchronous connection.
- After the synchronous transaction call, it verifies that the run row exists and exactly five member rows were committed before returning the run ID.
- The item is not consumed or changed by this operation.

The pool's `DirectCommitTransaction` API returns no success flag. The repository therefore performs post-commit verification instead of assuming that a void return means success. A candidate ID collision causes a safe failure; the caller must not begin countdown unless `CreateRun` returns true.

The repository does not yet validate the live Group/Player/InstanceMap or consume/lock the Keystone item. Those checks must happen before this method is called. The method is a persistence primitive and must be invoked on the world thread or another context where synchronous CharacterDatabase calls are permitted.


## SQL CI result

The GitHub Actions MySQL 5.7.44 validation completed successfully for the corrected fresh-install migration: migration 001 was applied twice, all seven tables were found, the reward/difficulty columns were verified, and no dungeon configuration rows were seeded. This is SQL-only validation and does not compile or exercise the C++ repository.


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

The query loader is implemented but has no live caller yet. The pilot dungeon configuration tables remain unseeded until actual creature and boss data are validated.


## Guarded terminal-state persistence added

`KeystoneRunRepository::TerminalizeRun` accepts only COMPLETED, FAILED, or INTERRUPTED. It issues a conditional update that can change only COUNTDOWN/RUNNING/OVERTIME rows, sets `finished_at`, and optionally stores `result_level`. It then reads the stored state back synchronously because this fork's `DirectCommitTransaction` API has no success return value. Repeating the same terminalization is safe and verifies the already stored state; a different or missing state is rejected.

This is state terminalization only. The exactly-once reward claim, key update/depletion, best-run write, and outbox/reconciliation flow are still not implemented. Callers must not issue rewards based solely on the terminal-state verification.
