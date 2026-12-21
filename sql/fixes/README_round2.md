# World database log audit — second repair pass

**Target:** WoWSource434_V10 / DeathCore 4.3.4, database `world1`  
**Evidence:** `sql/logs/DBErrors.log` cross-checked against `sql/w1`  
**Migration:** `2026-12-21_world_db_log_fixes_round2.sql`  
**Run order:** after `2026-12-21_world_db_log_fixes.sql`

## Scope of the log review

The latest captured startup block (2026-12-21 17:12:26 through 17:14:02) contains 430 log lines and 65 distinct normalized messages. The log file is cumulative, so older warnings may describe a different database state from the current `w1` dump.

## Additional fixes included

1. **Difficulty-only creature templates:** clear ignored `AIName` / `ScriptName` from linked difficulty variants that have no direct creature spawn. 2,137 affected template rows were verified in the dump; the base template remains the source of AI.
2. **Orphan SmartAI:** remove six rows for entries 53891 and 56162 because neither entry has a creature template or spawn in this world snapshot.
3. **SmartAI links:** repair two links that point to nonexistent event id 1, and redirect the 23196 health event to its existing linked event id 5.
4. **Invalid RAID CLOSED conditions:** remove 13 rows using unsupported `ConditionType=0`. These rows were ignored by the core already; this removes invalid placeholders, not a working raid-lockout system.
5. **Waypoint/movement errors:** reset pathless spawns for Kinelory (2713), Earthen Ring Guide (25324), Reanimated Frost Wyrm (26841), Shadowy Figure (34867), Honor's Stand Officer (37216), and Molten Lord (53115) to stationary movement. The Molten Lord and Kinelory template defaults are also corrected. Panicked Citizens are excluded because pass one attaches their existing waypoint paths.
6. **Quest metadata:** mark quests with MinLevel below 0 or above the 4.3.4 level cap 85 as unavailable; persist the repeatable SpecialFlag for daily quests. This matches the core's own validation behavior.
7. **Quest reward count:** clear the meaningless RewardItemCount1=10 on quest 13649 where RewardItemId1 is zero.
8. **NPC flags:** clear unsupported spellclick flags from 43337/43338 and the empty vendor flag from custom NPC 81000. The core removed these flags at load time anyway.
9. **Broken loot row:** remove item 56287 from reference loot 50001 because item_template has no entry 56287 and the core skips that row.
10. **Creature dialogue:** restore complete 4.3.4 TDB dialogue rows for High Botanist Freywinn (17975) and Commander Sarannis (17976). Copy missing normal dialogue to Ozruk (H) (49654) and the missing death group to High Priestess Azil (H) (49624).

### Upstream dialogue source

The canonical 17975/17976 rows were taken from TrinityCore/TDB_4.3.4_NLU at commit:

`bff0679aa46b2dc0a305a88e66cafa60eb27c1ec`

- `old/updates_02/202_2012_12_26_01_world_creature_text.sql`
- `old/updates_02/202_2013_01_01_01_world_creature_text.sql`

## Remaining issues requiring original data or core/client verification

### 1. Missing reference loot definitions

- **31151:** used by many creature loot rows, but no `reference_loot_template` definition exists. Child references 311511–311516 exist, but this core's loot processing does not safely support using several nested reference rows as one random group. Creating a guessed parent could cause multiple items to drop or change loot probabilities.
- **50010:** also used as a reference ID but has no `reference_loot_template` definition. Do not copy the creature template/loot table for creature entry 50010 into the reference table; those are different concepts.
- **8388608:** caused by the signed MEDIUMINT overflow from custom reference IDs 9000001–9000004; pass one remaps those references to 8000001–8000004. This error should disappear after pass one is applied.

### 2. Creature models / client DBC

- **Vale Moth (16520):** template uses display ID 37566, but the server reports no usable display record. A `creature_model_info` row alone cannot create a missing `CreatureDisplayInfo.dbc` record.
- **Bonechewer Taskmaster (23028):** all four model IDs are zero. A valid 4.3.4 display ID must be recovered from the matching client DBC or a known-good 4.3.4 world database.
- Do not guess display IDs; a wrong ID can produce invisible or malformed creatures.

### 3. Quest data requiring restoration

The current log reports these blockers:

- Quests 14454, 24443, 24445: missing source item 49461.
- Quests 29466 and 29569: missing required items 71961 and 72125.
- Quest 29470: missing gameobject 209308.
- Quest 14426: missing gameobject 196830.
- Quest 9489: required spell 1243 is absent.
- Quest 12493: spell 5143 does not have the required quest-complete/send-event effect.
- Quest 10559: ZoneOrSort 3535 does not exist in the loaded zone data.
- Quest 11425: title ID 70 is absent from CharTitles data.
- Reward spells missing from SpellStore: 13820 (quest 1661), 1413 (7603), 34768 (9712), 23215 (7647), 17044 (8869), 28300 (9168), 34766 (9737), and 12821 (3581). Quest 28720 also references missing display spell 92107.
- Spell 12821 also attempts to teach invalid spell 12566.

These need matching 4.3.4 item/gameobject/spell/CharTitles data or deliberate quest redesign. Clearing the fields would make some quests incomplete or remove intended rewards, so they were not changed. IDs 49461 and 72125 also appear as spell IDs in the upstream 4.3.4 update set, which is further evidence that those quest item fields may contain the wrong kind of ID rather than a recoverable missing item.

### 4. Missing dialogue still unresolved

No reliable 4.3.4 source rows were found for these missing text groups:

- Blazing Talon Initiate (53896), group 4.
- Mechano-Lord Capacitus (19219), group 4.
- Sulfuras, Hand of Ragnaros (53420).
- Dragon Soul ending NPCs: Alexstrasza (56630), Kalecgos (56664), Ysera (56665), Nozdormu (56666).
- High Priestess Azil (H) (49624), group 4.

The known base dialogue was copied where a matching base group exists; no dialogue was invented for missing groups.

### 5. Other issues outside the current world SQL snapshot

- **Keystone SQL syntax:** the log contains a query using `CAST(... AS DOUBLE)`. This query is not present in this SQL repository; the fix belongs in the Keystone module/source. For MySQL 5.7, use a supported type such as `DECIMAL(10,4)` or remove the unnecessary cast.
- **Duplicate mail ID 4645:** this is a character-database/mail-ID generation issue, not a `world1` table issue. It needs inspection of the live `characters1.mail` table and the core's mail ID allocator.
- **Other historical waypoint GUIDs:** some logged spawns (for example Channel Target, Defiled Earth Rager, Amani'shi Savage/Scout, and Conflagration) are not present in the current `sql/w1/obj_creature.sql` snapshot. They cannot be safely changed here; the log may be from an older/different live database.
- **Grouped condition warning:** the SourceGroup 17862 warning is associated with the invalid loot condition removed in pass one. If it remains after both migrations, inspect the fresh log and remaining conditions for that source group.
- **Historical loot/vendor messages:** the log says creature loot entry 53680 is missing, but the current `w1` dump contains both creature template 53680 (Blazing Broodmother) and its loot rows. The current `npc_vendor` rows also all point to existing creature templates. These appear to be stale messages from an earlier database state, so no destructive cleanup was made.
- **Registered scripts without DB assignments:** messages such as `Script named 'npc_slipstream_raid' does not have a script name assigned in database` mean the core registered a script that currently has no database binding. They are not missing SQL records and are not runtime DB failures.

## Apply and verify

1. Back up `world1`.
2. Run pass one: `2026-12-21_world_db_log_fixes.sql`.
3. Run this pass two migration.
4. Restart WorldServer and capture a fresh DBErrors.log.
5. Compare the fresh log only; the committed log file is cumulative and includes older database states.

The SQL was checked against the repository's table definitions and rows. It has not been executed against the live MySQL server in this session.
