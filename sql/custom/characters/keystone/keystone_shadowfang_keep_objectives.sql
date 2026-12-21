-- ============================================================================
-- PARS-WOW | Shadowfang Keep Keystone objectives (Map 33)
-- Target: characters1; authoritative spawn/template source: world1.
-- MySQL 5.7 / SQLyog compatible. Safe to re-run.
--
-- Live Heroic inventory review:
--   130 Heroic spawn rows.
--   5 instance-script boss encounters.
--   23 hostile trash entries covering 103 live spawns.
--   Remaining rows are friendly/neutral quest NPCs, event actors, and a
--   friendly Fel Steed. The force pool excludes those rows.
--   required_forces = CEIL(103 * 0.80) = 83.
--
-- Boss slots follow shadowfang_keep.h:
--   0 Baron Ashbury, 1 Baron Silverlaine, 2 Commander Springvale,
--   3 Lord Godfrey, 4 Lord Walden.
--
-- Run the all-dungeon item catalogue migration first. This file only enables
-- the map if its instance script, objective coverage, and 19 item bindings pass.
-- ============================================================================

USE `characters1`;

START TRANSACTION;

INSERT IGNORE INTO `keystone_dungeon_config`
(
    map_id, enabled, time_limit_seconds, required_forces,
    health_damage_multiplier_per_level, min_keystone_level, max_keystone_level,
    two_upgrade_remaining_percent, three_upgrade_remaining_percent
)
VALUES (33, 0, 1800, 1, 1.0800, 2, 20, 40, 60);

DELETE FROM `keystone_boss_data` WHERE map_id = 33;
DELETE FROM `keystone_creature_forces` WHERE map_id = 33;

INSERT INTO `keystone_boss_data`
    (map_id, difficulty_mask, boss_id, creature_entry, display_order)
VALUES
    (33, 2, 0, 46962, 0), -- Baron Ashbury
    (33, 2, 1, 3887, 1),  -- Baron Silverlaine
    (33, 2, 2, 4278, 2),  -- Commander Springvale
    (33, 2, 3, 46964, 3), -- Lord Godfrey
    (33, 2, 4, 46963, 4); -- Lord Walden

INSERT INTO `keystone_creature_forces`
    (map_id, difficulty_mask, creature_entry, forces_value, is_boss)
VALUES
    (33, 2, 3865, 1, 0),  -- Shadow Charger
    (33, 2, 3870, 1, 0),  -- Stone Sleeper
    (33, 2, 3873, 1, 0),  -- Tormented Officer
    (33, 2, 3877, 1, 0),  -- Wailing Guardsman
    (33, 2, 4958, 1, 0),  -- Haunting Spirit
    (33, 2, 47131, 1, 0), -- Frantic Geist
    (33, 2, 47132, 1, 0), -- Dark Creeper
    (33, 2, 47134, 1, 0), -- Corpse Eater
    (33, 2, 47135, 1, 0), -- Fetid Ghoul
    (33, 2, 47136, 1, 0), -- Unstable Ravager
    (33, 2, 47137, 1, 0), -- Mindless Horror
    (33, 2, 47138, 1, 0), -- Pustulant Monstrosity
    (33, 2, 47140, 1, 0), -- Sorcerous Skeleton
    (33, 2, 47141, 1, 0), -- Dread Scryer
    (33, 2, 47143, 1, 0), -- Spitebone Skeleton
    (33, 2, 47145, 1, 0), -- Spitebone Guardian
    (33, 2, 47146, 1, 0), -- Spitebone Flayer
    (33, 2, 47231, 1, 0), -- Shadowy Attendant
    (33, 2, 47232, 1, 0), -- Ghostly Cook
    (33, 2, 48124, 1, 0), -- Rabid Mastiff
    (33, 2, 50834, 1, 0), -- Rethilgore
    (33, 2, 50851, 1, 0), -- Wolf Master Nandos
    (33, 2, 50923, 1, 0); -- Lupine Spectre

-- Spawn-weighted target from live Heroic world1 data:
-- SUM(force value for each matching spawn) = 103; target = 83.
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
    WHERE f.map_id = 33
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
SET cfg.required_forces = GREATEST(1, pool.required_forces)
WHERE cfg.map_id = 33;

UPDATE `keystone_dungeon_config` cfg
SET cfg.enabled = 1
WHERE cfg.map_id = 33
  AND cfg.required_forces > 0
  AND EXISTS
  (
      SELECT 1
      FROM `world1`.`instance_template` it
      WHERE it.map = 33
        AND it.script = 'instance_shadowfang_keep'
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
      WHERE b.map_id = 33
        AND (b.difficulty_mask & 2) <> 0
        AND b.boss_id IN (0, 1, 2, 3, 4)
  ) = 5
  AND
  (
      SELECT COUNT(*)
      FROM `keystone_boss_data` b
      WHERE b.map_id = 33
        AND (b.difficulty_mask & 2) <> 0
  ) = 5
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
      WHERE f.map_id = 33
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
          WHERE map = 33
            AND (spawnMask & 2) <> 0
          GROUP BY map, id
      ) spawns
          ON spawns.map = f.map_id
         AND spawns.id = f.creature_entry
      WHERE f.map_id = 33
        AND (f.difficulty_mask & 2) <> 0
        AND f.is_boss = 0
  ) >= cfg.required_forces
  AND
  (
      SELECT COUNT(*)
      FROM `world1`.`item_template` i
      INNER JOIN `world1`.`item_script_names` s
          ON s.Id = i.entry
      WHERE i.entry BETWEEN 1007058 AND 1007076
        AND s.ScriptName = 'item_keystone_pilot'
  ) = 19;

COMMIT;

-- Verification 1: every configured Heroic force row must have a live spawn.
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
WHERE f.map_id = 33
  AND (f.difficulty_mask & 2) <> 0
GROUP BY f.creature_entry, ct.name, f.forces_value
ORDER BY f.creature_entry;

-- Verification 2: the five instance encounter IDs and their Heroic spawns.
SELECT
    b.boss_id AS instance_encounter_id,
    b.creature_entry,
    ct.name AS boss_name,
    COUNT(c.guid) AS matching_heroic_spawns
FROM `keystone_boss_data` b
LEFT JOIN `world1`.`creature_template` ct
    ON ct.entry = b.creature_entry
LEFT JOIN `world1`.`creature` c
    ON c.map = b.map_id
   AND c.id = b.creature_entry
   AND (c.spawnMask & 2) <> 0
WHERE b.map_id = 33
  AND (b.difficulty_mask & 2) <> 0
GROUP BY b.boss_id, b.creature_entry, ct.name
ORDER BY b.boss_id;

-- Verification 3: activation status and current live Heroic force capacity.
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
    WHERE f.map_id = 33
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
WHERE cfg.map_id = 33;
