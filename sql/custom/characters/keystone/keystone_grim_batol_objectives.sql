-- ============================================================================
-- PARS-WOW | Grim Batol Keystone objectives (Map 670)
-- Target: characters1; authoritative spawn/template source: world1.
-- MySQL 5.7 / SQLyog compatible. Safe to re-run.
--
-- Live world1 inventory review:
--   362 Heroic spawn rows across 43 creature entries.
--   296 rows are 32 hostile trash entries (2 forces per spawn).
--   4 rows are the four instance-script bosses.
--   66 rows are encounter eggs, neutral/quest NPCs, or non-hostile drakes.
--
-- Boss slots follow grim_batol.h / instance_grim_batol.cpp:
--   0 General Umbriss, 1 Forgemaster Throngus,
--   2 Drahga Shadowburner, 3 Erudax.
--
-- The map is enabled only when its instance script, all boss templates/spawns,
-- all force templates/spawns, the calculated pool, and all 19 client item
-- bindings are present. Run the all-dungeon item catalogue migration first.
-- ============================================================================

USE `characters1`;

START TRANSACTION;

INSERT IGNORE INTO `keystone_dungeon_config`
(
    map_id, enabled, time_limit_seconds, required_forces,
    health_damage_multiplier_per_level, min_keystone_level, max_keystone_level,
    two_upgrade_remaining_percent, three_upgrade_remaining_percent
)
VALUES (670, 0, 1800, 1, 1.0800, 2, 20, 40, 60);

-- Replace only this map's objective rows so the migration is repeatable.
DELETE FROM `keystone_boss_data` WHERE map_id = 670;
DELETE FROM `keystone_creature_forces` WHERE map_id = 670;

INSERT INTO `keystone_boss_data`
    (map_id, difficulty_mask, boss_id, creature_entry, display_order)
VALUES
    (670, 3, 0, 39625, 0), -- General Umbriss
    (670, 3, 1, 40177, 1), -- Forgemaster Throngus
    (670, 3, 2, 40319, 2), -- Drahga Shadowburner
    (670, 3, 3, 40484, 3); -- Erudax

INSERT INTO `keystone_creature_forces`
    (map_id, difficulty_mask, creature_entry, forces_value, is_boss)
VALUES
    (670, 3, 39381, 2, 0), -- Crimsonborne Guardian
    (670, 3, 39392, 2, 0), -- Faceless Corruptor
    (670, 3, 39414, 2, 0), -- Ascended Windwalker
    (670, 3, 39415, 2, 0), -- Ascended Flameseeker
    (670, 3, 39450, 2, 0), -- Trogg Dweller
    (670, 3, 39854, 2, 0), -- Azureborne Guardian
    (670, 3, 39855, 2, 0), -- Azureborne Seer
    (670, 3, 39870, 2, 0), -- Twilight Firecatcher
    (670, 3, 39873, 2, 0), -- Twilight Wyrmcaller
    (670, 3, 39890, 2, 0), -- Twilight Earthshaper
    (670, 3, 39892, 2, 0), -- Enslaved Burning Ember
    (670, 3, 39900, 2, 0), -- Enslaved Rock Elemental
    (670, 3, 39909, 2, 0), -- Azureborne Warlord
    (670, 3, 39954, 2, 0), -- Twilight Shadow Weaver
    (670, 3, 39956, 2, 0), -- Twilight Enforcer
    (670, 3, 39961, 2, 0), -- Enslaved Water Spirit
    (670, 3, 39962, 2, 0), -- Twilight Stormbreaker
    (670, 3, 39984, 2, 0), -- Malignant Trogg
    (670, 3, 40166, 2, 0), -- Enslaved Gronn Brute
    (670, 3, 40167, 2, 0), -- Twilight Beguiler
    (670, 3, 40268, 2, 0), -- Twilight War-Mage
    (670, 3, 40269, 2, 0), -- Enslaved Thunder Spirit
    (670, 3, 40270, 2, 0), -- Twilight Thundercaller
    (670, 3, 40272, 2, 0), -- Ascended Rockbreaker
    (670, 3, 40273, 2, 0), -- Ascended Waterlasher
    (670, 3, 40290, 2, 0), -- Crimsonborne Seer
    (670, 3, 40291, 2, 0), -- Azureborne Seer
    (670, 3, 40306, 2, 0), -- Twilight Armsmaster
    (670, 3, 40448, 2, 0), -- Twilight Enforcer
    (670, 3, 40600, 2, 0), -- Faceless Corruptor
    (670, 3, 41073, 2, 0), -- Twilight Armsmaster
    (670, 3, 45467, 2, 0); -- Trogg Dweller

-- Calculate the target from current Heroic world1 spawns, not a hard-coded
-- total. With the uploaded database this is CEIL(592 * 0.40) = 237.
UPDATE `keystone_dungeon_config` cfg
INNER JOIN
(
    SELECT
        f.map_id,
        CEIL(SUM(f.forces_value) * 0.40) AS required_forces
    FROM `keystone_creature_forces` f
    INNER JOIN `world1`.`creature` c
        ON c.map = f.map_id
       AND c.id = f.creature_entry
       AND (c.spawnMask & 2) <> 0
    WHERE f.map_id = 670
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
SET cfg.required_forces = GREATEST(1, pool.required_forces)
WHERE cfg.map_id = 670;

-- Conditional activation gate. If the item catalogue has not yet been
-- imported, the map remains disabled; re-run this file after that migration.
UPDATE `keystone_dungeon_config` cfg
SET cfg.enabled = 1
WHERE cfg.map_id = 670
  AND cfg.required_forces > 0
  AND EXISTS
  (
      SELECT 1
      FROM `world1`.`instance_template` it
      WHERE it.map = 670
        AND it.script = 'instance_grim_batol'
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
      WHERE b.map_id = 670
        AND (b.difficulty_mask & 2) <> 0
        AND b.boss_id IN (0, 1, 2, 3)
  ) = 4
  AND
  (
      SELECT COUNT(*)
      FROM `keystone_boss_data` b
      WHERE b.map_id = 670
        AND (b.difficulty_mask & 2) <> 0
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
      WHERE f.map_id = 670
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
          WHERE map = 670
            AND (spawnMask & 2) <> 0
          GROUP BY map, id
      ) spawns
          ON spawns.map = f.map_id
         AND spawns.id = f.creature_entry
      WHERE f.map_id = 670
        AND (f.difficulty_mask & 2) <> 0
        AND f.is_boss = 0
  ) >= cfg.required_forces
  AND
  (
      SELECT COUNT(*)
      FROM `world1`.`item_template` i
      INNER JOIN `world1`.`item_script_names` s
          ON s.Id = i.entry
      WHERE i.entry BETWEEN 1007153 AND 1007171
        AND s.ScriptName = 'item_keystone_pilot'
  ) = 19;

COMMIT;

-- Verification 1: every configured force row must have a Heroic spawn.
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
WHERE f.map_id = 670
  AND (f.difficulty_mask & 2) <> 0
GROUP BY f.creature_entry, ct.name, f.forces_value
ORDER BY f.creature_entry;

-- Verification 2: exact boss-state IDs and live spawn coverage.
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
WHERE b.map_id = 670
  AND (b.difficulty_mask & 2) <> 0
GROUP BY b.boss_id, b.creature_entry, ct.name
ORDER BY b.boss_id;

-- Verification 3: activation status and current live force capacity.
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
    WHERE f.map_id = 670
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
WHERE cfg.map_id = 670;
