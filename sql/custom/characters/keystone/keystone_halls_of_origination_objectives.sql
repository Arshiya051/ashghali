-- ============================================================================
-- PARS-WOW | Halls of Origination Keystone objectives (Map 644)
-- Target: characters1; authoritative spawn/template source: world1.
-- MySQL 5.7 / SQLyog compatible. Safe to re-run.
--
-- Live Heroic inventory review:
--   200 Heroic spawn rows.
--   7 instance-script bosses.
--   27 hostile trash entries covering 141 live spawns.
--   52 non-objective rows are neutral NPCs, Brann, triggers/stalkers,
--   engineering/beam objects, or encounter portals/shards.
--   required_forces = CEIL(141 * 0.80) = 113.
--
-- Boss slots follow halls_of_origination.h / instance_halls_of_origination.cpp:
--   0 Anhuur, 1 Ptah, 2 Anraphet, 3 Isiset, 4 Ammunae, 5 Setesh, 6 Rajh.
--
-- Run the all-dungeon item catalogue migration first. This file only enables
-- the map if its instance script, objective coverage, and 19 item bindings
-- all pass their live database checks.
-- ============================================================================

USE `characters1`;

START TRANSACTION;

INSERT IGNORE INTO `keystone_dungeon_config`
(
    map_id, enabled, time_limit_seconds, required_forces,
    health_damage_multiplier_per_level, min_keystone_level, max_keystone_level,
    two_upgrade_remaining_percent, three_upgrade_remaining_percent
)
VALUES (644, 0, 1800, 1, 1.0800, 2, 20, 40, 60);

DELETE FROM `keystone_boss_data` WHERE map_id = 644;
DELETE FROM `keystone_creature_forces` WHERE map_id = 644;

INSERT INTO `keystone_boss_data`
    (map_id, difficulty_mask, boss_id, creature_entry, display_order)
VALUES
    (644, 2, 0, 39425, 0), -- Temple Guardian Anhuur
    (644, 2, 1, 39428, 1), -- Earthrager Ptah
    (644, 2, 2, 39788, 2), -- Anraphet
    (644, 2, 3, 39587, 3), -- Isiset
    (644, 2, 4, 39731, 4), -- Ammunae
    (644, 2, 5, 39732, 5), -- Setesh
    (644, 2, 6, 39378, 6); -- Rajh

INSERT INTO `keystone_creature_forces`
    (map_id, difficulty_mask, creature_entry, forces_value, is_boss)
VALUES
    (644, 2, 39366, 1, 0), -- Sun-Touched Servant
    (644, 2, 39373, 1, 0), -- Sun-Touched Speaker
    (644, 2, 39440, 1, 0), -- Venomous Skitterer
    (644, 2, 39444, 1, 0), -- Pit Viper
    (644, 2, 39800, 1, 0), -- Flame Warden
    (644, 2, 39801, 1, 0), -- Earth Warden
    (644, 2, 39802, 1, 0), -- Water Warden
    (644, 2, 39803, 1, 0), -- Air Warden
    (644, 2, 39804, 1, 0), -- Stone Trogg Pillager
    (644, 2, 40033, 1, 0), -- Flux Animator
    (644, 2, 40170, 1, 0), -- Spatial Anomaly
    (644, 2, 40251, 1, 0), -- Stone Trogg Brute
    (644, 2, 40252, 1, 0), -- Stone Trogg Rock Flinger
    (644, 2, 40310, 1, 0), -- Blistering Scarab
    (644, 2, 40311, 1, 0), -- Dustbone Tormentor
    (644, 2, 40630, 1, 0), -- Bloodpetal Sprout
    (644, 2, 40668, 1, 0), -- Living Vine
    (644, 2, 40715, 1, 0), -- Lifewarden Nymph
    (644, 2, 40787, 1, 0), -- Dustbone Horror
    (644, 2, 40808, 1, 0), -- Dustbone Horror
    (644, 2, 41364, 1, 0), -- Void Lord
    (644, 2, 41371, 1, 0), -- Void Seeker
    (644, 2, 42556, 1, 0), -- Jeweled Scarab
    (644, 2, 48139, 1, 0), -- Temple Swiftstalker
    (644, 2, 48140, 1, 0), -- Temple Runecaster
    (644, 2, 48141, 1, 0), -- Temple Shadowlancer
    (644, 2, 48143, 1, 0); -- Temple Fireshaper

-- Spawn-weighted target from live Heroic world1 data:
-- SUM(force value for each matching spawn) = 141; target = 113.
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
    WHERE f.map_id = 644
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
SET cfg.required_forces = GREATEST(1, pool.required_forces)
WHERE cfg.map_id = 644;

UPDATE `keystone_dungeon_config` cfg
SET cfg.enabled = 1
WHERE cfg.map_id = 644
  AND cfg.required_forces > 0
  AND EXISTS
  (
      SELECT 1
      FROM `world1`.`instance_template` it
      WHERE it.map = 644
        AND it.script = 'instance_halls_of_origination'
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
      WHERE b.map_id = 644
        AND (b.difficulty_mask & 2) <> 0
        AND b.boss_id IN (0, 1, 2, 3, 4, 5, 6)
  ) = 7
  AND
  (
      SELECT COUNT(*)
      FROM `keystone_boss_data` b
      WHERE b.map_id = 644
        AND (b.difficulty_mask & 2) <> 0
  ) = 7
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
      WHERE f.map_id = 644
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
          WHERE map = 644
            AND (spawnMask & 2) <> 0
          GROUP BY map, id
      ) spawns
          ON spawns.map = f.map_id
         AND spawns.id = f.creature_entry
      WHERE f.map_id = 644
        AND (f.difficulty_mask & 2) <> 0
        AND f.is_boss = 0
  ) >= cfg.required_forces
  AND
  (
      SELECT COUNT(*)
      FROM `world1`.`item_template` i
      INNER JOIN `world1`.`item_script_names` s
          ON s.Id = i.entry
      WHERE i.entry BETWEEN 1007134 AND 1007152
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
WHERE f.map_id = 644
  AND (f.difficulty_mask & 2) <> 0
GROUP BY f.creature_entry, ct.name, f.forces_value
ORDER BY f.creature_entry;

-- Verification 2: the seven instance encounter IDs and their Heroic spawns.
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
WHERE b.map_id = 644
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
    WHERE f.map_id = 644
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
WHERE cfg.map_id = 644;
