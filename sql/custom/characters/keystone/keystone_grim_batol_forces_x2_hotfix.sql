-- PARS-WOW | Grim Batol Enemy Forces x2 hotfix
-- Target: characters database; world1 is the authoritative spawn source.
-- MySQL 5.7 / SQLyog compatible. Safe to re-run.
--
-- All 32 configured non-boss trash entries now award 2 forces per kill.
-- The target remains CEIL(296 Heroic spawns * 2 * 0.40) = 237.
-- Do NOT change 0.40 to 0.80: that would double the completion target too.

USE `characters`;

START TRANSACTION;

-- Double every non-boss creature's credit. Setting the value to 2 (instead
-- of multiplying) makes this migration idempotent when re-run.
UPDATE `keystone_creature_forces`
SET `forces_value` = 2
WHERE `map_id` = 670
  AND (`difficulty_mask` & 2) <> 0
  AND `is_boss` = 0;

-- Keep the same effective completion requirement as before the credit change.
-- Recompute it from current Heroic spawn rows after values have been set to 2.
UPDATE `keystone_dungeon_config` cfg
INNER JOIN
(
    SELECT
        f.map_id,
        CEIL(SUM(spawns.spawn_count * f.forces_value) * 0.40) AS required_forces
    FROM `keystone_creature_forces` f
    INNER JOIN
    (
        SELECT map, id, COUNT(*) AS spawn_count
        FROM `world1`.`creature`
        WHERE map = 670
          AND (spawnMask & 2) <> 0
        GROUP BY map, id
    ) spawns
      ON spawns.map = f.map_id
     AND spawns.id = f.creature_entry
    WHERE f.map_id = 670
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
SET cfg.required_forces = GREATEST(1, pool.required_forces)
WHERE cfg.map_id = 670;

COMMIT;

-- Verification: expected 32 force rows, every row value 2, and
-- required_forces = 237 when the Heroic spawn inventory is unchanged (296).
SELECT
    f.creature_entry,
    ct.name AS creature_name,
    f.forces_value,
    COUNT(c.guid) AS heroic_spawn_count,
    COUNT(c.guid) * f.forces_value AS total_force_credit,
    CASE WHEN f.forces_value = 2 THEN 'OK' ELSE 'CHECK' END AS status
FROM `keystone_creature_forces` f
LEFT JOIN `world1`.`creature_template` ct
  ON ct.entry = f.creature_entry
LEFT JOIN `world1`.`creature` c
  ON c.map = f.map_id
 AND c.id = f.creature_entry
 AND (c.spawnMask & 2) <> 0
WHERE f.map_id = 670
  AND (f.difficulty_mask & 2) <> 0
  AND f.is_boss = 0
GROUP BY f.creature_entry, ct.name, f.forces_value
ORDER BY f.creature_entry;

SELECT
    cfg.map_id,
    cfg.required_forces,
    SUM(spawns.spawn_count * f.forces_value) AS available_enemy_forces,
    COUNT(DISTINCT f.creature_entry) AS configured_trash_entries,
    CASE
      WHEN cfg.required_forces = 237 THEN 'EXPECTED_237'
      ELSE 'CHECK_REQUIRED_FORCES'
    END AS target_check
FROM `keystone_dungeon_config` cfg
INNER JOIN `keystone_creature_forces` f
  ON f.map_id = cfg.map_id
 AND (f.difficulty_mask & 2) <> 0
 AND f.is_boss = 0
INNER JOIN
(
    SELECT map, id, COUNT(*) AS spawn_count
    FROM `world1`.`creature`
    WHERE map = 670
      AND (spawnMask & 2) <> 0
    GROUP BY map, id
) spawns
  ON spawns.map = f.map_id
 AND spawns.id = f.creature_entry
WHERE cfg.map_id = 670
GROUP BY cfg.map_id, cfg.required_forces;
