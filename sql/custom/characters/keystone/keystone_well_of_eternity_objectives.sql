-- ============================================================================
-- PARS-WOW | Well of Eternity Keystone objectives (Map 939)
-- Target: characters1; authoritative spawn/template source: world1.
-- MySQL 5.7 / SQLyog compatible. Safe to re-run.
--
-- Live Heroic inventory review:
--   119 Heroic spawn rows.
--   3 instance-script boss encounters.
--   18 hostile trash entries covering 74 live spawns.
--   Remaining rows are escort/quest NPCs, neutral actors, boss-flagged
--   encounter subordinates, stalkers, and event helpers.
--   required_forces = CEIL(74 * 0.80) = 60.
--
-- Boss slots follow instance_well_of_eternity.cpp:
--   0 Peroth'arn, 1 Queen Azshara, 2 Mannoroth.
--   Captain Varo'then and Azshara's Enchanted Magi are encounter subordinates,
--   not additional Keystone boss slots.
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
VALUES (939, 0, 1800, 1, 1.0800, 2, 20, 40, 60);

DELETE FROM `keystone_boss_data` WHERE map_id = 939;
DELETE FROM `keystone_creature_forces` WHERE map_id = 939;

INSERT INTO `keystone_boss_data`
    (map_id, difficulty_mask, boss_id, creature_entry, display_order)
VALUES
    (939, 3, 0, 55085, 0), -- Peroth'arn
    (939, 3, 1, 54853, 1), -- Queen Azshara
    (939, 3, 2, 54969, 2); -- Mannoroth

INSERT INTO `keystone_creature_forces`
    (map_id, difficulty_mask, creature_entry, forces_value, is_boss)
VALUES
    (939, 3, 48816, 1, 0), -- Blood of Iso'rath
    (939, 3, 53491, 1, 0), -- Fiery Imp
    (939, 3, 54589, 1, 0), -- Enchanted Highmistress
    (939, 3, 54612, 1, 0), -- Eternal Champion
    (939, 3, 54645, 1, 0), -- Royal Handmaiden
    (939, 3, 54695, 1, 0), -- Enchanted Reflection
    (939, 3, 54728, 1, 0), -- Hand of the Queen
    (939, 3, 54747, 1, 0), -- Eye of the Legion
    (939, 3, 55453, 1, 0), -- Shadowbat
    (939, 3, 55503, 1, 0), -- Legion Demon
    (939, 3, 55510, 1, 0), -- Abyssal Doombringer
    (939, 3, 55654, 1, 0), -- Corrupted Arcanist
    (939, 3, 55656, 1, 0), -- Dreadlord Defender
    (939, 3, 56001, 1, 0), -- Felhound
    (939, 3, 56002, 1, 0), -- Felguard
    (939, 3, 56036, 1, 0), -- Infernal
    (939, 3, 56073, 1, 0), -- Voracious Felhound
    (939, 3, 56579, 1, 0); -- Enchanted Highmistress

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
    WHERE f.map_id = 939
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
SET cfg.required_forces = GREATEST(1, pool.required_forces)
WHERE cfg.map_id = 939;

UPDATE `keystone_dungeon_config` cfg
SET cfg.enabled = 1
WHERE cfg.map_id = 939
  AND cfg.required_forces > 0
  AND EXISTS
  (
      SELECT 1
      FROM `world1`.`instance_template` it
      WHERE it.map = 939
        AND it.script = 'instance_well_of_eternity'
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
      WHERE b.map_id = 939
        AND (b.difficulty_mask & 2) <> 0
        AND b.boss_id IN (0, 1, 2)
  ) = 3
  AND
  (
      SELECT COUNT(*)
      FROM `keystone_boss_data` b
      WHERE b.map_id = 939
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
      WHERE f.map_id = 939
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
          WHERE map = 939
            AND (spawnMask & 2) <> 0
          GROUP BY map, id
      ) spawns
          ON spawns.map = f.map_id
         AND spawns.id = f.creature_entry
      WHERE f.map_id = 939
        AND (f.difficulty_mask & 2) <> 0
        AND f.is_boss = 0
  ) >= cfg.required_forces
  AND
  (
      SELECT COUNT(*)
      FROM `world1`.`item_template` i
      INNER JOIN `world1`.`item_script_names` s
          ON s.Id = i.entry
      WHERE i.entry BETWEEN 1007229 AND 1007247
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
WHERE f.map_id = 939
  AND (f.difficulty_mask & 2) <> 0
GROUP BY f.creature_entry, ct.name, f.forces_value
ORDER BY f.creature_entry;

-- Verification 2: the three instance encounter IDs and their Heroic spawns.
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
WHERE b.map_id = 939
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
    WHERE f.map_id = 939
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
WHERE cfg.map_id = 939;
