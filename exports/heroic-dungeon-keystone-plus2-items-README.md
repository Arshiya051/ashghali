# Pars-WoW Mythic Keystone Equipment (+2 through +5)

Each tier has 307 items, its own unique entry range, and its own vendor NPC. All item stats are calculated from original source templates (not compounded from the previous tier).

| Tier | Stat increase | ItemLevel | Entry range | Vendor NPC |
|---|---:|---:|---|---:|
| +2 | +2% | 350 | 1100000–1100306 | 61001 |
| +3 | +3% | 355 | 1101000–1101306 | 61002 |
| +4 | +4% | 360 | 1102000–1102306 | 61003 |
| +5 | +5% | 365 | 1103000–1103306 | 61004 |

All tiers retain original displayid and weapon delay. Quality is Epic (4). All positive stat_value1..stat_value10 values are multiplied by the tier's percentage over the original item and rounded to the nearest integer.

## Heroic tooltip vs Mythic label

The green "Heroic" tooltip is triggered by bit 0x08 in the item_template Flags field. This branch clears only that bit for all four tiers while preserving every other flag. This removes the green Heroic label. The client itself supplies the literal text and green presentation; changing it to a purple "Mythic" label requires a client-side patch/modification. SQL alone cannot change that client-rendered text or its color. The SQL files therefore do not falsely claim to create the purple label.

## Files
- +2 items: `heroic-dungeon-keystone-plus2-items.sql`; vendor: `pars-wow-keystone-plus2-vendor-npc.sql`
- +3 items: `heroic-dungeon-keystone-plus3-items.sql`; vendor: `pars-wow-keystone-plus3-vendor-npc.sql`
- +4 items: `heroic-dungeon-keystone-plus4-items.sql`; vendor: `pars-wow-keystone-plus4-vendor-npc.sql`
- +5 items: `heroic-dungeon-keystone-plus5-items.sql`; vendor: `pars-wow-keystone-plus5-vendor-npc.sql`

Spawn commands:
- `.npc add 61001` (+2)
- `.npc add 61002` (+3)
- `.npc add 61003` (+4)
- `.npc add 61004` (+5)

## Import
Back up the world database first. Check each range is unused:
```sql
SELECT COUNT(*) FROM item_template WHERE entry BETWEEN 1100000 AND 1100306;
SELECT COUNT(*) FROM item_template WHERE entry BETWEEN 1101000 AND 1101306;
SELECT COUNT(*) FROM item_template WHERE entry BETWEEN 1102000 AND 1102306;
SELECT COUNT(*) FROM item_template WHERE entry BETWEEN 1103000 AND 1103306;
```
Then import each tier's item SQL before its matching vendor NPC SQL. The vendor templates clone creature_template entry 61000, which must exist.

All live-table inserts use INSERT IGNORE; no existing item, NPC, or vendor rows are deleted or updated. The only DELETE is on a temporary table used for NPC cloning. If an entry already exists, INSERT IGNORE skips it; it does not refresh it.

## Limitations
The item_template schema has no direct weapon damage min/max columns. Weapon damage is core/client-derived from item level and delay; increasing ItemLevel changes derived damage, but an independent exact damage percentage cannot be encoded safely in SQL alone. Weapon delay is preserved.

Prepared for review only. Not imported into a live DB or tested in-game.
