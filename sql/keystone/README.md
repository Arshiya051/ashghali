# Keystone Pilot SQL

This folder contains additive migrations for the Keystone Pilot.

## Installation

1. Back up the character database.
2. Select the character database in your MySQL client.
3. Execute `characters/001_keystone_schema.sql`.
4. Execute `characters/002_pilot_boss_seed.sql` to register the audited pilot bosses.
5. Verify that the seven `keystone_*` / `character_keystone` tables exist and that
   the boss rows are present for the intended difficulty masks.

The schema migration is safe to re-run for table creation and does not drop,
rename, or modify existing server tables. The boss seed is idempotent. It only
registers boss identity; it does not enable either dungeon or guess Enemy Forces
values. Force entries and time limits remain disabled/unconfigured until they
are validated in-game on a staging realm.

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
