-- ============================================================================
-- PARS-WOW | Zul'Aman Keystone objectives (Map 568)
-- Target: characters1; authoritative spawn/template source: world1.
-- MySQL 5.7 / SQLyog compatible. Safe to re-run.
--
-- Live Heroic inventory review:
--   481 Heroic spawn rows.
--   6 boss encounter spawns.
--   26 hostile trash entries covering 210 live spawns.
--   Amani'shi Berserker (24374, 3 spawns; 15x health modifier) and
--   Zandalari Juggernaut (52956, 6 spawns; 14x health modifier) award 2 each.
--   Weighted credit pool = 219; target remains CEIL(210 base spawns * 0.80) = 168.
--
-- Boss slots follow zulaman.h / instance_zulaman.cpp:
--   SetData event IDs 1..6 map to boss-state slots 0..5:
--   Nalorakk, Akil'zon, Jan'alai, Halazzi, Hex Lord Malacrass, Daakara.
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
VALUES (568, 0, 1800, 1, 1.0800, 2, 20, 40, 60);

DELETE FROM `keystone_boss_data` WHERE map_id = 568;
DELETE FROM `keystone_creature_forces` WHERE map_id = 568;

INSERT INTO `keystone_boss_data`
    (map_id, difficulty_mask, boss_id, creature_entry, display_order)
VALUES
    (568, 2, 0, 23576, 0), -- Nalorakk
    (568, 2, 1, 23574, 1), -- Akil'zon
    (568, 2, 2, 23578, 2), -- Jan'alai
    (568, 2, 3, 23577, 3), -- Halazzi
    (568, 2, 4, 24239, 4), -- Hex Lord Malacrass
    (568, 2, 5, 23863, 5); -- Daakara

INSERT INTO `keystone_creature_forces`
    (map_id, difficulty_mask, creature_entry, forces_value, is_boss)
VALUES
    (568, 2, 23542, 1, 0), -- Amani'shi Axe Thrower
    (568, 2, 23580, 1, 0), -- Amani'shi Warbringer
    (568, 2, 23581, 1, 0), -- Amani'shi Medicine Man
    (568, 2, 23582, 1, 0), -- Amani'shi Tribesman
    (568, 2, 23584, 1, 0), -- Amani Bear
    (568, 2, 23586, 1, 0), -- Amani'shi Scout
    (568, 2, 23596, 1, 0), -- Amani'shi Flame Caster
    (568, 2, 23597, 1, 0), -- Amani'shi Guardian
    (568, 2, 23774, 1, 0), -- Amani'shi Trainer
    (568, 2, 23834, 1, 0), -- Amani Dragonhawk
    (568, 2, 23889, 1, 0), -- Amani'shi Savage
    (568, 2, 24043, 1, 0), -- Amani Lynx
    (568, 2, 24047, 1, 0), -- Amani Crocolisk
    (568, 2, 24059, 1, 0), -- Amani'shi Beast Tamer
    (568, 2, 24064, 1, 0), -- Amani Lynx Cub
    (568, 2, 24065, 1, 0), -- Amani'shi Handler
    (568, 2, 24138, 1, 0), -- Tamed Amani Crocolisk
    (568, 2, 24175, 1, 0), -- Amani'shi Lookout
    (568, 2, 24179, 1, 0), -- Amani'shi Wind Walker
    (568, 2, 24180, 1, 0), -- Amani'shi Protector
    (568, 2, 24374, 2, 0), -- Amani'shi Berserker (high-health pack)
    (568, 2, 24530, 1, 0), -- Amani Elder Lynx
    (568, 2, 24549, 1, 0), -- Amani'shi Tempest
    (568, 2, 52956, 2, 0), -- Zandalari Juggernaut (high-health pack)
    (568, 2, 52958, 1, 0), -- Zandalari Hierophant
    (568, 2, 52962, 1, 0); -- Zandalari Archon

-- Required target = CEIL(210 distinct base Heroic spawns * 0.80) = 168.
-- The two high-health entries raise available weighted credit to 219 without raising the target.
UPDATE `keystone_dungeon_config` cfg
INNER JOIN
(
    SELECT
        f.map_id,
        CEIL(COUNT(DISTINCT c.guid) * 0.80) AS required_forces
    FROM `keystone_creature_forces` f
    INNER JOIN `world1`.`creature` c
        ON c.map = f.map_id
       AND c.id = f.creature_entry
       AND (c.spawnMask & 2) <> 0
    WHERE f.map_id = 568
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
SET cfg.required_forces = GREATEST(1, pool.required_forces)
WHERE cfg.map_id = 568;

UPDATE `keystone_dungeon_config` cfg
SET cfg.enabled = 1
WHERE cfg.map_id = 568
  AND cfg.required_forces > 0
  AND EXISTS
  (
      SELECT 1
      FROM `world1`.`instance_template` it
      WHERE it.map = 568
        AND it.script = 'instance_zulaman'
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
      WHERE b.map_id = 568
        AND (b.difficulty_mask & 2) <> 0
        AND b.boss_id IN (0, 1, 2, 3, 4, 5)
  ) = 6
  AND
  (
      SELECT COUNT(*)
      FROM `keystone_boss_data` b
      WHERE b.map_id = 568
        AND (b.difficulty_mask & 2) <> 0
  ) = 6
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
      WHERE f.map_id = 568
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
          WHERE map = 568
            AND (spawnMask & 2) <> 0
          GROUP BY map, id
      ) spawns
          ON spawns.map = f.map_id
         AND spawns.id = f.creature_entry
      WHERE f.map_id = 568
        AND (f.difficulty_mask & 2) <> 0
        AND f.is_boss = 0
  ) >= cfg.required_forces
  AND
  (
      SELECT COUNT(*)
      FROM `world1`.`item_template` i
      INNER JOIN `world1`.`item_script_names` s
          ON s.Id = i.entry
      WHERE i.entry BETWEEN 1007096 AND 1007114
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
WHERE f.map_id = 568
  AND (f.difficulty_mask & 2) <> 0
GROUP BY f.creature_entry, ct.name, f.forces_value
ORDER BY f.creature_entry;

-- Verification 2: the six instance encounter IDs and their Heroic spawns.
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
WHERE b.map_id = 568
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
    WHERE f.map_id = 568
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
WHERE cfg.map_id = 568;
