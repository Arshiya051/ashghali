# Pars-WoW Mythic Dungeon Keystone Equipment (+2 / +3)

This branch contains additive item exports and two separate vendor NPCs.

## Keystone +2
- 307 items; entry range: 1100000–1100306.
- ItemLevel 350, Quality 4 (Epic).
- Positive item stats: +2% over original source values (rounded).
- Original displayid and weapon delay are preserved.
- SQL: `exports/heroic-dungeon-keystone-plus2-items.sql`
- Vendor NPC SQL: `exports/pars-wow-keystone-plus2-vendor-npc.sql`
- NPC entry: 61001; spawn with `.npc add 61001`.

## Keystone +3
- 307 items; entry range: 1101000–1101306.
- ItemLevel 355, Quality 4 (Epic).
- Positive item stats: +3% over original source values (rounded), one percentage point above +2.
- Original displayid and weapon delay are preserved.
- SQL: `exports/heroic-dungeon-keystone-plus3-items.sql`
- Vendor NPC SQL: `exports/pars-wow-keystone-plus3-vendor-npc.sql`
- NPC entry: 61002; spawn with `.npc add 61002`.

## Naming
Both vendors and their subnames use Mythic branding. None of the 307 original item-name strings contained the word "Heroic"; original item names are retained with the Keystone tier and Pars-WoW suffix. Source filenames retain "heroic-dungeon" to identify the original catalog.

## Weapon damage limitation
The actual `item_template` schema has no direct weapon damage min/max fields. Weapon damage is derived by the client/core from ItemLevel and weapon delay. Raising ItemLevel changes derived damage, but an independent exact percentage multiplier cannot safely be applied from SQL alone. Weapon delay and displayid are unchanged.

## Import order
1. Back up the target world database.
2. Check both entry ranges are unused:
   ```sql
   SELECT COUNT(*) FROM item_template WHERE entry BETWEEN 1100000 AND 1100306;
   SELECT COUNT(*) FROM item_template WHERE entry BETWEEN 1101000 AND 1101306;
   ```
3. Import +2 item SQL, then +2 vendor NPC SQL.
4. Import +3 item SQL, then +3 vendor NPC SQL.
5. Spawn NPCs with `.npc add 61001` and `.npc add 61002`.

Live-table inserts use `INSERT IGNORE`; scripts do not delete or overwrite existing item, NPC, or vendor rows. The only DELETE targets a temporary table used while cloning the base NPC. Existing rows at a new entry ID are skipped rather than updated; check ranges before import.

Prepared for review only; not imported into a live database or tested in-game.
