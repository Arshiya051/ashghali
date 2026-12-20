-- ============================================================================
-- PARS-WOW | The Vortex Pinnacle (Map 657) Keystone configuration
-- Target: characters1 | MySQL 5.7 / SQLyog
--
-- Adds authoritative boss slots and trash entries from
-- scripts/Kalimdor/TheVortexPinnacle/the_vortex_pinnacle.h.
-- All 11 entries in the script's "Trash mobs" section are force targets.
-- Slipstreams, Skyfall, boss helpers, Golden Orb and wind actors are excluded.
--
-- required_forces is calculated from LIVE Heroic (spawnMask bit 2) rows:
-- 80% of the eligible configured trash spawn pool, rounded up.
-- The map remains DISABLED until the read-only World audit is reviewed.
-- ============================================================================

USE `characters1`;

START TRANSACTION;

INSERT INTO `keystone_dungeon_config`
    (`map_id`, `enabled`, `time_limit_seconds`, `required_forces`,
     `health_damage_multiplier_per_level`, `min_keystone_level`,
     `max_keystone_level`, `two_upgrade_remaining_percent`,
     `three_upgrade_remaining_percent`)
VALUES
    (657, 0, 1800, 1, 1.0800, 2, 20, 40, 60)
ON DUPLICATE KEY UPDATE
    `enabled` = 0,
    `time_limit_seconds` = VALUES(`time_limit_seconds`),
    `health_damage_multiplier_per_level` = VALUES(`health_damage_multiplier_per_level`),
    `min_keystone_level` = VALUES(`min_keystone_level`),
    `max_keystone_level` = VALUES(`max_keystone_level`),
    `two_upgrade_remaining_percent` = VALUES(`two_upgrade_remaining_percent`),
    `three_upgrade_remaining_percent` = VALUES(`three_upgrade_remaining_percent`);

DELETE FROM `keystone_boss_data` WHERE `map_id` = 657;
INSERT INTO `keystone_boss_data`
    (`map_id`, `difficulty_mask`, `boss_id`, `creature_entry`, `display_order`)
VALUES
    (657, 3, 0, 43878, 0), -- Grand Vizier Ertan
    (657, 3, 1, 43873, 1), -- Altairus
    (657, 3, 2, 43875, 2); -- Asaad

DELETE FROM `keystone_creature_forces` WHERE `map_id` = 657;
INSERT INTO `keystone_creature_forces`
    (`map_id`, `difficulty_mask`, `creature_entry`, `forces_value`, `is_boss`)
VALUES
    (657, 3, 45915, 1, 0), -- Armored Mistral
    (657, 3, 45917, 1, 0), -- Cloud Prince
    (657, 3, 45922, 1, 0), -- Empyrean Assassin
    (657, 3, 45928, 1, 0), -- Executor of the Caliph
    (657, 3, 45477, 1, 0), -- Gust Soldier
    (657, 3, 45572, 1, 0), -- Howling Gale
    (657, 3, 45704, 1, 0), -- Lurking Tempest
    (657, 3, 45930, 1, 0), -- Minister of Air
    (657, 3, 45935, 1, 0), -- Temple Adept
    (657, 3, 45919, 1, 0), -- Young Storm Dragon
    (657, 3, 45912, 1, 0); -- Wild Vortex

-- Derive the target from actual Heroic spawn rows, never from guessed totals.
UPDATE `keystone_dungeon_config` cfg
SET cfg.`required_forces` =
(
    SELECT GREATEST(1, CEIL(COUNT(*) * 0.80))
    FROM world1.`creature` c
    WHERE c.`map` = 657
      AND (c.`spawnMask` & 2) <> 0
      AND c.`id` IN
      (45915,45917,45922,45928,45477,45572,45704,45930,45935,45919,45912)
)
WHERE cfg.`map_id` = 657;

COMMIT;

-- Verification: force pool must be nonzero and all 3 boss templates must exist.
SELECT map_id, enabled, time_limit_seconds, required_forces,
       min_keystone_level, max_keystone_level
FROM keystone_dungeon_config
WHERE map_id = 657;

SELECT map_id, difficulty_mask, boss_id, creature_entry, display_order
FROM keystone_boss_data
WHERE map_id = 657
ORDER BY difficulty_mask, boss_id;

SELECT map_id, difficulty_mask, COUNT(*) AS force_entries,
       SUM(forces_value) AS configured_entry_weight_sum
FROM keystone_creature_forces
WHERE map_id = 657
GROUP BY map_id, difficulty_mask;

SELECT
    f.creature_entry,
    f.forces_value,
    COUNT(c.guid) AS heroic_spawn_count,
    COUNT(c.guid) * f.forces_value AS available_force_points
FROM keystone_creature_forces f
LEFT JOIN world1.creature c
    ON c.map = f.map_id
   AND c.id = f.creature_entry
   AND (c.spawnMask & 2) <> 0
WHERE f.map_id = 657
  AND (f.difficulty_mask & 2) <> 0
GROUP BY f.creature_entry, f.forces_value
ORDER BY f.creature_entry;

SELECT
    b.boss_id, b.creature_entry,
    ct.name AS boss_name,
    COUNT(c.guid) AS heroic_spawn_count
FROM keystone_boss_data b
LEFT JOIN world1.creature_template ct ON ct.entry = b.creature_entry
LEFT JOIN world1.creature c
    ON c.map = b.map_id
   AND c.id = b.creature_entry
   AND (c.spawnMask & 2) <> 0
WHERE b.map_id = 657
  AND (b.difficulty_mask & 2) <> 0
GROUP BY b.boss_id, b.creature_entry, ct.name
ORDER BY b.boss_id;

-- IMPORTANT: enabled intentionally remains 0 until world/013_vortex_pinnacle_readiness_audit.sql
-- has been reviewed and all missing template/spawn rows are resolved.
