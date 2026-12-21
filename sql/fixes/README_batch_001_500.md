# Quest audit — batch 001–500

**Repository:** `Arshiya051/ashghali`  
**Branch:** `fix/quest-audit-batch-001-500`  
**Target:** WoWSource434_V10 / Cataclysm 4.3.4 / `world1`  
**Migration:** `2026-12-21_quest_audit_batch_001_500.sql`

## Scope and method

Reviewed all quest-template rows with IDs 1–500 (493 quest records in this range). Cross-checked the quest template, creature and gameobject templates/spawns, quest giver and involved relations, game-event quest relations, item templates, vendor rows, quest POI tables, and relevant 4.3.4 reference data.

The review separates genuinely missing dependencies from:
- quests marked unavailable or removed in Cataclysm;
- event/summoned NPCs that should not have permanent spawn rows;
- items supplied by the quest or sold by an existing vendor;
- NPC templates that exist but are not supposed to be permanently spawned.

## Repairs in this batch

### 1. Frostmane Hold — quest 287

- The quest requires five Frostmane Headhunters (creature entry 1123).
- The creature template was already present and configured as a hostile level 8–9 creature, but the supplied `creature` table had no entry 1123 spawns.
- Added 16 static spawn rows in Frostmane Hold (zone 1, area 135), using the known world positions from the Frostmane Headhunter location dataset.
- Cross-checked the positions and elevations against existing creatures already spawned in the same 4.3.4 cave area.
- Added the missing quest POI group and points so the objective area is shown on the map.

References:
- Wowhead Cata NPC: https://www.wowhead.com/cata/npc=1123/frostmane-headhunter
- Frostmane Headhunter location data: https://stonetavern.app/db/npc/1123

### 2. Children's Week — quests 171 and 172

- The spawn rows at GUID 63806 and 117132 used the old templates 14450 and 14451.
- The correct Cataclysm templates 51988 (Orphan Matron Nightingale) and 51989 (Orphan Matron Battlewail) already existed.
- Repointed those two existing spawns to the Cataclysm templates while preserving their map, coordinates, orientation, phase and GUID.
- Quest 171's Human Orphan is summoned by the whistle; it is not expected to have a permanent spawn.
- Quest 172's Orcish Orphan is also summoned by the whistle; it is not expected to have a permanent spawn.
- Verified that the Foam Sword Rack (item 69057) exists and is sold by Craggle Wobbletop (entry 52358); no vendor or item repair was necessary.
- Added POI markers for the vendor/Matron locations.

References:
- Orphan Matron Nightingale: https://www.wowhead.com/cata/npc=51988/orphan-matron-nightingale
- Orphan Matron Battlewail: https://www.wowhead.com/cata/npc=51989/orphan-matron-battlewail
- Craggle Wobbletop: https://www.wowhead.com/cata/npc=52358/craggle-wobbletop
- Foam Sword Rack: https://www.wowhead.com/cata/item=69057/foam-sword-rack

### 3. Thunder Ale chain — quests 310 and 311

- Confirmed gameobject 270 is `Unguarded Thunder Ale Barrel` and has a live spawn.
- Added the missing `gameobject_involvedrelation` row for quest 310 (turn in at the barrel).
- Added the missing `gameobject_questrelation` row for quest 311 (start from the barrel).
- Existing NPC Marleth Barleybrew (entry 1375), source items, and gameobject spawn were already present.
- Added POI markers for the barrel and Marleth.

References:
- Quest 310: https://www.wowhead.com/cata/quest=310/bitter-rivals
- Quest 311: https://www.wowhead.com/cata/quest=311/return-to-marleth

### 4. Quest map display

Added missing `quest_poi` and `quest_poi_points` data for quests 171, 172, 218, 287, 310 and 311. The QuestPOI table in this dump uses `objIndex=-1` for generic quest POIs; the migration follows that convention.

### 5. Removed quests

Marked the following quests unavailable using the Cataclysm unavailable flag (16384), rather than fabricating missing spawns for content removed or superseded in the Cataclysm-era game data:

- 256 — WANTED: Chok'sul
- 312 — Tundra MacGrann's Stolen Stash
- 319 — A Favor for Evershine
- 325 — Armed and Ready
- 397 — You Have Served Us Well
- 415 — Rejold's New Brew

Their historical relation rows are retained; the unavailable flag prevents them being offered as active quests.

## Remaining issues from batch 001–500

### Quest 1 — custom content mismatch

- Quest title: `Kanrethad's Quest`.
- Its objective references creature entry 20000, whose template name is `Alexander!`.
- Entry 20000 has no spawn and no NPC questgiver flag.
- This is not standard Cataclysm content, and no authoritative location or intended custom NPC data exists in the supplied `w1` snapshot. I did not invent a spawn or rename the NPC.

### Quest 218 — missing Grik'nir's Servant spawn

- The quest template requires creature entry 37514 ten times.
- The creature template exists, but no creature spawn or kill-credit mapping exists in the supplied world snapshot.
- The template currently has NPC flags 3, faction 35 and level 1, which do not describe a normal hostile kill target.
- Wowhead's Cata NPC page does not provide a verified spawn location.
- Added POI markers to the Coldridge Valley cave using the existing Grik'nir and Wayward Fire Elemental positions, but did **not** invent ten creature spawns or alter the template's faction/flags.
- This needs a verified 4.3.4 creature-template/spawn source or a core-side summon/kill-credit design.

### XP audit

For the active quests checked in this batch (including 171, 218, 287, 310 and 311), the existing `RewardXPId` values agree with the Cataclysm reward data. No XP field was changed. The actual XP amount is level-dependent; `RewardXPId` is a scaling-table reference, not a literal XP number.

### Item/vendor audit

- No missing required-item or reward-item templates were found in this ID range.
- Quest 171's Foam Sword Rack vendor path was present: item 69057 exists and NPC 52358 sells it.
- Quest 310/311 source items and gameobject 270 were present.

## Apply and verify

1. Back up `world1`.
2. Apply `2026-12-21_quest_audit_batch_001_500.sql`.
3. Restart WorldServer.
4. Test quests 171, 172, 287, 310 and 311 in game.
5. Check the verification SELECTs at the end of the migration.
6. Keep Quest 1 and Quest 218 on the unresolved list until their custom/missing NPC data is confirmed.

This migration has been checked against the repository dump and reference data, but has **not** been executed against the live MySQL server in this session.
