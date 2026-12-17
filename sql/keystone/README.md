# Keystone Pilot SQL

This folder contains additive migrations for the Keystone Pilot.

## Installation

1. Back up the character database.
2. Select the character database in your MySQL client.
3. Execute `characters/001_keystone_schema.sql`.
4. Verify that the seven `keystone_*` / `character_keystone` tables exist.

The migration is safe to re-run for table creation and does not drop, rename, or
modify existing tables. It intentionally does not insert dungeon creature
entries: those values must be checked against the live World database first.

## Database separation

All initial Keystone state and configuration tables are placed in the character
database so the pilot does not require access to your VPS or a second schema.
The `map_id`, boss entries, force values, and time limits are configuration
data; do not enable a dungeon until its values have been validated.

## Pilot maps

- Blackrock Caverns: map 645
- The Stonecore: map 725

No dungeon rows are enabled by this migration. Configure them only after the
matching creature and encounter data have been audited.
