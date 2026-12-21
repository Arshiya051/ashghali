# World database log audit and repairs

**Target:** WoWSource434_V10 / DeathCore 4.3.4 world database snapshot in `sql/w1`  
**Evidence:** `sql/logs/DBErrors.log` and `sql/logs/Server.log`  
**Migration:** `2026-12-21_world_db_log_fixes.sql`

## What was inspected

- `DBErrors.log`: 103,492 non-empty log lines and 2,074 distinct normalized messages.
- `Server.log`: 2,641 non-empty lines; latest captured startup is 2026-12-21 17:12:06.
- Related world tables were cross-checked, including creature templates/spawns/addons, waypoint data, conditions, SmartAI, and creature/gameobject/reference loot templates.

The log files are cumulative. Repeated occurrences are not equivalent to unique database defects. Some older warnings also refer to a database state that differs from the current `w1` snapshot.

## Repairs included in the migration

### 1. Custom loot-reference overflow

The four custom reference entries `9000001` through `9000004` exist in `reference_loot_template`, and the creature/gameobject loot rows attempt to reference them. However, `mincountOrRef` is a signed `MEDIUMINT`, whose negative range ends at `-8388608`. The attempted values `-9000001` through `-9000004` therefore overflowed to `-8388608`. The core then looked for reference ID `8388608`, which does not exist.

The migration remaps those four reference IDs to `8000001` through `8000004` and updates the matching loot rows. These IDs are within the signed range and were checked as unused in the relevant loot files.

### 2. Panicked Citizen waypoint paths

The six spawns `261592` through `261597` have matching waypoint paths in `waypoint_data`, with path IDs equal to their GUIDs. Their `creature_addon` rows were absent, leaving `path_id=0` at runtime. The migration inserts the correct path links.

### 3. Orphan creature addons

The latest startup reports ten addon GUIDs with no corresponding row in `creature`. The migration removes orphan addon rows by a left-join check. It does not delete creature spawns.

### 4. Stale loot condition

A condition exists for item `22927` under creature loot entry `17862`, but that item is not present in that loot entry. The matching condition for loot entry `20521` is retained because the corresponding loot row exists. Only the invalid `17862` condition is removed.

### 5. Rejected creature flag

The core reports that `flags_extra` bit `268435456` is disallowed and removes it while loading templates. The migration clears the same bit in the database so it does not return on each startup.

## Issues identified but intentionally not guessed

- **Missing reference loot ID 31151:** many loot rows refer to reference `31151`, but that reference entry has no definition in `reference_loot_template`. The definitions `311511` through `311516` are separate entries and cannot safely be assumed to be the missing `31151` definition. Creating an empty reference would only hide the warning and would not restore loot. The original item list/chances for reference `31151` must be recovered from a known-good 4.3.4 database or the original source backup.
- **Invalid ConditionType 0 raid-lockout rows:** the log rejects these rows. Their comments indicate custom RAID CLOSED messages for several raids. Replacing the condition type with an arbitrary valid condition could change instance access, so these rows are not modified without matching core condition-handler logic.
- **Missing SmartAI creature templates 53891 and 56162:** SmartAI rows exist, but the corresponding creature templates are absent from this snapshot. Deleting the AI rows would discard encounter behavior; fabricating creature templates without their model, faction, spells, and difficulty data would be unsafe.
- **Creature 16520 (Vale Moth) has no usable model:** the template points at model ID 37566, but the log says no model is defined. A valid Cataclysm display/model mapping must be verified before changing it.
- **Difficulty-entry AIName/ScriptName warnings:** the core explicitly says it uses the base creature's AIName/ScriptName instead. Bulk-clearing those fields could break a difficulty entry if it is also spawned as a normal creature, so no mass update was made.
- **Shadowy Figure waypoint warning:** spawn GUID 236765 has movement type 2 but no matching waypoint path in the supplied `waypoint_data`. No invented route was added.
- **Older vendor warnings for entry 59954:** the historical log contains these warnings, but `creature_template` in the current snapshot now contains entry 59954. This appears already resolved in the current dump and was not altered.

## Apply and verify

1. Back up the target `world1` database.
2. Import the base `sql/w1` snapshot if building a fresh database.
3. Execute `2026-12-21_world_db_log_fixes.sql` against `world1`.
4. Restart WorldServer and review the newly generated log, rather than comparing only against the cumulative historical log.
5. Keep the unresolved items above open until their original data or matching core behavior is verified.

The migration is idempotent and includes read-only verification queries at the end. It has been cross-checked against the repository SQL definitions and data; it has **not** been executed against the user's live MySQL server in this session.
