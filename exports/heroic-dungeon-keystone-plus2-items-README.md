# Pars-WoW Heroic Dungeon Keystone +2 Items

- Source: `exports/heroic-dungeon-item-template.csv` on branch `export/heroic-dungeon-item-template`.
- Rows: 307; weapons (class=2): 50.
- New entry IDs: 1100000–1100306.
- Names retain the original item name and append `Keystone +2 - Pars-WoW`.
- `displayid` is unchanged for every row.
- Quality is set to 4 (Epic/purple).
- ItemLevel is set to 350.
- Every positive `stat_value1..stat_value10` is increased by 2%, rounded to the nearest integer; zero stats remain zero.
- Weapon `delay` is preserved exactly.

## Weapon damage limitation
The repository's actual `item_template` schema (from `sql/w1/obj_item_template.sql`) has no `dmg_min1`/`dmg_max1` columns or equivalent direct weapon-damage fields. Weapon damage is therefore not independently editable through this schema; it is derived from item level and weapon delay by the client/core. Raising ItemLevel to 350 changes the derived weapon damage, but an additional exact +2% multiplier cannot safely be applied from SQL alone. No unknown field has been repurposed for damage.

## Import
Run the SQL file against the target world database only after taking a backup and checking that the new entry range is unused:

```sql
SELECT COUNT(*) AS existing_entries
FROM item_template
WHERE entry BETWEEN 1100000 AND 1100306;
```

Expected result: `0`. If nonzero, do not import; choose another unused range first. Then import `heroic-dungeon-keystone-plus2-items.sql`.

This export inserts new rows only; it does not update or delete the original items, vendor rows, NPCs, or any other tables. It has not been tested against a live server or compiled runtime.


## Separate vendor NPC

A separate vendor NPC SQL is provided as `exports/pars-wow-keystone-plus2-vendor-npc.sql`.

- New creature entry: `61001`.
- It clones the existing `creature_template` entry `61000`, preserving its model and vendor configuration, then changes the new NPC's name and subname.
- It adds the new item entries `1100000..1100306` to `npc_vendor`.
- It uses `INSERT IGNORE` for live-table inserts, so existing items/NPC/vendor rows are not replaced or deleted.
- Prerequisites: import the item SQL first; the existing NPC template `61000` must already exist in `creature_template`.
- After importing both SQL files, spawn the NPC in-game while standing at the desired location with: `.npc add 61001`.

Import order:
1. `heroic-dungeon-keystone-plus2-items.sql`
2. `pars-wow-keystone-plus2-vendor-npc.sql`

The temporary-table cleanup in the NPC script affects only its own temporary table, not existing world data.
