# Quest audit — IDs 1–500 (first pass)

Repository: `Arshiya051/ashghali`  
Branch: `fix/quest-audit-1-500-frostmane-spawns-2026-12-22`  
Database: `world1` (Cataclysm 4.3.4 schema)

## Scope and method

- Read the real SQL dumps in `sql/w1`, including `quest_template`, creature/gameobject quest relations, creature/gameobject templates and spawns, item templates, loot templates, quest POI and POI points, SmartAI and condition data.
- The quest template contains **493 records** whose IDs fall in the 1–500 interval (the ID range is sparse; it is not 500 consecutive records).
- The first pass checks relation integrity, objective templates/spawns, item references, POI presence and possible script/kill-credit substitutes. A missing direct spawn is not automatically an error: kill-credit templates and scripted summons must be resolved first.

## Confirmed repairs in this change

### Quest 46 — Bounty on Murlocs (quest-item drop tuning)

- Quest 46 is present as a normal quest in the Cataclysm database and has its creature giver/ender relations.
- It requires **8** of item **780**, Torn Murloc Fin.
- Item 780 exists in `item_template`.
- Its two source creatures are present and spawned: entry 46 (Murloc Forager, 78 spawns) and entry 732 (Murloc Lurker, 53 spawns).
- The current quest-specific loot chances were **45%** and **44%** (stored as negative quest-item chances).
- This migration raises only those two rows to **75%**. It does not raise the drop chance for item 780 on unrelated creatures.

Reference: https://www.wowhead.com/cata/quest=46/bounty-on-murlocs and https://www.wowhead.com/cata/item=780/torn-murloc-fin


### Quest 287 — Frostmane Hold

- Quest objective: kill 5 Frostmane Headhunters, creature entry **1123**.
- `creature_template` entry 1123 exists (level 8–9, hostile to both factions).
- Before this repair, `creature` contained **zero** spawns for entry 1123.
- Quest giver/ender relations and `quest_poi` / `quest_poi_points` data already exist.
- Added five static spawn points on map 0, zone 1, area 135, with 90-second respawn. The migration omits GUIDs so MySQL assigns them, and checks for nearby existing spawns before inserting; it is safe to re-run.

References:
- Cataclysm quest objective and quest giver/ender: https://www.wowhead.com/cata/quest=287/frostmane-hold
- Cataclysm NPC reference: https://www.wowhead.com/cata/npc=1123/frostmane-headhunter
- Historical Frostmane Hold spawn coordinates: https://database.stonetavern.app/npc/1123-frostmane-headhunter

**Coordinate caveat:** the exact world coordinates are from a historical Classic 1.12.1 reference, not a dedicated 4.3.4 dump. They were cross-checked against existing 4.3.4 spawns around the same cave (map 0 / zone 1 / area 135). Only five positions are added to satisfy the five-kill objective. This should still be verified in-game before applying the same method to other missing spawns.

## Findings that must not be “fixed” blindly

- All **341 distinct required item IDs** referenced by these 493 quest records have matching `item_template` rows.
- Some apparent missing objective spawns are kill-credit proxies. Example: Quest 218 references entry 37514, but entry 37507 has `KillCredit1=37514` and 41 existing spawns. Adding 37514 as a new spawn would be incorrect.
- Eight quest IDs in this range have no `quest_poi` / `quest_poi_points` rows: **73, 108, 241, 316, 326, 352, 390, 406**. Absence of POI data is not by itself proof of a defect; client DBC/map data and quest behavior must be checked before inventing coordinates.
- `RewardXPId` is an index into client QuestXP data. The relevant DBC file is not part of `sql/w1`; no XP index was changed based only on SQL.
- `Method`, `Type`, `Flags` and `SpecialFlags` must be interpreted using this core's enum definitions. They must not be changed merely because a value looks unusual.
- A quest with no creature/gameobject relation may be item-started, auto-accepted, script-started, event-gated, chain-driven, or obsolete. It is not safe to add a random giver.
- Several early quest IDs are explicitly marked unavailable/obsolete in Cataclysm references (for example 5, 6, 7, 9, 12, 13, 14, 17 and 22). They are intentionally not reactivated in this change.

## Loot-rate policy

The requested 70% minimum is applied only after identifying the actual active quest source. Quest 46 is the first verified example in this range and its two correct loot rows are raised to 75% in this PR. A quest item may be provided by the quest, created by a script, obtained from a gameobject, or appear in unrelated loot tables. Raising every row for a shared item ID would incorrectly increase drops across unrelated creatures. No global loot-rate inflation is included in this first repair.

## Not yet complete

This is **not** a declaration that all 493 quests have passed in-game testing. The remaining records still need source-by-source review for current Cataclysm availability, quest giver/ender, item/GO source, event/condition/script behavior, XP DBC values and map markers. This PR contains one confirmed missing-spawn repair and the audit notes supporting it.
