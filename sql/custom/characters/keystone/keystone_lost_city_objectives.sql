-- ============================================================================
-- PARS-WOW | Lost City of the Tol'vir Keystone objectives (Map 755)
-- Target: characters1; authoritative spawn/template source: world1.
-- MySQL 5.7 / SQLyog compatible. Safe to re-run.
--
-- Live Heroic inventory review:
--   83 Heroic spawn rows.
--   5 instance boss-state slots.
--   21 hostile trash entries covering 74 live spawns.
--   Remaining rows are the Add Stalker, wind-tunnel/landing-zone helpers,
--   and Ramkahen event NPCs.
--   required_forces = CEIL(74 * 0.80) = 60.
--
-- Boss slots follow the_lost_city_of_tol_vir.h:
--   0 General Husam, 1 High Prophet Barim, 2 Lockmaw,
--   3 Augh, 4 Siamat. Augh is summoned during the Lockmaw event and has
--   a creature template but no ordinary creature spawn.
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
VALUES (755, 0, 1800, 1, 1.0800, 2, 20, 40, 60);

DELETE FROM `keystone_boss_data` WHERE map_id = 755;
DELETE FROM `keystone_creature_forces` WHERE map_id = 755;

INSERT INTO `keystone_boss_data`
    (map_id, difficulty_mask, boss_id, creature_entry, display_order)
VALUES
    (755, 2, 0, 44577, 0), -- General Husam
    (755, 2, 1, 43612, 1), -- High Prophet Barim
    (755, 2, 2, 43614, 2), -- Lockmaw
    (755, 2, 3, 49045, 3), -- Augh (summoned)
    (755, 2, 4, 44819, 4); -- Siamat

INSERT INTO `keystone_creature_forces`
    (map_id, difficulty_mask, creature_entry, forces_value, is_boss)
VALUES
    (755, 2, 44260, 1, 0), -- Venomfang Crocolisk
    (755, 2, 44896, 1, 0), -- Pygmy Brute
    (755, 2, 44897, 1, 0), -- Pygmy Scout
    (755, 2, 44898, 1, 0), -- Pygmy Firebreather
    (755, 2, 44922, 1, 0), -- Oathsworn Axemaster
    (755, 2, 44924, 1, 0), -- Oathsworn Myrmidon
    (755, 2, 44926, 1, 0), -- Oathsworn Wanderer
    (755, 2, 44932, 1, 0), -- Oathsworn Pathfinder
    (755, 2, 44976, 1, 0), -- Neferset Plaguebringer
    (755, 2, 44977, 1, 0), -- Neferset Torturer
    (755, 2, 44980, 1, 0), -- Neferset Theurgist
    (755, 2, 44981, 1, 0), -- Oathsworn Skinner
    (755, 2, 44982, 1, 0), -- Neferset Darkcaster
    (755, 2, 45001, 1, 0), -- Enslaved Bandit
    (755, 2, 45007, 1, 0), -- Enslaved Bandit
    (755, 2, 45062, 1, 0), -- Oathsworn Scorpid Keeper
    (755, 2, 45063, 1, 0), -- Bonesnapper Scorpid
    (755, 2, 45065, 1, 0), -- Tol'vir Merchant
    (755, 2, 45096, 1, 0), -- Tamed Tol'vir Prowler
    (755, 2, 45097, 1, 0), -- Oathsworn Tamer
    (755, 2, 45122, 1, 0); -- Oathsworn Captain

-- Spawn-weighted target from live Heroic world1 data:
-- SUM(force value for each matching spawn) = 74; target = 60.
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
    WHERE f.map_id = 755
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
SET cfg.required_forces = GREATEST(1, pool.required_forces)
WHERE cfg.map_id = 755;

UPDATE `keystone_dungeon_config` cfg
SET cfg.enabled = 1
WHERE cfg.map_id = 755
  AND cfg.required_forces > 0
  AND EXISTS
  (
      SELECT 1
      FROM `world1`.`instance_template` it
      WHERE it.map = 755
        AND it.script = 'instance_lost_city_of_the_tolvir'
  )
  AND
  (
      SELECT COUNT(DISTINCT b.boss_id)
      FROM `keystone_boss_data` b
      INNER JOIN `world1`.`creature_template` ct
          ON ct.entry = b.creature_entry
      WHERE b.map_id = 755
        AND (b.difficulty_mask & 2) <> 0
        AND b.boss_id IN (0, 1, 2, 3, 4)
  ) = 5
  AND
  (
      SELECT COUNT(*)
      FROM `keystone_boss_data` b
      WHERE b.map_id = 755
        AND (b.difficulty_mask & 2) <> 0
  ) = 5
  AND
  (
      SELECT COUNT(DISTINCT b.boss_id)
      FROM `keystone_boss_data` b
      INNER JOIN `world1`.`creature` c
          ON c.map = b.map_id
         AND c.id = b.creature_entry
         AND (c.spawnMask & 2) <> 0
      WHERE b.map_id = 755
        AND (b.difficulty_mask & 2) <> 0
        AND b.boss_id IN (0, 1, 2, 4)
  ) = 4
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
      WHERE f.map_id = 755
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
          WHERE map = 755
            AND (spawnMask & 2) <> 0
          GROUP BY map, id
      ) spawns
          ON spawns.map = f.map_id
         AND spawns.id = f.creature_entry
      WHERE f.map_id = 755
        AND (f.difficulty_mask & 2) <> 0
        AND f.is_boss = 0
  ) >= cfg.required_forces
  AND
  (
      SELECT COUNT(*)
      FROM `world1`.`item_template` i
      INNER JOIN `world1`.`item_script_names` s
          ON s.Id = i.entry
      WHERE i.entry BETWEEN 1007172 AND 1007190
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
WHERE f.map_id = 755
  AND (f.difficulty_mask & 2) <> 0
GROUP BY f.creature_entry, ct.name, f.forces_value
ORDER BY f.creature_entry;

-- Verification 2: the five instance encounter IDs (Augh is summoned).
SELECT
    b.boss_id AS instance_encounter_id,
    b.creature_entry,
    ct.name AS boss_name,
    COUNT(c.guid) AS matching_heroic_database_spawns,
    CASE
        WHEN COUNT(c.guid) = 0 AND b.creature_entry = 49045
        THEN 'OK_SUMMONED_BOSS'
        WHEN COUNT(c.guid) > 0 THEN 'OK_DATABASE_SPAWN'
        ELSE 'REVIEW_MISSING_SPAWN'
    END AS status
FROM `keystone_boss_data` b
LEFT JOIN `world1`.`creature_template` ct
    ON ct.entry = b.creature_entry
LEFT JOIN `world1`.`creature` c
    ON c.map = b.map_id
   AND c.id = b.creature_entry
   AND (c.spawnMask & 2) <> 0
WHERE b.map_id = 755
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
    WHERE f.map_id = 755
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
WHERE cfg.map_id = 755;
