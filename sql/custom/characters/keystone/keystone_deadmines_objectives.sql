-- ============================================================================
-- PARS-WOW | Deadmines Keystone objectives (Map 36)
-- Target: characters1; authoritative spawn/template source: world1.
-- MySQL 5.7 / SQLyog compatible. Safe to re-run.
--
-- Live Heroic inventory review:
--   363 Heroic spawn rows.
--   6 Keystone boss-state slots (InstanceScript IDs 0,1,2,3,4,6).
--   25 hostile trash entries covering 132 live spawns.
--   Remaining rows are team-specific friendly actors, service/event NPCs,
--   vehicles/cannons, quest triggers, mining explosives, and critters.
--   required_forces = CEIL(132 * 0.80) = 106.
--
-- Deadmines reserves InstanceScript encounter ID 5 for the cannon timer and
-- uses ID 6 for Vanessa. The Keystone controller now maps sparse encounter
-- IDs to compact progress slots. Vanessa (49541) is summoned and has a
-- creature template but no ordinary creature spawn.
--
-- Run the all-dungeon item catalogue migration first. This file only enables
-- the map if its instance script, boss templates/spawns, force coverage, and
-- all 19 item bindings pass their live database checks.
-- ============================================================================

USE `characters1`;

START TRANSACTION;

INSERT IGNORE INTO `keystone_dungeon_config`
(
    map_id, enabled, time_limit_seconds, required_forces,
    health_damage_multiplier_per_level, min_keystone_level, max_keystone_level,
    two_upgrade_remaining_percent, three_upgrade_remaining_percent
)
VALUES (36, 0, 1800, 1, 1.0800, 2, 20, 40, 60);

DELETE FROM `keystone_boss_data` WHERE map_id = 36;
DELETE FROM `keystone_creature_forces` WHERE map_id = 36;

INSERT INTO `keystone_boss_data`
    (map_id, difficulty_mask, boss_id, creature_entry, display_order)
VALUES
    (36, 2, 0, 48936, 0), -- Glubtok (live DB spawn variant)
    (36, 2, 1, 47296, 1), -- Helix Gearbreaker
    (36, 2, 2, 43778, 2), -- Foe Reaper 5000
    (36, 2, 3, 47626, 3), -- Admiral Ripsnarl
    (36, 2, 4, 47739, 4), -- Captain Cookie
    (36, 2, 6, 49541, 5); -- Vanessa VanCleef (summoned)

INSERT INTO `keystone_creature_forces`
    (map_id, difficulty_mask, creature_entry, forces_value, is_boss)
VALUES
    (36, 2, 47297, 1, 0), -- Lumbering Oaf
    (36, 2, 47403, 1, 0), -- Defias Reaper
    (36, 2, 47404, 1, 0), -- Defias Watcher
    (36, 2, 48229, 1, 0), -- Kobold Digger
    (36, 2, 48230, 1, 0), -- Ogre Henchman
    (36, 2, 48262, 1, 0), -- Ogre Bodyguard
    (36, 2, 48278, 1, 0), -- Mining Monkey
    (36, 2, 48279, 1, 0), -- Goblin Overseer
    (36, 2, 48417, 1, 0), -- Defias Blood Wizard
    (36, 2, 48418, 1, 0), -- Defias Envoker
    (36, 2, 48419, 1, 0), -- Defias Miner
    (36, 2, 48420, 1, 0), -- Defias Digger
    (36, 2, 48421, 1, 0), -- Defias Overseer
    (36, 2, 48440, 1, 0), -- Mining Monkey
    (36, 2, 48441, 1, 0), -- Mining Monkey
    (36, 2, 48442, 1, 0), -- Mining Monkey
    (36, 2, 48445, 1, 0), -- Oaf Lackey
    (36, 2, 48447, 1, 0), -- Monstrous Parrot
    (36, 2, 48450, 1, 0), -- Sunwing Squawker
    (36, 2, 48451, 1, 0), -- Ol' Beaky
    (36, 2, 48502, 1, 0), -- Defias Enforcer
    (36, 2, 48505, 1, 0), -- Defias Shadowguard
    (36, 2, 48521, 1, 0), -- Defias Squallshaper
    (36, 2, 48522, 1, 0), -- Defias Pirate
    (36, 2, 46903, 1, 0); -- Mayhem Reaper Prototype

-- Spawn-weighted target from live Heroic world1 data:
-- SUM(force value for each matching spawn) = 132; target = 106.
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
    WHERE f.map_id = 36
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
SET cfg.required_forces = GREATEST(1, pool.required_forces)
WHERE cfg.map_id = 36;

UPDATE `keystone_dungeon_config` cfg
SET cfg.enabled = 1
WHERE cfg.map_id = 36
  AND cfg.required_forces > 0
  AND EXISTS
  (
      SELECT 1
      FROM `world1`.`instance_template` it
      WHERE it.map = 36
        AND it.script = 'instance_deadmines'
  )
  AND
  (
      SELECT COUNT(DISTINCT b.boss_id)
      FROM `keystone_boss_data` b
      INNER JOIN `world1`.`creature_template` ct
          ON ct.entry = b.creature_entry
      WHERE b.map_id = 36
        AND (b.difficulty_mask & 2) <> 0
        AND b.boss_id IN (0, 1, 2, 3, 4, 6)
  ) = 6
  AND
  (
      SELECT COUNT(*)
      FROM `keystone_boss_data` b
      WHERE b.map_id = 36
        AND (b.difficulty_mask & 2) <> 0
  ) = 6
  AND
  (
      SELECT COUNT(DISTINCT b.boss_id)
      FROM `keystone_boss_data` b
      INNER JOIN `world1`.`creature` c
          ON c.map = b.map_id
         AND c.id = b.creature_entry
         AND (c.spawnMask & 2) <> 0
      WHERE b.map_id = 36
        AND (b.difficulty_mask & 2) <> 0
        AND b.boss_id IN (0, 1, 2, 3, 4)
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
      WHERE f.map_id = 36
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
          WHERE map = 36
            AND (spawnMask & 2) <> 0
          GROUP BY map, id
      ) spawns
          ON spawns.map = f.map_id
         AND spawns.id = f.creature_entry
      WHERE f.map_id = 36
        AND (f.difficulty_mask & 2) <> 0
        AND f.is_boss = 0
  ) >= cfg.required_forces
  AND
  (
      SELECT COUNT(*)
      FROM `world1`.`item_template` i
      INNER JOIN `world1`.`item_script_names` s
          ON s.Id = i.entry
      WHERE i.entry BETWEEN 1007077 AND 1007095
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
WHERE f.map_id = 36
  AND (f.difficulty_mask & 2) <> 0
GROUP BY f.creature_entry, ct.name, f.forces_value
ORDER BY f.creature_entry;

-- Verification 2: five live bosses plus summoned Vanessa, with sparse IDs.
SELECT
    b.boss_id AS instance_encounter_id,
    b.creature_entry,
    ct.name AS boss_name,
    COUNT(c.guid) AS matching_heroic_database_spawns,
    CASE
        WHEN COUNT(c.guid) = 0 AND b.boss_id = 6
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
WHERE b.map_id = 36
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
    WHERE f.map_id = 36
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
WHERE cfg.map_id = 36;
