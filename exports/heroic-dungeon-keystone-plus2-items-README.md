# Pars-WoW Mythic Keystone Equipment (+2 through +10)

Each tier has 307 items, its own unique entry range, and its own vendor NPC. All item stats are calculated from original source templates (not compounded from the previous tier).

| Tier | Stat increase | ItemLevel | Entry range | Vendor NPC |
|---|---:|---:|---|---:|
| +2 | +2% | 350 | 1100000–1100306 | 61001 |
| +3 | +3% | 355 | 1101000–1101306 | 61002 |
| +4 | +4% | 360 | 1102000–1102306 | 61003 |
| +5 | +5% | 365 | 1103000–1103306 | 61004 |
| +6 | 7% | 368 | 1104000–1104306 | 61005 |
| +7 | 8% | 373 | 1105000–1105306 | 61006 |
| +8 | 10% | 375 | 1106000–1106306 | 61007 |
| +9 | 11% | 377 | 1107000–1107306 | 61008 |
| +10 | 13% | 380 | 1108000–1108306 | 61009 |

All tiers retain original displayid and weapon delay. Quality is Epic (4). All positive stat_value1..stat_value10 values are multiplied by the tier's percentage over the original item and rounded to the nearest integer.

## Heroic tooltip vs Mythic label

The green "Heroic" tooltip is triggered by bit 0x08 in the item_template Flags field. This branch clears only that bit for all nine tiers while preserving every other flag. This removes the green Heroic label. The client itself supplies the literal text and green presentation; changing it to a purple "Mythic" label requires a client-side patch/modification. SQL alone cannot change that client-rendered text or its color. The SQL files therefore do not falsely claim to create the purple label.

## Files
- +2 items: `heroic-dungeon-keystone-plus2-items.sql`; vendor: `pars-wow-keystone-plus2-vendor-npc.sql`
- +3 items: `heroic-dungeon-keystone-plus3-items.sql`; vendor: `pars-wow-keystone-plus3-vendor-npc.sql`
- +4 items: `heroic-dungeon-keystone-plus4-items.sql`; vendor: `pars-wow-keystone-plus4-vendor-npc.sql`
- +5 items: `heroic-dungeon-keystone-plus5-items.sql`; vendor: `pars-wow-keystone-plus5-vendor-npc.sql`
- +6 items: `heroic-dungeon-keystone-plus6-items.sql`; vendor: `pars-wow-keystone-plus6-vendor-npc.sql`
- +7 items: `heroic-dungeon-keystone-plus7-items.sql`; vendor: `pars-wow-keystone-plus7-vendor-npc.sql`
- +8 items: `heroic-dungeon-keystone-plus8-items.sql`; vendor: `pars-wow-keystone-plus8-vendor-npc.sql`
- +9 items: `heroic-dungeon-keystone-plus9-items.sql`; vendor: `pars-wow-keystone-plus9-vendor-npc.sql`
- +10 items: `heroic-dungeon-keystone-plus10-items.sql`; vendor: `pars-wow-keystone-plus10-vendor-npc.sql`

Spawn commands:
- `.npc add 61001` (+2)
- `.npc add 61002` (+3)
- `.npc add 61003` (+4)
- `.npc add 61004` (+5)
- `.npc add 61005` (+6)
- `.npc add 61006` (+7)
- `.npc add 61007` (+8)
- `.npc add 61008` (+9)
- `.npc add 61009` (+10)

## Import
Back up the world database first. Check each range is unused:
```sql
SELECT COUNT(*) FROM item_template WHERE entry BETWEEN 1100000 AND 1100306;
SELECT COUNT(*) FROM item_template WHERE entry BETWEEN 1101000 AND 1101306;
SELECT COUNT(*) FROM item_template WHERE entry BETWEEN 1102000 AND 1102306;
SELECT COUNT(*) FROM item_template WHERE entry BETWEEN 1103000 AND 1103306;
SELECT COUNT(*) FROM item_template WHERE entry BETWEEN 1104000 AND 1104306;
SELECT COUNT(*) FROM item_template WHERE entry BETWEEN 1105000 AND 1105306;
SELECT COUNT(*) FROM item_template WHERE entry BETWEEN 1106000 AND 1106306;
SELECT COUNT(*) FROM item_template WHERE entry BETWEEN 1107000 AND 1107306;
SELECT COUNT(*) FROM item_template WHERE entry BETWEEN 1108000 AND 1108306;
```
Then import each tier's item SQL before its matching vendor NPC SQL. The vendor templates clone creature_template entry 61000, which must exist.

All live-table inserts use INSERT IGNORE; no existing item, NPC, or vendor rows are deleted or updated. The only DELETE is on a temporary table used for NPC cloning. If an entry already exists, INSERT IGNORE skips it; it does not refresh it.

## Limitations
The item_template schema has no direct weapon damage min/max columns. Weapon damage is core/client-derived from item level and delay; increasing ItemLevel changes derived damage, but an independent exact damage percentage cannot be encoded safely in SQL alone. Weapon delay is preserved.

Prepared for review only. Not imported into a live DB or tested in-game.


## Tiered Keystone reward cache (+2 to +5)

The complete installer now also creates the reward pools for all 11 supplied dungeons and all four tiers (+2, +3, +4, +5). Each pool contains only the generated items for its own dungeon and tier. A completed run grants one guaranteed random item and has a 50% chance to grant a second item.

- 1,228 item-to-dungeon/tier mappings (307 per tier)
- 44 dedicated loot templates (11 dungeons × 4 tiers)
- Reward chest entry: 900002, using the larger Greater Cache of the Aspects display (11020), scale 2.25
- The reward tier is frozen from the key level used to start the run; timed key upgrades affect the next key, not the current chest.

For +6 through +10 only, use `pars-wow-mythic-keystone-plus6-to-plus10-complete.sql` from a MySQL client that supports SOURCE commands, or import each tier item SQL followed by its vendor SQL. The full +2 through +10 installer is `pars-wow-mythic-keystone-plus2-to-plus5-complete.sql` (the historical filename is retained). For an already imported item catalog, the standalone +2..+5 reward chest SQL is `sql/keystone/world/010_keystone_tiered_reward_cache.sql`. The matching source changes are on branch feature/keystone-tiered-dungeon-reward-chest.
