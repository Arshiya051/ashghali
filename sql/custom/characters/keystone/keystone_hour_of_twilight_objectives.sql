-- ============================================================================
-- PARS-WOW | Hour of Twilight Keystone objectives (Map 940)
-- Target: characters. Authoritative templates/spawns/items: world1.
-- MySQL 5.7 / SQLyog compatible. Safe to re-run.
--
-- Boss slots follow HourOfTwilight/hour_of_twilight.h:
--   0 Arcurion, 1 Asira Dawnslayer, 2 Archbishop Benedictus.
--
-- Enemy Forces are taken only from the 11 entries explicitly declared as
-- trash in HourOfTwilight/hour_of_twilight.h. An entry is seeded only when
-- its template and a live Heroic map spawn exist in world1. Required Forces
-- is calculated from the actual spawn count (80% of the live pool).
--
-- The map stays disabled unless the instance script, all three boss
-- templates, live trash pool, and all 19 +2 item script bindings are present.
-- ============================================================================

USE `characters`;

START TRANSACTION;

INSERT INTO `keystone_dungeon_config`
(
    map_id, enabled, time_limit_seconds, required_forces,
    health_damage_multiplier_per_level, min_keystone_level, max_keystone_level,
    two_upgrade_remaining_percent, three_upgrade_remaining_percent
)
VALUES (940, 0, 1800, 1, 1.0800, 2, 20, 40, 60)
ON DUPLICATE KEY UPDATE
    enabled = 0,
    time_limit_seconds = VALUES(time_limit_seconds),
    health_damage_multiplier_per_level = VALUES(health_damage_multiplier_per_level),
    min_keystone_level = VALUES(min_keystone_level),
    max_keystone_level = VALUES(max_keystone_level),
    two_upgrade_remaining_percent = VALUES(two_upgrade_remaining_percent),
    three_upgrade_remaining_percent = VALUES(three_upgrade_remaining_percent);

DELETE FROM `keystone_boss_data` WHERE map_id = 940;
DELETE FROM `keystone_creature_forces` WHERE map_id = 940;

INSERT INTO `keystone_boss_data`
    (map_id, difficulty_mask, boss_id, creature_entry, display_order)
VALUES
    (940, 3, 0, 54590, 0), -- Arcurion
    (940, 3, 1, 54968, 1), -- Asira Dawnslayer
    (940, 3, 2, 54938, 2); -- Archbishop Benedictus

-- Script-declared trash entries. Filter by actual live Heroic spawn in world1.
INSERT INTO `keystone_creature_forces`
    (map_id, difficulty_mask, creature_entry, forces_value, is_boss)
SELECT
    940, 3, expected.creature_entry, 1, 0
FROM
(
    SELECT 55559 AS creature_entry UNION ALL -- Crystalline Elemental
    SELECT 54632 UNION ALL -- Faceless Brute
    SELECT 54633 UNION ALL -- Faceless Shadow Weaver
    SELECT 55106 UNION ALL -- Twilight Assassin
    SELECT 55107 UNION ALL -- Twilight Ranger
    SELECT 55109 UNION ALL -- Twilight Shadow-Walker
    SELECT 55111 UNION ALL -- Twilight Thug
    SELECT 55112 UNION ALL -- Twilight Bruiser
    SELECT 55636 UNION ALL -- Twilight Drake
    SELECT 54686 UNION ALL -- Shadow Borer
    SELECT 54696           -- Flailing Tentacle
) expected
INNER JOIN `world1`.`creature_template` ct
    ON ct.entry = expected.creature_entry
WHERE EXISTS
(
    SELECT 1
    FROM `world1`.`creature` c
    WHERE c.map = 940
      AND c.id = expected.creature_entry
      AND (c.spawnMask & 2) <> 0
);

-- Spawn-weighted Enemy Forces target: 80% of the eligible live Heroic pool.
UPDATE `keystone_dungeon_config` cfg
INNER JOIN
(
    SELECT
        f.map_id,
        CEIL(SUM(spawns.spawn_count * f.forces_value) * 0.80) AS required_forces
    FROM `keystone_creature_forces` f
    INNER JOIN
    (
        SELECT map, id, COUNT(*) AS spawn_count
        FROM `world1`.`creature`
        WHERE map = 940
          AND (spawnMask & 2) <> 0
        GROUP BY map, id
    ) spawns
        ON spawns.map = f.map_id
       AND spawns.id = f.creature_entry
    WHERE f.map_id = 940
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
SET cfg.required_forces = GREATEST(1, pool.required_forces)
WHERE cfg.map_id = 940;

-- Enable only after every required prerequisite passes.
UPDATE `keystone_dungeon_config` cfg
SET cfg.enabled = 1
WHERE cfg.map_id = 940
  AND cfg.required_forces > 0
  AND EXISTS
  (
      SELECT 1
      FROM `world1`.`instance_template` it
      WHERE it.map = 940
        AND it.script = 'instance_hour_of_twilight'
  )
  AND
  (
      SELECT COUNT(*)
      FROM `keystone_boss_data` b
      INNER JOIN `world1`.`creature_template` ct
          ON ct.entry = b.creature_entry
      WHERE b.map_id = 940
        AND (b.difficulty_mask & 2) <> 0
  ) = 3
  AND
  (
      SELECT COUNT(*)
      FROM `keystone_creature_forces` f
      INNER JOIN `world1`.`creature` c
          ON c.map = f.map_id
         AND c.id = f.creature_entry
         AND (c.spawnMask & 2) <> 0
      WHERE f.map_id = 940
        AND (f.difficulty_mask & 2) <> 0
        AND f.is_boss = 0
  ) > 0
  AND
  (
      SELECT COUNT(*)
      FROM `world1`.`item_template` i
      INNER JOIN `world1`.`item_script_names` s
          ON s.Id = i.entry
      WHERE i.entry BETWEEN 1007248 AND 1007266
        AND s.ScriptName = 'item_keystone_pilot'
  ) = 19;

COMMIT;

-- Verification 1: configuration and force pool.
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
    SELECT f.map_id, SUM(spawns.spawn_count * f.forces_value) AS available_forces
    FROM `keystone_creature_forces` f
    INNER JOIN
    (
        SELECT map, id, COUNT(*) AS spawn_count
        FROM `world1`.`creature`
        WHERE map = 940 AND (spawnMask & 2) <> 0
        GROUP BY map, id
    ) spawns
        ON spawns.map = f.map_id AND spawns.id = f.creature_entry
    WHERE f.map_id = 940 AND (f.difficulty_mask & 2) <> 0 AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
WHERE cfg.map_id = 940;

-- Verification 2: boss slots and actual templates.
SELECT b.boss_id, b.creature_entry, ct.name
FROM `keystone_boss_data` b
LEFT JOIN `world1`.`creature_template` ct ON ct.entry = b.creature_entry
WHERE b.map_id = 940 AND (b.difficulty_mask & 2) <> 0
ORDER BY b.boss_id;

-- Verification 3: every seeded force entry and its live Heroic spawn count.
SELECT f.creature_entry, ct.name, f.forces_value, COUNT(c.guid) AS heroic_spawns
FROM `keystone_creature_forces` f
LEFT JOIN `world1`.`creature_template` ct ON ct.entry = f.creature_entry
LEFT JOIN `world1`.`creature` c
    ON c.map = f.map_id
   AND c.id = f.creature_entry
   AND (c.spawnMask & 2) <> 0
WHERE f.map_id = 940 AND (f.difficulty_mask & 2) <> 0
GROUP BY f.creature_entry, ct.name, f.forces_value
ORDER BY f.creature_entry;
