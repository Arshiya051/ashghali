# Production Characters DB deployment

This directory contains a consolidated **Character-database-only Keystone deployment** for the current Pars-WoW source.

## Files

- `characters_keystone_full_update.sql` — combines the tracked Character-side Keystone migrations and dungeon objective seeds.
- `characters_keystone_integrity_audit.sql` — read-only post-import integrity audit, adjusted to target the production schema named `characters`.

## Before importing

1. Stop `worldserver`.
2. Take a full backup of the production `characters` database.
3. Confirm the production World database is named `world1` and contains the matching Keystone item templates and item-script bindings. The Character bundle intentionally reads `world1` to validate actual creature spawns, item templates, and scripts.
4. Open SQLyog, select the production `characters` database, and execute `characters_keystone_full_update.sql`.

## What this bundle changes

It applies the Keystone Character schema, runtime-safety fields, active-instance guard, boss/Enemy Forces configuration, pending-reward support, and objective mappings for the supported Cataclysm dungeons. The activation gates are conditional: they only enable maps when their required World-side templates, item/script bindings, and live spawn coverage are present.

The Vortex Pinnacle live-spawn correction (migration 011) includes the current Vortex readiness gate, so the older standalone 009 activation script is not duplicated in this consolidated file.

After the import, run `characters_keystone_integrity_audit.sql` while connected to `characters`, review the activation-gate result sets, then start `worldserver`.

## Important exclusions

- No World database SQL is included. The production `world1` is expected to be deployed separately as requested.
- `sql/ch1` and `sql/w1` are SQLyog database snapshots, not migration packs. They contain table drops/creates and data inserts; importing those snapshots over a live database can replace or destroy existing player data.
- This bundle does not copy player accounts, characters, inventories, mail, guilds, or other live player records from `characters1` into `characters`.
- This package consolidates the Character-side Keystone migrations tracked in the repository; it is not a full database clone or a general migration of unrelated custom tables found only in the `sql/ch1` snapshot.

## Source

Built from the Character-side migration files under `sql/keystone/characters/` and `sql/custom/characters/keystone/`, with database selectors changed from `characters1` to `characters`. Cross-database references to `world1` are retained intentionally.
