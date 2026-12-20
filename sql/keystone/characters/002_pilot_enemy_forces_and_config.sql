-- Keystone pilot: audited baseline Enemy Forces and dungeon timer configuration.
-- Source: maintainer-supplied 4.csv / 5.csv / 123.zip spawn exports for maps 645 and 725.
-- Target: Heroic 5-player instances only (the item script enforces Heroic).
--
-- Force policy for this first staging pass:
--   * One point per eligible database-spawned trash creature.
--   * Raz the Crazed (optional named elite in BRC) is worth 5 points.
--   * Target is 80% of the audited available force pool, rounded up.
--   * Creature GUID deduplication in the runtime prevents respawns/re-kills
--     from counting more than once in a run.
--   * Bosses, boss encounter helpers, triggers, pets, critters, neutral NPCs,
--     teleporters and DND helpers are deliberately excluded.
--
-- Calculated Heroic totals:
--   Blackrock Caverns: 165 regular + 2 * 5 Raz = 175 available; target 140.
--   The Stonecore: 278 available; target 223.
--
-- Apply after characters/001_keystone_schema.sql and review the live World DB
-- with world/005_pilot_readiness_audit.sql. This migration seeds the pilot data
-- but keeps both maps DISABLED until the conditional gate in
-- characters/006_enable_pilot_after_audit.sql succeeds.

USE `characters1`;

START TRANSACTION;

INSERT INTO `keystone_dungeon_config`
    (`map_id`, `enabled`, `time_limit_seconds`, `required_forces`,
     `health_damage_multiplier_per_level`, `min_keystone_level`,
     `max_keystone_level`, `two_upgrade_remaining_percent`,
     `three_upgrade_remaining_percent`)
VALUES
    (645, 0, 1800, 140, 1.0800, 2, 30, 40, 60),
    (725, 0, 1800, 223, 1.0800, 2, 30, 40, 60)
ON DUPLICATE KEY UPDATE
    `enabled` = VALUES(`enabled`),
    `time_limit_seconds` = VALUES(`time_limit_seconds`),
    `required_forces` = VALUES(`required_forces`),
    `health_damage_multiplier_per_level` = VALUES(`health_damage_multiplier_per_level`),
    `min_keystone_level` = VALUES(`min_keystone_level`),
    `max_keystone_level` = VALUES(`max_keystone_level`),
    `two_upgrade_remaining_percent` = VALUES(`two_upgrade_remaining_percent`),
    `three_upgrade_remaining_percent` = VALUES(`three_upgrade_remaining_percent`);

-- Replace Stonecore's generic mask=3 audit rows with the exact normal and
-- heroic boss entries found in the supplied spawn export. Boss slots remain
-- 0..3 and are reported by InstanceScript encounter state.
DELETE FROM `keystone_boss_data` WHERE `map_id` = 725;

INSERT INTO `keystone_boss_data`
    (`map_id`, `difficulty_mask`, `boss_id`, `creature_entry`, `display_order`)
VALUES
    (725, 1, 0, 43438, 0), -- Corborus
    (725, 1, 1, 43214, 1), -- Slabhide
    (725, 1, 2, 42188, 2), -- Ozruk
    (725, 1, 3, 42333, 3), -- High Priestess Azil
    (725, 2, 0, 49642, 0), -- Corborus (Heroic)
    (725, 2, 1, 49538, 1), -- Slabhide (Heroic)
    (725, 2, 2, 49654, 2), -- Ozruk (Heroic)
    (725, 2, 3, 49624, 3); -- High Priestess Azil (Heroic)

DELETE FROM `keystone_creature_forces` WHERE `map_id` IN (645, 725);

-- Blackrock Caverns: spawnMask=3, shared by Normal/Heroic.
-- Excludes bosses 39665/39679/39698/39700/39705, Beauty's pets,
-- Beauty's encounter pets, encounter helpers, DND/trigger NPCs, neutral
-- Finkle, and Fire Cyclone encounter actors. Bellows Slaves and Incendiary
-- Sparks are hostile killable trash and are included.
INSERT INTO `keystone_creature_forces`
    (`map_id`, `difficulty_mask`, `creature_entry`, `forces_value`, `is_boss`)
VALUES
    (645, 3, 39670, 5, 0), -- Raz the Crazed, optional named elite
    (645, 3, 39708, 1, 0), -- Twilight Flame Caller
    (645, 3, 39978, 1, 0), -- Twilight Torturer
    (645, 3, 39980, 1, 0), -- Twilight Sadist
    (645, 3, 39982, 1, 0), -- Crazed Mage
    (645, 3, 39985, 1, 0), -- Mad Prisoner
    (645, 3, 39987, 1, 0), -- Evolved Twilight Zealot
    (645, 3, 39990, 1, 0), -- Twilight Zealot
    (645, 3, 39994, 1, 0), -- Conflagration
    (645, 3, 40004, 1, 0), -- Quicksilver
    (645, 3, 40017, 1, 0), -- Twilight Element Warden
    (645, 3, 40019, 1, 0), -- Twilight Obsidian Borer
    (645, 3, 40021, 1, 0), -- Incendiary Spark
    (645, 3, 40023, 1, 0), -- Defiled Earth Rager
    (645, 3, 40084, 1, 0), -- Bellows Slave
    (645, 3, 50284, 1, 0); -- Twilight Zealot

-- The Stonecore Normal. Each eligible DB spawn contributes one point.
INSERT INTO `keystone_creature_forces`
    (`map_id`, `difficulty_mask`, `creature_entry`, `forces_value`, `is_boss`)
VALUES
    (725, 1, 42428, 1, 0), -- Devout Follower
    (725, 1, 42691, 1, 0), -- Stonecore Rift Conjurer
    (725, 1, 42692, 1, 0), -- Stonecore Bruiser
    (725, 1, 42695, 1, 0), -- Stonecore Sentry
    (725, 1, 42696, 1, 0), -- Stonecore Warbringer
    (725, 1, 42789, 1, 0), -- Stonecore Magmalord
    (725, 1, 42808, 1, 0), -- Stonecore Flayer
    (725, 1, 42810, 1, 0), -- Crystalspawn Giant
    (725, 1, 42845, 1, 0), -- Rock Borer
    (725, 1, 43430, 1, 0), -- Stonecore Berserker
    (725, 1, 43537, 1, 0), -- Stonecore Earthshaper
    (725, 1, 43662, 1, 0); -- Unbound Earth Rager

-- The Stonecore Heroic. Heroic template entries are distinct from Normal.
INSERT INTO `keystone_creature_forces`
    (`map_id`, `difficulty_mask`, `creature_entry`, `forces_value`, `is_boss`)
VALUES
    (725, 2, 49647, 1, 0), -- Crystalspawn Giant (H)
    (725, 2, 49648, 1, 0), -- Devout Follower (H)
    (725, 2, 49655, 1, 0), -- Rock Borer (H)
    (725, 2, 49660, 1, 0), -- Stonecore Berserker (H)
    (725, 2, 49661, 1, 0), -- Stonecore Bruiser (H)
    (725, 2, 49662, 1, 0), -- Stonecore Earthshaper (H)
    (725, 2, 49663, 1, 0), -- Stonecore Flayer (H)
    (725, 2, 49664, 1, 0), -- Stonecore Magmalord (H)
    (725, 2, 49665, 1, 0), -- Stonecore Rift Conjurer (H)
    (725, 2, 49666, 1, 0), -- Stonecore Sentry (H)
    (725, 2, 49667, 1, 0), -- Stonecore Warbringer (H)
    (725, 2, 49669, 1, 0); -- Unbound Earth Rager (H)

COMMIT;

-- Both maps intentionally remain disabled here. Run the read-only World DB audit,
-- then execute 006_enable_pilot_after_audit.sql to enable only if all gates pass.
-- Post-import verification. Expected force rows: 16 BRC, 12 Stonecore Normal,
-- and 12 Stonecore Heroic; the dungeon config contains exactly two rows.
SELECT map_id, enabled, time_limit_seconds, required_forces,
       health_damage_multiplier_per_level, min_keystone_level, max_keystone_level
FROM keystone_dungeon_config
WHERE map_id IN (645, 725)
ORDER BY map_id;

-- This sum is only the configured per-entry weights. It is NOT the total live
-- Enemy Forces pool; the latter is calculated from world1.creature spawn rows
-- by world/005_pilot_readiness_audit.sql.
SELECT map_id, difficulty_mask, COUNT(*) AS force_entries,
       SUM(forces_value) AS configured_entry_weight_sum
FROM keystone_creature_forces
WHERE map_id IN (645, 725)
GROUP BY map_id, difficulty_mask
ORDER BY map_id, difficulty_mask;

SELECT map_id, difficulty_mask, boss_id, creature_entry
FROM keystone_boss_data
WHERE map_id IN (645, 725)
ORDER BY map_id, difficulty_mask, boss_id;
