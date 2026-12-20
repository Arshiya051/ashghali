-- ============================================================================
-- PARS-WOW | Blackrock Caverns Enemy Forces correction
-- Target: characters1; reads the live spawn inventory from world1.
-- MySQL 5.7 / SQLyog.
--
-- Entry 39842 is NPC_LAVA_SPOUT_TRIGGER (invisible encounter effect), not a
-- killable dungeon enemy. Remove any stale force mapping and recalculate the
-- Heroic target as CEIL(80% of the remaining configured live spawn pool).
--
-- This migration does NOT change creature spawns or templates.
-- ============================================================================
USE `characters1`;

START TRANSACTION;

-- Idempotent cleanup: safe whether or not an older local DB had this row.
DELETE FROM `keystone_creature_forces`
WHERE `map_id` = 645
  AND `creature_entry` = 39842;

-- Recalculate from actual Heroic spawn rows (spawnMask bit 2), using only
-- configured, non-boss Enemy Forces entries. Each database spawn contributes
-- its configured weight exactly once to the available pool.
UPDATE `keystone_dungeon_config` cfg
INNER JOIN
(
    SELECT
        f.map_id,
        SUM(f.forces_value) AS available_forces
    FROM `keystone_creature_forces` f
    INNER JOIN `world1`.`creature` c
        ON c.map = f.map_id
       AND c.id = f.creature_entry
       AND (c.spawnMask & 2) <> 0
    WHERE f.map_id = 645
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
      AND f.creature_entry <> 39842
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
SET cfg.required_forces = CEIL(pool.available_forces * 0.80)
WHERE cfg.map_id = 645;

COMMIT;

-- Verification 1: the trigger must not be present in the force table.
SELECT
    COUNT(*) AS entry_39842_force_rows,
    CASE WHEN COUNT(*) = 0 THEN 'PASS_EXCLUDED' ELSE 'FAIL_STILL_CONFIGURED' END AS status
FROM `keystone_creature_forces`
WHERE map_id = 645 AND creature_entry = 39842;

-- Verification 2: live Heroic pool and recalculated 80% target.
SELECT
    cfg.map_id,
    COALESCE(pool.available_forces, 0) AS available_heroic_forces,
    cfg.required_forces AS required_forces_80_percent,
    CASE
        WHEN pool.available_forces IS NULL THEN 'NO_CONFIGURED_HEROIC_POOL'
        WHEN cfg.required_forces = CEIL(pool.available_forces * 0.80) THEN 'PASS'
        ELSE 'CHECK_REQUIRED_FORCES'
    END AS calculation_status
FROM `keystone_dungeon_config` cfg
LEFT JOIN
(
    SELECT
        f.map_id,
        SUM(f.forces_value) AS available_forces
    FROM `keystone_creature_forces` f
    INNER JOIN `world1`.`creature` c
        ON c.map = f.map_id
       AND c.id = f.creature_entry
       AND (c.spawnMask & 2) <> 0
    WHERE f.map_id = 645
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
      AND f.creature_entry <> 39842
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
WHERE cfg.map_id = 645;

-- Verification 3: force entries that have no matching Heroic DB spawn.
SELECT
    f.creature_entry,
    ct.name,
    f.forces_value,
    COUNT(c.guid) AS matching_heroic_spawns
FROM `keystone_creature_forces` f
LEFT JOIN `world1`.`creature_template` ct
    ON ct.entry = f.creature_entry
LEFT JOIN `world1`.`creature` c
    ON c.map = f.map_id
   AND c.id = f.creature_entry
   AND (c.spawnMask & 2) <> 0
WHERE f.map_id = 645
  AND (f.difficulty_mask & 2) <> 0
  AND f.is_boss = 0
GROUP BY f.creature_entry, ct.name, f.forces_value
HAVING COUNT(c.guid) = 0
ORDER BY f.creature_entry;
