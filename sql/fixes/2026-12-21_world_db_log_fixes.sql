-- Pars-WoW / WoWSource434_V10
-- World database repairs derived from sql/logs/DBErrors.log and sql/w1.
-- Target schema: MySQL 5.7 / world1 (DeathCore 4.3.4 schema in this repository).
-- Safe to re-run. Back up world1 before applying.
--
-- IMPORTANT:
--   1. Import the base sql/w1 dump first.
--   2. Run this file against the imported world1 database.
--   3. Restart worldserver and inspect the new DBErrors.log.
--
-- This migration deliberately does NOT fabricate missing loot rows for
-- reference 31151, nor does it delete unresolved SmartAI / raid-lockout data.

USE `world1`;

-- ---------------------------------------------------------------------------
-- 1) Repair four custom reference-loot IDs that overflow MEDIUMINT signed.
--
-- reference_loot_template.entry is MEDIUMINT UNSIGNED, but mincountOrRef in
-- the loot tables is signed MEDIUMINT (range -8388608..8388607). The old
-- references 9000001..9000004 overflowed to -8388608, so the core attempted
-- to load reference 8388608. These IDs are unused in the dump and the new IDs
-- remain below the signed MEDIUMINT limit.
-- ---------------------------------------------------------------------------

UPDATE `reference_loot_template`
SET `entry` = CASE `entry`
    WHEN 9000001 THEN 8000001
    WHEN 9000002 THEN 8000002
    WHEN 9000003 THEN 8000003
    WHEN 9000004 THEN 8000004
    ELSE `entry`
END
WHERE `entry` IN (9000001, 9000002, 9000003, 9000004);

-- Update mincountOrRef before item because MySQL evaluates SET assignments
-- from left to right. In these reference rows, item repeats the reference ID.
UPDATE `creature_loot_template`
SET
    `mincountOrRef` = CASE `item`
        WHEN 9000001 THEN -8000001
        WHEN 9000002 THEN -8000002
        WHEN 9000003 THEN -8000003
        WHEN 9000004 THEN -8000004
        ELSE `mincountOrRef`
    END,
    `item` = CASE `item`
        WHEN 9000001 THEN 8000001
        WHEN 9000002 THEN 8000002
        WHEN 9000003 THEN 8000003
        WHEN 9000004 THEN 8000004
        ELSE `item`
    END
WHERE `mincountOrRef` = -8388608
  AND `item` IN (9000001, 9000002, 9000003, 9000004);

UPDATE `gameobject_loot_template`
SET
    `mincountOrRef` = CASE `item`
        WHEN 9000001 THEN -8000001
        WHEN 9000002 THEN -8000002
        WHEN 9000003 THEN -8000003
        WHEN 9000004 THEN -8000004
        ELSE `mincountOrRef`
    END,
    `item` = CASE `item`
        WHEN 9000001 THEN 8000001
        WHEN 9000002 THEN 8000002
        WHEN 9000003 THEN 8000003
        WHEN 9000004 THEN 8000004
        ELSE `item`
    END
WHERE `mincountOrRef` = -8388608
  AND `item` IN (9000001, 9000002, 9000003, 9000004);

-- ---------------------------------------------------------------------------
-- 2) Attach the existing Panicked Citizen waypoint paths.
--
-- waypoint_data already contains paths whose IDs equal these six creature
-- GUIDs. The creature spawns use MovementType=2, but had no creature_addon
-- path_id, so the core tried to load path 0.
-- ---------------------------------------------------------------------------

INSERT INTO `creature_addon` (`guid`, `path_id`)
VALUES
    (261592, 261592),
    (261593, 261593),
    (261594, 261594),
    (261595, 261595),
    (261596, 261596),
    (261597, 261597)
ON DUPLICATE KEY UPDATE
    `path_id` = VALUES(`path_id`);

-- ---------------------------------------------------------------------------
-- 3) Remove creature_addon rows whose creature spawn no longer exists.
--
-- A creature_addon row without a matching creature GUID cannot be applied.
-- This only removes orphaned addon metadata; it does not delete any spawn.
-- ---------------------------------------------------------------------------

DELETE ca
FROM `creature_addon` AS ca
LEFT JOIN `creature` AS c ON c.`guid` = ca.`guid`
WHERE c.`guid` IS NULL;

-- ---------------------------------------------------------------------------
-- 4) Remove one stale loot condition.
--
-- conditions contains a condition for item 22927 in creature loot entry
-- 17862, but that item is absent from that loot entry. The matching condition
-- for entry 20521 is retained because that loot row does exist.
-- ---------------------------------------------------------------------------

DELETE FROM `conditions`
WHERE `SourceTypeOrReferenceId` = 1
  AND `SourceGroup` = 17862
  AND `SourceEntry` = 22927
  AND `SourceId` = 0
  AND `ElseGroup` = 0
  AND `ConditionTypeOrReference` = 7
  AND `ConditionTarget` = 0
  AND `ConditionValue1` = 171
  AND `ConditionValue2` = 1
  AND `ConditionValue3` = 0;

-- ---------------------------------------------------------------------------
-- 5) Persist removal of a flags_extra bit that this exact core rejects.
--
-- The log says the core removes 268435456 at load time. Removing the same bit
-- in the database avoids repeating the warning on every startup.
-- ---------------------------------------------------------------------------

UPDATE `creature_template`
SET `flags_extra` = `flags_extra` & ~268435456
WHERE (`flags_extra` & 268435456) <> 0;

-- ---------------------------------------------------------------------------
-- Post-migration verification queries (read-only).
-- Expected: zero rows for each query below.
-- ---------------------------------------------------------------------------

SELECT 'bad reference IDs' AS check_name, `entry` AS offending_id
FROM `reference_loot_template`
WHERE `entry` IN (9000001, 9000002, 9000003, 9000004);

SELECT 'overflowed loot references' AS check_name, `entry`, `item`, `mincountOrRef`
FROM `creature_loot_template`
WHERE `mincountOrRef` = -8388608
  AND `item` IN (9000001, 9000002, 9000003, 9000004)
UNION ALL
SELECT 'overflowed gameobject references', `entry`, `item`, `mincountOrRef`
FROM `gameobject_loot_template`
WHERE `mincountOrRef` = -8388608
  AND `item` IN (9000001, 9000002, 9000003, 9000004);

SELECT 'orphan creature_addon' AS check_name, ca.`guid`
FROM `creature_addon` AS ca
LEFT JOIN `creature` AS c ON c.`guid` = ca.`guid`
WHERE c.`guid` IS NULL;

SELECT 'invalid flags_extra bit' AS check_name, `entry`, `flags_extra`
FROM `creature_template`
WHERE (`flags_extra` & 268435456) <> 0;

SELECT 'Panicked Citizen path link' AS check_name, `guid`, `path_id`
FROM `creature_addon`
WHERE `guid` IN (261592, 261593, 261594, 261595, 261596, 261597)
  AND `path_id` <> `guid`;
