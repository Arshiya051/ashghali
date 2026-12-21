-- ============================================================================
-- PARS-WOW | The Vortex Pinnacle live-spawn correction (Map 657)
-- Target: characters1; reads the live world1 database.
-- MySQL 5.7 / SQLyog compatible. Safe to re-run.
--
-- The uploaded world1 snapshot contains no creature spawn for entry 45572
-- (Howling Gale). The runtime only credits database-spawned creatures, so
-- keeping this objective row makes the readiness gate fail and can never
-- contribute Enemy Forces. Remove it, recalculate the target from the live
-- Heroic spawn pool, then enable only if every objective/item/script gate
-- passes.
-- ============================================================================

USE `characters1`;

START TRANSACTION;

DELETE FROM `keystone_creature_forces`
WHERE `map_id` = 657
  AND `creature_entry` = 45572;

-- 80% of the actual spawn-weighted pool, counting each live Heroic spawn once.
UPDATE `keystone_dungeon_config` cfg
INNER JOIN
(
    SELECT
        f.map_id,
        CEIL(SUM(f.forces_value) * 0.80) AS required_forces
    FROM `keystone_creature_forces` f
    INNER JOIN `world1`.`creature` c
        ON c.map = f.map_id
       AND c.id = f.creature_entry
       AND (c.spawnMask & 2) <> 0
    WHERE f.map_id = 657
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
SET cfg.required_forces = GREATEST(1, pool.required_forces)
WHERE cfg.map_id = 657;

-- Enable only when the exact three boss slots, every force row, the live
-- force capacity, the dungeon script binding, and all 19 client item bindings
-- are present in the uploaded databases.
UPDATE `keystone_dungeon_config` cfg
SET cfg.enabled = 1
WHERE cfg.map_id = 657
  AND cfg.required_forces > 0
  AND EXISTS
  (
      SELECT 1
      FROM `world1`.`instance_template` it
      WHERE it.map = 657
        AND it.script = 'instance_the_vortex_pinnacle'
  )
  AND
  (
      SELECT COUNT(DISTINCT b.boss_id)
      FROM `keystone_boss_data` b
      INNER JOIN `world1`.`creature_template` ct
          ON ct.entry = b.creature_entry
      INNER JOIN `world1`.`creature` c
          ON c.map = b.map_id
         AND c.id = b.creature_entry
         AND (c.spawnMask & 2) <> 0
      WHERE b.map_id = 657
        AND (b.difficulty_mask & 2) <> 0
        AND b.boss_id IN (0, 1, 2)
  ) = 3
  AND
  (
      SELECT COUNT(*)
      FROM `keystone_boss_data` b
      WHERE b.map_id = 657
        AND (b.difficulty_mask & 2) <> 0
  ) = 3
  AND NOT EXISTS
  (
      SELECT 1
      FROM `keystone_creature_forces` f
      LEFT JOIN `world1`.`creature_template` ct
          ON ct.entry = f.creature_entry
      LEFT JOIN `world1`.`creature` c
          ON c.map = f.map_id
         AND c.id = f.creature_entry
         AND (c.spawnMask & 2) <> 0
      WHERE f.map_id = 657
        AND (f.difficulty_mask & 2) <> 0
        AND (ct.entry IS NULL OR c.guid IS NULL)
  )
  AND
  (
      SELECT COALESCE(SUM(spawns.spawn_count * f.forces_value), 0)
      FROM `keystone_creature_forces` f
      INNER JOIN
      (
          SELECT map, id, COUNT(*) AS spawn_count
          FROM `world1`.`creature`
          WHERE map = 657
            AND (spawnMask & 2) <> 0
          GROUP BY map, id
      ) spawns
          ON spawns.map = f.map_id
         AND spawns.id = f.creature_entry
      WHERE f.map_id = 657
        AND (f.difficulty_mask & 2) <> 0
        AND f.is_boss = 0
  ) >= cfg.required_forces
  AND
  (
      SELECT COUNT(*)
      FROM `world1`.`item_template` i
      INNER JOIN `world1`.`item_script_names` s
          ON s.Id = i.entry
      WHERE i.entry BETWEEN 1007039 AND 1007057
        AND s.ScriptName = 'item_keystone_pilot'
  ) = 19;

COMMIT;

-- Verification 1: the unspawned objective must be gone.
SELECT
    COUNT(*) AS unspawned_howling_gale_force_rows,
    CASE WHEN COUNT(*) = 0 THEN 'PASS' ELSE 'FAIL' END AS status
FROM `keystone_creature_forces`
WHERE map_id = 657 AND creature_entry = 45572;

-- Verification 2: all configured Heroic forces must resolve to a live spawn.
SELECT
    f.creature_entry,
    ct.name AS creature_name,
    f.forces_value,
    COUNT(c.guid) AS matching_heroic_spawns,
    CASE WHEN COUNT(c.guid) = 0 THEN 'FAIL_NO_LIVE_SPAWN' ELSE 'OK' END AS status
FROM `keystone_creature_forces` f
LEFT JOIN `world1`.`creature_template` ct
    ON ct.entry = f.creature_entry
LEFT JOIN `world1`.`creature` c
    ON c.map = f.map_id
   AND c.id = f.creature_entry
   AND (c.spawnMask & 2) <> 0
WHERE f.map_id = 657
  AND (f.difficulty_mask & 2) <> 0
GROUP BY f.creature_entry, ct.name, f.forces_value
ORDER BY f.creature_entry;

-- Verification 3: final activation state and spawn-weighted force capacity.
SELECT
    cfg.map_id,
    cfg.enabled,
    cfg.required_forces,
    COALESCE(pool.available_forces, 0) AS available_heroic_forces,
    CASE
        WHEN cfg.enabled = 1
         AND COALESCE(pool.available_forces, 0) >= cfg.required_forces
        THEN 'READY_FOR_HEROIC_TEST'
        ELSE 'REMAINS_DISABLED_REVIEW_FAILED_GATE'
    END AS readiness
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
    WHERE f.map_id = 657
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
WHERE cfg.map_id = 657;
