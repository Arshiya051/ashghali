# Keystone Pilot SQL

This folder contains additive migrations for the Keystone Pilot.

## Fresh installation

1. Back up the character database.
2. Select the character database in your MySQL client.
3. Execute `characters/001_keystone_schema.sql`.
4. Verify that all eight Keystone tables exist and that `character_keystone.active_run_id` is present.

Fresh installations must not run migrations 002, 003, 004, or 005; the current schema and nine verified boss slots are already included in corrected 001. No dungeon is enabled and no Enemy Forces values are seeded.

## Upgrade from an earlier Keystone schema

If the original 001 schema has already been installed, back up the character database and execute these migrations in order. Run 002 and 003 once; 004 and 005 are safe to re-run:

1. `characters/002_keystone_runtime_safety.sql`
2. `characters/003_keystone_item_run_lock.sql`
3. `characters/004_keystone_active_instance_guard.sql`
4. `characters/005_keystone_pilot_bosses.sql`
4. `characters/005_keystone_pilot_bosses.sql`

Migration 002:
- Removes the unique constraint on `(map_id, instance_id)`, because instance IDs can be reused after unload/reset.
- Adds difficulty-aware keys for boss and creature-force data.
- Adds the durable `reward_claimed` guard used by exactly-once reward processing.

Migration 003 adds `character_keystone.active_run_id` and its index, plus `key_owner_guid` and `key_item_guid` on `keystone_runs` (with zero defaults for legacy rows). These columns reserve and durably associate one Keystone item with one run until terminal reward or startup-recovery processing releases it.

Migration 004 creates `keystone_active_instances`, a short-lived uniqueness guard that prevents two simultaneous runs from reserving the same map/instance or physical Keystone item. Rows are removed when a run is terminalized or during startup recovery; historical run records remain intact.

Migration 005 seeds the nine boss-slot mappings from the checked-in Blackrock Caverns and The Stonecore instance-script constants. It uses `INSERT IGNORE` and is safe to re-run. It does not seed trash entries, Enemy Forces values, or enable either dungeon.

Migration 005 seeds the nine boss slots verified against the checked-in Blackrock Caverns and The Stonecore instance scripts. It is repeatable with `INSERT IGNORE`. Enemy Forces rows remain intentionally unseeded until the eligible trash entries and per-entry values are verified against the live World database. If an installation already has the current schema but predates these boss rows, execute migration 005 alone.

Do not run 002, 003, 004, or 005 on a fresh database created from the corrected 001 file. Migrations 002 and 003 are one-time upgrades; 004 is safe to re-run and 005 uses INSERT IGNORE.

## Database separation

All initial Keystone state and configuration tables are placed in the character database. No migration inserts active dungeon rows or guessed Enemy Forces values.

## Pilot maps

- Blackrock Caverns: map 645
- The Stonecore: map 725

The runtime hooks are present, but both maps remain disabled until validated boss/creature entries and force values are loaded from the live World database and the full flow is staged.

## Automated validation

The pull request includes a GitHub Actions workflow at `.github/workflows/keystone-sql.yml`. It applies the fresh-install migration twice against a disposable MySQL 5.7 service and checks all eight tables, runtime-safety columns, item run-lock column, run-to-item identity columns, all three active-instance uniqueness indexes, migration 004 idempotency, nine verified boss rows, and the absence of seeded dungeon configurations or Enemy Forces values.

This validates SQL migrations against MySQL 5.7; it does not compile the C++ core or test the live realm database. The legacy upgrade migrations 002, 003, 004, and 005 are intentionally not run by the fresh-install path; the workflow separately reconstructs and tests the legacy upgrade path.


## World database data audit

Before enabling either pilot map, run the read-only query at `world/001_pilot_creature_inventory.sql` against the live `world4` database. It lists creature templates spawned on maps 645 and 725 and checks the nine seeded boss entries against `creature_template`.

The reported `spawn_count` is informational only; it is **not** an Enemy Forces value. Review the entries in-game, decide which trash creatures are eligible, assign force values, then populate `characters.keystone_creature_forces` for the appropriate Heroic difficulty mask. Keep `keystone_dungeon_config.enabled = 0` until the configuration is reviewed and staging-tested.


The selected item template should be Bind on Pickup (`bonding = 1`) and configured as non-vendable/non-tradeable. The read-only World DB audit query also checks whether `item_keystone_pilot` is bound and reports the template's bonding/flags. Do not bind the script to a generic tradable item.
