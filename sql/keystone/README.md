# Keystone Pilot SQL

This folder contains additive migrations for the Keystone Pilot.

## Fresh installation

1. Back up the character database.
2. Select the character database in your MySQL client.
3. Execute `characters/001_keystone_schema.sql`.
4. Verify that all seven Keystone tables exist and that `character_keystone.active_run_id` is present.

Fresh installations must not run migrations 002 or 003; their changes are already included in the corrected 001 migration.

## Upgrade from an earlier Keystone schema

If the original 001 schema has already been installed, back up the character database and execute these migrations in order, exactly once each:

1. `characters/002_keystone_runtime_safety.sql`
2. `characters/003_keystone_item_run_lock.sql`

Migration 002:
- Removes the unique constraint on `(map_id, instance_id)`, because instance IDs can be reused after unload/reset.
- Adds difficulty-aware keys for boss and creature-force data.
- Adds the durable `reward_claimed` guard used by exactly-once reward processing.

Migration 003 adds `character_keystone.active_run_id` and its index, plus `key_owner_guid` and `key_item_guid` on `keystone_runs` (with zero defaults for legacy rows). These columns reserve and durably associate one Keystone item with one run until terminal reward or startup-recovery processing releases it.

Do not run 002 or 003 on a fresh database created from the corrected 001 file. These are one-time upgrade migrations, not idempotent migrations.

## Database separation

All initial Keystone state and configuration tables are placed in the character database. No migration inserts active dungeon rows or guessed Enemy Forces values.

## Pilot maps

- Blackrock Caverns: map 645
- The Stonecore: map 725

Both maps remain disabled until runtime hooks, boss events, eligible Enemy Forces, and staging validation are complete.

## Automated validation

The pull request includes a GitHub Actions workflow at `.github/workflows/keystone-sql.yml`. It applies the fresh-install migration twice against a disposable MySQL 5.7 service and checks the expected tables, runtime-safety columns, the item run-lock column, run-to-item identity columns, and the absence of seeded dungeon configurations.

This validates SQL migrations against MySQL 5.7; it does not compile the C++ core or test the live realm database. The legacy upgrade migrations 002 and 003 are intentionally not run by the fresh-install job.
