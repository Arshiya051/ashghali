# Pars-WoW Cataclysm Heroic Loot Catalog

This is a research catalog for the 11 Keystone dungeons. The lists below are boss loot tables for Heroic difficulty, transcribed from Cataclysm Classic dungeon loot guides and cross-checked against the Cataclysm 4.3-era progression model. They are **reference lists**, not yet approved SQL/vendor data.

## Important validation status
- The external guides are for Cataclysm Classic (4.4.x), while Pars-WoW runs 4.3.4. Item availability and boss assignment must be verified against 4.3.4 data before NPC distribution.
- Item names are listed first. Item entry IDs, item level, stats, class/armor restrictions, faction/race restrictions, and actual presence in `world1.item_template` are the next validation pass.
- Trash drops, quest rewards, bonus chests, mounts, crafting reagents, and non-boss rewards are excluded from the boss equipment lists unless explicitly marked.
- Identical boss loot tables for Normal/Heroic in early dungeons are recorded as Heroic boss tables, matching the published guides. Zul'Aman and Well of Eternity are Heroic-only.
- Do not distribute Dragon Soul gear through these 11 dungeon NPCs by default. Keep it as a separate endgame tier.

## 11 dungeon lists
1. [Blackrock Caverns](blackrock-caverns.md) — Map 645
2. [The Stonecore](the-stonecore.md) — Map 725
3. [The Vortex Pinnacle](the-vortex-pinnacle.md) — Map 657
4. [Shadowfang Keep](shadowfang-keep.md) — Map 33
5. [The Deadmines](the-deadmines.md) — Map 36
6. [Zul'Aman](zul-aman.md) — Map 568
7. [Throne of the Tides](throne-of-the-tides.md) — Map 643
8. [Halls of Origination](halls-of-origination.md) — Map 644
9. [Grim Batol](grim-batol.md) — Map 670
10. [Lost City of the Tol'vir](lost-city-of-the-tolvir.md) — Map 755
11. [Well of Eternity](well-of-eternity.md) — Map 939

[Dragon Soul separate-tier overview](dragon-soul-overview.md)

## Dragon Soul recommendation
Dragon Soul is a separate raid tier: Normal drops item level 397 (403 from the final Deathwing encounters) and Heroic drops 410 (416 from the final Deathwing encounters). Tier 13 tokens cover head, shoulders, chest, gloves, and legs. It has broad class coverage but is much higher progression than dungeon gear. If used, create a separate raid-reward tier/vendor rather than replacing the dungeon pool.

## Next validation pass
For every listed item:
1. Resolve the Cataclysm 4.3.4 item entry ID.
2. Check `world1.item_template` for existence and compare item name, quality, item level, inventory type, class/subclass, and allowable class/race masks.
3. Match the exact boss loot entry in the 4.3.4 `creature_loot_template` / reference loot tables.
4. Tag class/spec/role usability and identify missing slots/classes before NPC assignment.

## Sources
- Wowhead Cataclysm Classic dungeon loot guides (boss-by-boss Normal/Heroic tables): https://www.wowhead.com/cata/guide/dungeons-overview
- Well of Eternity guide and boss-drop table: https://www.warcrafttavern.com/cataclysm/guides/well-of-eternity-dungeon-guide/
- Dragon Soul loot and item levels: https://www.wowhead.com/cata/guide/raids/dragon-soul/loot
- Dragon Soul encounter overview: https://www.wowhead.com/cata/zone=5892/dragon-soul
