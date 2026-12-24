-- =============================================================================
-- PARS-WOW | Consolidated CHARACTER database deployment bundle
-- Target database: characters
-- MySQL 5.7 / SQLyog compatible; generated from tracked Character-side migrations.
--
-- IMPORTANT:
--   * Back up the production characters database before importing.
--   * Stop worldserver during deployment.
--   * Select the production database named 'characters' before executing.
--   * World-side objects are intentionally excluded; this bundle reads world1
--     for spawn/item/script validation and expects the production world1 DB.
--   * This bundle does not copy player characters or overwrite player data.
--   * Conditional activation gates only enable dungeons whose world1 data passes.
--
-- sql/ch1 and sql/w1 are database snapshots, NOT migrations. They contain
-- DROP TABLE / CREATE TABLE / INSERT exports and must not be imported over a
-- live production database.
-- =============================================================================

USE `characters`;


-- =============================================================================
-- 01 | Initial Keystone character schema
-- Source: sql/keystone/characters/001_keystone_schema.sql
-- =============================================================================

-- Keystone Pilot schema (MySQL 5.7+/MariaDB 10.2+)
-- Run against the CHARACTER database only after taking a backup.
-- All tables are additive; this migration does not alter existing server tables.

CREATE TABLE IF NOT EXISTS `character_keystone` (
  `guid` INT UNSIGNED NOT NULL,
  `item_guid` INT UNSIGNED NOT NULL,
  `map_id` SMALLINT UNSIGNED NOT NULL DEFAULT 0,
  `keystone_level` TINYINT UNSIGNED NOT NULL DEFAULT 2,
  `is_depleted` TINYINT(1) NOT NULL DEFAULT 0,
  `active_run_id` BIGINT UNSIGNED NULL DEFAULT NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`guid`),
  UNIQUE KEY `uq_character_keystone_item` (`item_guid`),
  KEY `idx_character_keystone_map_level` (`map_id`, `keystone_level`),
  KEY `idx_character_keystone_active_run` (`active_run_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- Persist the once-per-calendar-day random Keystone dungeon change.
CREATE TABLE IF NOT EXISTS `character_keystone_daily_actions` (
  `guid` INT UNSIGNED NOT NULL,
  `last_reroll_date` DATE NULL DEFAULT NULL,
  PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `keystone_runs` (
  `run_id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `map_id` SMALLINT UNSIGNED NOT NULL,
  `instance_id` INT UNSIGNED NOT NULL,
  `difficulty` TINYINT UNSIGNED NOT NULL,
  `keystone_level` TINYINT UNSIGNED NOT NULL,
  `key_owner_guid` INT UNSIGNED NOT NULL,
  `key_item_guid` INT UNSIGNED NOT NULL,
  `state` VARCHAR(16) NOT NULL DEFAULT 'COUNTDOWN',
  `started_at` DATETIME NULL,
  `finished_at` DATETIME NULL,
  `time_limit_ms` INT UNSIGNED NOT NULL,
  `elapsed_ms` INT UNSIGNED NOT NULL DEFAULT 0,
  `forces_current` INT UNSIGNED NOT NULL DEFAULT 0,
  `forces_required` INT UNSIGNED NOT NULL DEFAULT 10000,
  `deaths` SMALLINT UNSIGNED NOT NULL DEFAULT 0,
  `result_level` TINYINT UNSIGNED NULL,
  `reward_claimed` TINYINT(1) NOT NULL DEFAULT 0,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`run_id`),
  -- Instance IDs can be reused after an instance is unloaded/reset.
  -- Runtime code must enforce one active run per live instance.
  KEY `idx_keystone_instance` (`map_id`, `instance_id`),
  KEY `idx_keystone_runs_state_created` (`state`, `created_at`),
  KEY `idx_keystone_run_key` (`key_owner_guid`, `key_item_guid`, `state`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- Ephemeral uniqueness guard for one active run per instance and one active
-- reservation per physical Keystone item. Rows are removed at terminalization
-- or startup recovery; historical runs remain in keystone_runs.
CREATE TABLE IF NOT EXISTS `keystone_active_instances` (
  `map_id` SMALLINT UNSIGNED NOT NULL,
  `instance_id` INT UNSIGNED NOT NULL,
  `run_id` BIGINT UNSIGNED NOT NULL,
  `key_owner_guid` INT UNSIGNED NOT NULL,
  `key_item_guid` INT UNSIGNED NOT NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`map_id`, `instance_id`),
  UNIQUE KEY `uq_keystone_active_run` (`run_id`),
  UNIQUE KEY `uq_keystone_active_item` (`key_owner_guid`, `key_item_guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `keystone_run_members` (
  `run_id` BIGINT UNSIGNED NOT NULL,
  `character_guid` INT UNSIGNED NOT NULL,
  `role` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `joined_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`run_id`, `character_guid`),
  KEY `idx_keystone_member_character` (`character_guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `keystone_dungeon_config` (
  `map_id` SMALLINT UNSIGNED NOT NULL,
  `enabled` TINYINT(1) NOT NULL DEFAULT 0,
  `time_limit_seconds` SMALLINT UNSIGNED NOT NULL,
  `required_forces` INT UNSIGNED NOT NULL DEFAULT 10000,
  `health_damage_multiplier_per_level` DECIMAL(6,4) NOT NULL DEFAULT 1.0800,
  `min_keystone_level` TINYINT UNSIGNED NOT NULL DEFAULT 2,
  `max_keystone_level` TINYINT UNSIGNED NOT NULL DEFAULT 30,
  `two_upgrade_remaining_percent` TINYINT UNSIGNED NOT NULL DEFAULT 40,
  `three_upgrade_remaining_percent` TINYINT UNSIGNED NOT NULL DEFAULT 60,
  PRIMARY KEY (`map_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- difficulty_mask uses spawnMask-compatible bits: 1=Normal, 2=Heroic, 3=both.
CREATE TABLE IF NOT EXISTS `keystone_boss_data` (
  `map_id` SMALLINT UNSIGNED NOT NULL,
  `difficulty_mask` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `boss_id` TINYINT UNSIGNED NOT NULL,
  `creature_entry` INT UNSIGNED NOT NULL,
  `display_order` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  PRIMARY KEY (`map_id`, `difficulty_mask`, `boss_id`),
  UNIQUE KEY `uq_keystone_boss_entry` (`map_id`, `difficulty_mask`, `creature_entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `keystone_creature_forces` (
  `map_id` SMALLINT UNSIGNED NOT NULL,
  `difficulty_mask` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `creature_entry` INT UNSIGNED NOT NULL,
  `forces_value` SMALLINT UNSIGNED NOT NULL DEFAULT 1,
  `is_boss` TINYINT(1) NOT NULL DEFAULT 0,
  PRIMARY KEY (`map_id`, `difficulty_mask`, `creature_entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `keystone_best_runs` (
  `character_guid` INT UNSIGNED NOT NULL,
  `map_id` SMALLINT UNSIGNED NOT NULL,
  `best_level` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `best_time_ms` INT UNSIGNED NOT NULL DEFAULT 0,
  `completed_at` DATETIME NOT NULL,
  PRIMARY KEY (`character_guid`, `map_id`),
  KEY `idx_keystone_best_map_level` (`map_id`, `best_level`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- No guessed trash entries, force values, or active dungeon rows are inserted.
-- The boss slots below are the exact entries from the checked-in instance scripts.

-- Boss slots are sourced from the active instance-script constants.
-- difficulty_mask=3 means the same boss entry is used for Normal and Heroic.
INSERT IGNORE INTO `keystone_boss_data`
  (`map_id`, `difficulty_mask`, `boss_id`, `creature_entry`, `display_order`)
VALUES
  (645, 3, 0, 39665, 0), -- Rom'ogg Bonecrusher
  (645, 3, 1, 39679, 1), -- Corla
  (645, 3, 2, 39698, 2), -- Karsh Steelbender
  (645, 3, 3, 39700, 3), -- Beauty
  (645, 3, 4, 39705, 4), -- Ascendant Lord Obsidius
  (725, 3, 0, 43438, 0), -- Corborus
  (725, 3, 1, 43214, 1), -- Slabhide
  (725, 3, 2, 42188, 2), -- Ozruk
  (725, 3, 3, 42333, 3); -- High Priestess Azil

-- Enemy Forces are intentionally not seeded: eligible trash entries and
-- per-entry values still require validation against the live World database.


-- =============================================================================
-- 02 | Runtime safety upgrade
-- Source: sql/keystone/characters/002_keystone_runtime_safety.sql
-- =============================================================================

-- Idempotent upgrade for legacy Keystone schemas.
-- Run against characters. Fresh installs from 001_keystone_schema.sql may skip it.
-- MySQL 5.7 compatible; each DDL operation is guarded by information_schema.
USE `characters`;

-- keystone_runs: replace the old unique instance index only when it exists.
SET @ddl = IF(
  EXISTS(SELECT 1 FROM information_schema.statistics
         WHERE table_schema = DATABASE() AND table_name = 'keystone_runs'
           AND index_name = 'uq_keystone_instance'),
  'ALTER TABLE `keystone_runs` DROP INDEX `uq_keystone_instance`',
  'SELECT ''uq_keystone_instance already absent'' AS migration_note'
);
PREPARE stmt FROM @ddl; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @ddl = IF(
  NOT EXISTS(SELECT 1 FROM information_schema.statistics
             WHERE table_schema = DATABASE() AND table_name = 'keystone_runs'
               AND index_name = 'idx_keystone_instance'),
  'ALTER TABLE `keystone_runs` ADD KEY `idx_keystone_instance` (`map_id`, `instance_id`)',
  'SELECT ''idx_keystone_instance already present'' AS migration_note'
);
PREPARE stmt FROM @ddl; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @ddl = IF(
  NOT EXISTS(SELECT 1 FROM information_schema.columns
             WHERE table_schema = DATABASE() AND table_name = 'keystone_runs'
               AND column_name = 'reward_claimed'),
  'ALTER TABLE `keystone_runs` ADD COLUMN `reward_claimed` TINYINT(1) NOT NULL DEFAULT 0 AFTER `result_level`',
  'SELECT ''reward_claimed already present'' AS migration_note'
);
PREPARE stmt FROM @ddl; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- Boss table: add difficulty_mask only on old schemas, then normalize its PK.
SET @ddl = IF(
  NOT EXISTS(SELECT 1 FROM information_schema.columns
             WHERE table_schema = DATABASE() AND table_name = 'keystone_boss_data'
               AND column_name = 'difficulty_mask'),
  'ALTER TABLE `keystone_boss_data` ADD COLUMN `difficulty_mask` TINYINT UNSIGNED NOT NULL DEFAULT 1 AFTER `map_id`',
  'SELECT ''boss difficulty_mask already present'' AS migration_note'
);
PREPARE stmt FROM @ddl; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @pk = (
  SELECT GROUP_CONCAT(column_name ORDER BY seq_in_index SEPARATOR ',')
  FROM information_schema.statistics
  WHERE table_schema = DATABASE() AND table_name = 'keystone_boss_data'
    AND index_name = 'PRIMARY'
);
SET @ddl = IF(
  COALESCE(@pk, '') <> 'map_id,difficulty_mask,boss_id',
  'ALTER TABLE `keystone_boss_data` DROP PRIMARY KEY, ADD PRIMARY KEY (`map_id`, `difficulty_mask`, `boss_id`)',
  'SELECT ''keystone_boss_data primary key already normalized'' AS migration_note'
);
PREPARE stmt FROM @ddl; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @ddl = IF(
  EXISTS(SELECT 1 FROM information_schema.statistics
         WHERE table_schema = DATABASE() AND table_name = 'keystone_boss_data'
           AND index_name = 'uq_keystone_boss_entry'),
  'SELECT ''uq_keystone_boss_entry already present'' AS migration_note',
  'ALTER TABLE `keystone_boss_data` ADD UNIQUE KEY `uq_keystone_boss_entry` (`map_id`, `difficulty_mask`, `creature_entry`)'
);
PREPARE stmt FROM @ddl; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- Enemy Forces table: same guarded column and primary-key normalization.
SET @ddl = IF(
  NOT EXISTS(SELECT 1 FROM information_schema.columns
             WHERE table_schema = DATABASE() AND table_name = 'keystone_creature_forces'
               AND column_name = 'difficulty_mask'),
  'ALTER TABLE `keystone_creature_forces` ADD COLUMN `difficulty_mask` TINYINT UNSIGNED NOT NULL DEFAULT 1 AFTER `map_id`',
  'SELECT ''forces difficulty_mask already present'' AS migration_note'
);
PREPARE stmt FROM @ddl; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @pk = (
  SELECT GROUP_CONCAT(column_name ORDER BY seq_in_index SEPARATOR ',')
  FROM information_schema.statistics
  WHERE table_schema = DATABASE() AND table_name = 'keystone_creature_forces'
    AND index_name = 'PRIMARY'
);
SET @ddl = IF(
  COALESCE(@pk, '') <> 'map_id,difficulty_mask,creature_entry',
  'ALTER TABLE `keystone_creature_forces` DROP PRIMARY KEY, ADD PRIMARY KEY (`map_id`, `difficulty_mask`, `creature_entry`)',
  'SELECT ''keystone_creature_forces primary key already normalized'' AS migration_note'
);
PREPARE stmt FROM @ddl; EXECUTE stmt; DEALLOCATE PREPARE stmt;


-- =============================================================================
-- 03 | Pilot config and baseline Enemy Forces
-- Source: sql/keystone/characters/002_pilot_enemy_forces_and_config.sql
-- =============================================================================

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

USE `characters`;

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


-- =============================================================================
-- 04 | Physical item/run reservation fields
-- Source: sql/keystone/characters/003_keystone_item_run_lock.sql
-- =============================================================================

-- Idempotent upgrade for installations missing item/run reservation fields.
-- Run against characters. Fresh installs from 001_keystone_schema.sql may skip it.
USE `characters`;

SET @ddl = IF(
  NOT EXISTS(SELECT 1 FROM information_schema.columns WHERE table_schema=DATABASE()
    AND table_name='character_keystone' AND column_name='active_run_id'),
  'ALTER TABLE `character_keystone` ADD COLUMN `active_run_id` BIGINT UNSIGNED NULL DEFAULT NULL AFTER `is_depleted`',
  'SELECT ''character_keystone.active_run_id already present'' AS migration_note'
);
PREPARE stmt FROM @ddl; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @ddl = IF(
  NOT EXISTS(SELECT 1 FROM information_schema.statistics WHERE table_schema=DATABASE()
    AND table_name='character_keystone' AND index_name='idx_character_keystone_active_run'),
  'ALTER TABLE `character_keystone` ADD KEY `idx_character_keystone_active_run` (`active_run_id`)',
  'SELECT ''idx_character_keystone_active_run already present'' AS migration_note'
);
PREPARE stmt FROM @ddl; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @ddl = IF(
  NOT EXISTS(SELECT 1 FROM information_schema.columns WHERE table_schema=DATABASE()
    AND table_name='keystone_runs' AND column_name='key_owner_guid'),
  'ALTER TABLE `keystone_runs` ADD COLUMN `key_owner_guid` INT UNSIGNED NOT NULL DEFAULT 0 AFTER `keystone_level`',
  'SELECT ''keystone_runs.key_owner_guid already present'' AS migration_note'
);
PREPARE stmt FROM @ddl; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @ddl = IF(
  NOT EXISTS(SELECT 1 FROM information_schema.columns WHERE table_schema=DATABASE()
    AND table_name='keystone_runs' AND column_name='key_item_guid'),
  'ALTER TABLE `keystone_runs` ADD COLUMN `key_item_guid` INT UNSIGNED NOT NULL DEFAULT 0 AFTER `key_owner_guid`',
  'SELECT ''keystone_runs.key_item_guid already present'' AS migration_note'
);
PREPARE stmt FROM @ddl; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @ddl = IF(
  NOT EXISTS(SELECT 1 FROM information_schema.statistics WHERE table_schema=DATABASE()
    AND table_name='keystone_runs' AND index_name='idx_keystone_run_key'),
  'ALTER TABLE `keystone_runs` ADD KEY `idx_keystone_run_key` (`key_owner_guid`, `key_item_guid`, `state`)',
  'SELECT ''idx_keystone_run_key already present'' AS migration_note'
);
PREPARE stmt FROM @ddl; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @ddl = IF(
  NOT EXISTS(SELECT 1 FROM information_schema.columns WHERE table_schema=DATABASE()
    AND table_name='keystone_dungeon_config' AND column_name='two_upgrade_remaining_percent'),
  'ALTER TABLE `keystone_dungeon_config` ADD COLUMN `two_upgrade_remaining_percent` TINYINT UNSIGNED NOT NULL DEFAULT 40 AFTER `max_keystone_level`',
  'SELECT ''two_upgrade_remaining_percent already present'' AS migration_note'
);
PREPARE stmt FROM @ddl; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @ddl = IF(
  NOT EXISTS(SELECT 1 FROM information_schema.columns WHERE table_schema=DATABASE()
    AND table_name='keystone_dungeon_config' AND column_name='three_upgrade_remaining_percent'),
  'ALTER TABLE `keystone_dungeon_config` ADD COLUMN `three_upgrade_remaining_percent` TINYINT UNSIGNED NOT NULL DEFAULT 60 AFTER `two_upgrade_remaining_percent`',
  'SELECT ''three_upgrade_remaining_percent already present'' AS migration_note'
);
PREPARE stmt FROM @ddl; EXECUTE stmt; DEALLOCATE PREPARE stmt;


-- =============================================================================
-- 05 | Active instance guard
-- Source: sql/keystone/characters/004_keystone_active_instance_guard.sql
-- =============================================================================

-- Add the active-run uniqueness guard to installations that already
-- applied Keystone migrations 001, 002, and 003.
-- Safe to re-run: the table is created only when it does not already exist.
-- Run against the CHARACTER database after a backup.

CREATE TABLE IF NOT EXISTS `keystone_active_instances` (
  `map_id` SMALLINT UNSIGNED NOT NULL,
  `instance_id` INT UNSIGNED NOT NULL,
  `run_id` BIGINT UNSIGNED NOT NULL,
  `key_owner_guid` INT UNSIGNED NOT NULL,
  `key_item_guid` INT UNSIGNED NOT NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`map_id`, `instance_id`),
  UNIQUE KEY `uq_keystone_active_run` (`run_id`),
  UNIQUE KEY `uq_keystone_active_item` (`key_owner_guid`, `key_item_guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;


-- =============================================================================
-- 06 | Pilot boss encounter mappings
-- Source: sql/keystone/characters/005_keystone_pilot_bosses.sql
-- =============================================================================

-- Seed boss slot mappings verified against the Cataclysm 4.3.4 instance scripts.
-- Safe to run once on existing Keystone installations; INSERT IGNORE is repeatable.
-- difficulty_mask=3 means both Normal and Heroic use the same creature entry.

INSERT IGNORE INTO `keystone_boss_data`
  (`map_id`, `difficulty_mask`, `boss_id`, `creature_entry`, `display_order`)
VALUES
  (645, 3, 0, 39665, 0), -- Rom'ogg Bonecrusher
  (645, 3, 1, 39679, 1), -- Corla
  (645, 3, 2, 39698, 2), -- Karsh Steelbender
  (645, 3, 3, 39700, 3), -- Beauty
  (645, 3, 4, 39705, 4), -- Ascendant Lord Obsidius
  (725, 3, 0, 43438, 0), -- Corborus
  (725, 3, 1, 43214, 1), -- Slabhide
  (725, 3, 2, 42188, 2), -- Ozruk
  (725, 3, 3, 42333, 3); -- High Priestess Azil

-- No Enemy Forces rows or enabled dungeon configs are inserted here.


-- =============================================================================
-- 07 | Keystone level cap and pending rewards
-- Source: sql/keystone/characters/007_keystone_catalog_level_cap.sql
-- =============================================================================

-- Restrict the active pilot to the supported physical Keystone catalogue (+2..+20).
-- Target database: characters. Safe to re-run.

USE `characters`;

CREATE TABLE IF NOT EXISTS `keystone_pending_rewards` (
  `character_guid` INT UNSIGNED NOT NULL,
  `map_id` SMALLINT UNSIGNED NOT NULL,
  `keystone_level` TINYINT UNSIGNED NOT NULL,
  `is_depleted` TINYINT(1) NOT NULL DEFAULT 0,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`character_guid`),
  KEY `idx_keystone_pending_map_level` (`map_id`, `keystone_level`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

UPDATE `keystone_dungeon_config`
SET `max_keystone_level` = 20
WHERE `map_id` IN (645, 725);

SELECT `map_id`, `enabled`, `min_keystone_level`, `max_keystone_level`
FROM `keystone_dungeon_config`
WHERE `map_id` IN (645, 725)
ORDER BY `map_id`;


-- =============================================================================
-- 08 | Vortex Pinnacle boss and force mappings
-- Source: sql/keystone/characters/008_vortex_pinnacle_keystone.sql
-- =============================================================================

-- ============================================================================
-- PARS-WOW | The Vortex Pinnacle (Map 657) Keystone configuration
-- Target: characters | MySQL 5.7 / SQLyog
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

USE `characters`;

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


-- =============================================================================
-- 09 | Shadowfang Keep objectives
-- Source: sql/custom/characters/keystone/keystone_shadowfang_keep_objectives.sql
-- =============================================================================

-- ============================================================================
-- PARS-WOW | Shadowfang Keep Keystone objectives (Map 33)
-- Target: characters; authoritative spawn/template source: world1.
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

USE `characters`;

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


-- =============================================================================
-- 10 | Deadmines objectives
-- Source: sql/custom/characters/keystone/keystone_deadmines_objectives.sql
-- =============================================================================

-- ============================================================================
-- PARS-WOW | Deadmines Keystone objectives (Map 36)
-- Target: characters; authoritative spawn/template source: world1.
-- MySQL 5.7 / SQLyog compatible. Safe to re-run.
--
-- Live Heroic inventory review:
--   363 Heroic spawn rows.
--   6 Keystone boss-state slots (InstanceScript IDs 0,1,2,3,4,6).
--   25 hostile trash entries covering 145 live spawns.
--   Remaining rows are team-specific friendly actors, service/event NPCs,
--   vehicles/cannons, quest triggers, mining explosives, and critters.
--   required_forces = CEIL(145 * 0.80) = 116.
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

USE `characters`;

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
-- SUM(force value for each matching spawn) = 145; target = 116.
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


-- =============================================================================
-- 11 | Zul'Aman objectives
-- Source: sql/custom/characters/keystone/keystone_zulaman_objectives.sql
-- =============================================================================

-- ============================================================================
-- PARS-WOW | Zul'Aman Keystone objectives (Map 568)
-- Target: characters; authoritative spawn/template source: world1.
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

USE `characters`;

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


-- =============================================================================
-- 12 | Throne of the Tides objectives
-- Source: sql/custom/characters/keystone/keystone_throne_of_the_tides_objectives.sql
-- =============================================================================

-- ============================================================================
-- PARS-WOW | Throne of the Tides Keystone objectives (Map 643)
-- Target: characters; authoritative spawn/template source: world1.
-- MySQL 5.7 / SQLyog compatible. Safe to re-run.
--
-- Live Heroic inventory review:
--   79 Heroic spawn rows.
--   5 internal instance boss-state slots, but only 4 actual boss encounters.
--   13 hostile trash entries covering 60 live spawns.
--   Remaining rows are Ozumat/tentacle helpers and event objects.
--   required_forces = CEIL(60 * 0.80) = 48.
--
-- Boss slots follow throne_of_the_tides.h:
--   0 Lady Naz'jar, 1 Commander Ulthok, 2 Erunak/Mindbender, 4 Ozumat.
--   Erunak and Ghur'sha are two phases of one encounter. Ghur'sha is a
--   vehicle passenger; Ozumat is summoned by the instance.
--
-- Run the all-dungeon item catalogue migration first. This file only enables
-- the map if all five boss templates, all force spawns, the instance script,
-- and all 19 item bindings pass their database checks.
-- ============================================================================

USE `characters`;

START TRANSACTION;

INSERT IGNORE INTO `keystone_dungeon_config`
(
    map_id, enabled, time_limit_seconds, required_forces,
    health_damage_multiplier_per_level, min_keystone_level, max_keystone_level,
    two_upgrade_remaining_percent, three_upgrade_remaining_percent
)
VALUES (643, 0, 1800, 1, 1.0800, 2, 20, 40, 60);

DELETE FROM `keystone_boss_data` WHERE map_id = 643;
DELETE FROM `keystone_creature_forces` WHERE map_id = 643;

INSERT INTO `keystone_boss_data`
    (map_id, difficulty_mask, boss_id, creature_entry, display_order)
VALUES
    (643, 2, 0, 40586, 0), -- Lady Naz'jar
    (643, 2, 1, 40765, 1), -- Commander Ulthok
    (643, 2, 2, 40825, 2), -- Erunak / Mindbender encounter
    (643, 2, 4, 44566, 3); -- Ozumat (summoned encounter boss)

INSERT INTO `keystone_creature_forces`
    (map_id, difficulty_mask, creature_entry, forces_value, is_boss)
VALUES
    (643, 2, 39616, 1, 0), -- Naz'jar Invader
    (643, 2, 39959, 1, 0), -- Lady Naz'jar (entrance gauntlet actor)
    (643, 2, 39960, 1, 0), -- Deep Murloc Drudge
    (643, 2, 40577, 1, 0), -- Naz'jar Sentinel
    (643, 2, 40579, 1, 0), -- Deep Murloc Hunter
    (643, 2, 40584, 1, 0), -- Naz'jar Invader
    (643, 2, 40634, 1, 0), -- Naz'jar Tempest Witch
    (643, 2, 40923, 1, 0), -- Unstable Corruption
    (643, 2, 40925, 1, 0), -- Tainted Sentry
    (643, 2, 40935, 1, 0), -- Gilgoblin Hunter
    (643, 2, 40943, 1, 0), -- Gilgoblin Aquamage
    (643, 2, 41096, 1, 0), -- Naz'jar Spiritmender
    (643, 2, 41139, 1, 0); -- Naz'jar Spiritmender

-- Spawn-weighted target from live Heroic world1 data:
-- SUM(force value for each matching spawn) = 60; target = 48.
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
    WHERE f.map_id = 643
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
SET cfg.required_forces = GREATEST(1, pool.required_forces)
WHERE cfg.map_id = 643;

UPDATE `keystone_dungeon_config` cfg
SET cfg.enabled = 1
WHERE cfg.map_id = 643
  AND cfg.required_forces > 0
  AND EXISTS
  (
      SELECT 1
      FROM `world1`.`instance_template` it
      WHERE it.map = 643
        AND it.script = 'instance_throne_of_the_tides'
  )
  AND
  (
      SELECT COUNT(DISTINCT b.boss_id)
      FROM `keystone_boss_data` b
      INNER JOIN `world1`.`creature_template` ct
          ON ct.entry = b.creature_entry
      WHERE b.map_id = 643
        AND (b.difficulty_mask & 2) <> 0
        AND b.boss_id IN (0, 1, 2, 4)
  ) = 4
  AND
  (
      SELECT COUNT(*)
      FROM `keystone_boss_data` b
      WHERE b.map_id = 643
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
      WHERE b.map_id = 643
        AND (b.difficulty_mask & 2) <> 0
        AND b.boss_id IN (0, 1, 2)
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
      WHERE f.map_id = 643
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
          WHERE map = 643
            AND (spawnMask & 2) <> 0
          GROUP BY map, id
      ) spawns
          ON spawns.map = f.map_id
         AND spawns.id = f.creature_entry
      WHERE f.map_id = 643
        AND (f.difficulty_mask & 2) <> 0
        AND f.is_boss = 0
  ) >= cfg.required_forces
  AND
  (
      SELECT COUNT(*)
      FROM `world1`.`item_template` i
      INNER JOIN `world1`.`item_script_names` s
          ON s.Id = i.entry
      WHERE i.entry BETWEEN 1007115 AND 1007133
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
WHERE f.map_id = 643
  AND (f.difficulty_mask & 2) <> 0
GROUP BY f.creature_entry, ct.name, f.forces_value
ORDER BY f.creature_entry;

-- Verification 2: four actual encounters; Ozumat is summoned by the instance.
SELECT
    b.boss_id AS instance_encounter_id,
    b.creature_entry,
    ct.name AS boss_name,
    COUNT(c.guid) AS matching_heroic_database_spawns,
    CASE
        WHEN COUNT(c.guid) = 0 AND b.creature_entry = 44566
        THEN 'OK_SUMMONED_OR_VEHICLE'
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
WHERE b.map_id = 643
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
    WHERE f.map_id = 643
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
WHERE cfg.map_id = 643;


-- =============================================================================
-- 13 | Halls of Origination objectives
-- Source: sql/custom/characters/keystone/keystone_halls_of_origination_objectives.sql
-- =============================================================================

-- ============================================================================
-- PARS-WOW | Halls of Origination Keystone objectives (Map 644)
-- Target: characters; authoritative spawn/template source: world1.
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

USE `characters`;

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


-- =============================================================================
-- 14 | Grim Batol objectives
-- Source: sql/custom/characters/keystone/keystone_grim_batol_objectives.sql
-- =============================================================================

-- ============================================================================
-- PARS-WOW | Grim Batol Keystone objectives (Map 670)
-- Target: characters; authoritative spawn/template source: world1.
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

USE `characters`;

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


-- =============================================================================
-- 15 | Lost City of the Tol'vir objectives
-- Source: sql/custom/characters/keystone/keystone_lost_city_objectives.sql
-- =============================================================================

-- ============================================================================
-- PARS-WOW | Lost City of the Tol'vir Keystone objectives (Map 755)
-- Target: characters; authoritative spawn/template source: world1.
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

USE `characters`;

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


-- =============================================================================
-- 16 | Well of Eternity objectives
-- Source: sql/custom/characters/keystone/keystone_well_of_eternity_objectives.sql
-- =============================================================================

-- ============================================================================
-- PARS-WOW | Well of Eternity Keystone objectives (Map 939)
-- Target: characters; authoritative spawn/template source: world1.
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

USE `characters`;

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


-- =============================================================================
-- 17 | Blackrock Caverns live force correction
-- Source: sql/keystone/characters/010_blackrock_exclude_lava_spout_and_recalculate.sql
-- =============================================================================

-- ============================================================================
-- PARS-WOW | Blackrock Caverns Enemy Forces correction
-- Target: characters; reads the live spawn inventory from world1.
-- MySQL 5.7 / SQLyog.
--
-- Entry 39842 is NPC_LAVA_SPOUT_TRIGGER (invisible encounter effect), not a
-- killable dungeon enemy. Remove any stale force mapping and recalculate the
-- Heroic target as CEIL(80% of the remaining configured live spawn pool).
--
-- This migration does NOT change creature spawns or templates.
-- ============================================================================
USE `characters`;

START TRANSACTION;

-- Idempotent cleanup: safe whether or not an older local DB had this row.
DELETE FROM `keystone_creature_forces`
WHERE `map_id` = 645
  AND `creature_entry` = 39842;

-- Recalculate from actual Heroic spawn rows (spawnMask bit 2), using only
-- configured, non-boss Enemy Forces entries. Each database spawn contributes
-- its configured weight exactly once to the available pool.
UPDATE `keystone_dungeon_config` cfg
INNER JOIN
(
    SELECT
        f.map_id,
        SUM(f.forces_value) AS available_forces
    FROM `keystone_creature_forces` f
    INNER JOIN `world1`.`creature` c
        ON c.map = f.map_id
       AND c.id = f.creature_entry
       AND (c.spawnMask & 2) <> 0
    WHERE f.map_id = 645
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
      AND f.creature_entry <> 39842
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
SET cfg.required_forces = CEIL(pool.available_forces * 0.80)
WHERE cfg.map_id = 645;

COMMIT;

-- Verification 1: the trigger must not be present in the force table.
SELECT
    COUNT(*) AS entry_39842_force_rows,
    CASE WHEN COUNT(*) = 0 THEN 'PASS_EXCLUDED' ELSE 'FAIL_STILL_CONFIGURED' END AS status
FROM `keystone_creature_forces`
WHERE map_id = 645 AND creature_entry = 39842;

-- Verification 2: live Heroic pool and recalculated 80% target.
SELECT
    cfg.map_id,
    COALESCE(pool.available_forces, 0) AS available_heroic_forces,
    cfg.required_forces AS required_forces_80_percent,
    CASE
        WHEN pool.available_forces IS NULL THEN 'NO_CONFIGURED_HEROIC_POOL'
        WHEN cfg.required_forces = CEIL(pool.available_forces * 0.80) THEN 'PASS'
        ELSE 'CHECK_REQUIRED_FORCES'
    END AS calculation_status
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
    WHERE f.map_id = 645
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
      AND f.creature_entry <> 39842
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
WHERE cfg.map_id = 645;

-- Verification 3: force entries that have no matching Heroic DB spawn.
SELECT
    f.creature_entry,
    ct.name,
    f.forces_value,
    COUNT(c.guid) AS matching_heroic_spawns
FROM `keystone_creature_forces` f
LEFT JOIN `world1`.`creature_template` ct
    ON ct.entry = f.creature_entry
LEFT JOIN `world1`.`creature` c
    ON c.map = f.map_id
   AND c.id = f.creature_entry
   AND (c.spawnMask & 2) <> 0
WHERE f.map_id = 645
  AND (f.difficulty_mask & 2) <> 0
  AND f.is_boss = 0
GROUP BY f.creature_entry, ct.name, f.forces_value
HAVING COUNT(c.guid) = 0
ORDER BY f.creature_entry;


-- =============================================================================
-- 18 | Vortex Pinnacle live force correction and activation gate
-- Source: sql/keystone/characters/011_vortex_pinnacle_live_spawn_correction.sql
-- =============================================================================

-- ============================================================================
-- PARS-WOW | The Vortex Pinnacle live-spawn correction (Map 657)
-- Target: characters; reads the live world1 database.
-- MySQL 5.7 / SQLyog compatible. Safe to re-run.
--
-- The uploaded world1 snapshot contains no creature spawn for entry 45572
-- (Howling Gale). The runtime only credits database-spawned creatures, so
-- keeping this objective row makes the readiness gate fail and can never
-- contribute Enemy Forces. Remove it, recalculate the target from the live
-- Heroic spawn pool, then enable only if every objective/item/script gate
-- passes.
-- ============================================================================

USE `characters`;

START TRANSACTION;

DELETE FROM `keystone_creature_forces`
WHERE `map_id` = 657
  AND `creature_entry` = 45572;

-- 80% of the actual spawn-weighted pool, counting each live Heroic spawn once.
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
    WHERE f.map_id = 657
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
SET cfg.required_forces = GREATEST(1, pool.required_forces)
WHERE cfg.map_id = 657;

-- Enable only when the exact three boss slots, every force row, the live
-- force capacity, the dungeon script binding, and all 19 client item bindings
-- are present in the uploaded databases.
UPDATE `keystone_dungeon_config` cfg
SET cfg.enabled = 1
WHERE cfg.map_id = 657
  AND cfg.required_forces > 0
  AND EXISTS
  (
      SELECT 1
      FROM `world1`.`instance_template` it
      WHERE it.map = 657
        AND it.script = 'instance_the_vortex_pinnacle'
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
      WHERE b.map_id = 657
        AND (b.difficulty_mask & 2) <> 0
        AND b.boss_id IN (0, 1, 2)
  ) = 3
  AND
  (
      SELECT COUNT(*)
      FROM `keystone_boss_data` b
      WHERE b.map_id = 657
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
      WHERE f.map_id = 657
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
          WHERE map = 657
            AND (spawnMask & 2) <> 0
          GROUP BY map, id
      ) spawns
          ON spawns.map = f.map_id
         AND spawns.id = f.creature_entry
      WHERE f.map_id = 657
        AND (f.difficulty_mask & 2) <> 0
        AND f.is_boss = 0
  ) >= cfg.required_forces
  AND
  (
      SELECT COUNT(*)
      FROM `world1`.`item_template` i
      INNER JOIN `world1`.`item_script_names` s
          ON s.Id = i.entry
      WHERE i.entry BETWEEN 1007039 AND 1007057
        AND s.ScriptName = 'item_keystone_pilot'
  ) = 19;

COMMIT;

-- Verification 1: the unspawned objective must be gone.
SELECT
    COUNT(*) AS unspawned_howling_gale_force_rows,
    CASE WHEN COUNT(*) = 0 THEN 'PASS' ELSE 'FAIL' END AS status
FROM `keystone_creature_forces`
WHERE map_id = 657 AND creature_entry = 45572;

-- Verification 2: all configured Heroic forces must resolve to a live spawn.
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
WHERE f.map_id = 657
  AND (f.difficulty_mask & 2) <> 0
GROUP BY f.creature_entry, ct.name, f.forces_value
ORDER BY f.creature_entry;

-- Verification 3: final activation state and spawn-weighted force capacity.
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
    WHERE f.map_id = 657
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
WHERE cfg.map_id = 657;


-- =============================================================================
-- 19 | Blackrock Caverns and Stonecore conditional activation gate
-- Source: sql/keystone/characters/006_enable_pilot_after_audit.sql
-- =============================================================================

-- Enable the Keystone pilot only when live World DB and Character DB gates pass.
-- Run AFTER world/005_pilot_readiness_audit.sql and review its result sets.
-- This migration is idempotent. It never enables only one difficulty of a map.
-- MySQL 5.7 compatible; requires access to both world and characters schemas.

USE `characters`;

UPDATE keystone_dungeon_config cfg
INNER JOIN
(
    SELECT
        map_id,
        MIN(available_forces) AS min_available_forces,
        COUNT(*) AS difficulty_count,
        SUM(missing_template_count) AS missing_template_count,
        SUM(missing_spawn_count) AS missing_spawn_count
    FROM
    (
        SELECT
            f.map_id,
            d.diff_mask,
            SUM(CASE WHEN c.guid IS NULL THEN 0 ELSE f.forces_value END) AS available_forces,
            COUNT(DISTINCT CASE WHEN ct.entry IS NULL THEN f.creature_entry ELSE NULL END) AS missing_template_count,
            COUNT(DISTINCT CASE WHEN c.guid IS NULL THEN f.creature_entry ELSE NULL END) AS missing_spawn_count
        FROM keystone_creature_forces f
        INNER JOIN
        (
            SELECT 1 AS diff_mask
            UNION ALL SELECT 2
        ) d ON (f.difficulty_mask & d.diff_mask) <> 0
        LEFT JOIN world1.creature c
            ON c.map = f.map_id
            AND c.id = f.creature_entry
            AND (c.spawnMask & d.diff_mask) <> 0
        LEFT JOIN world1.creature_template ct
            ON ct.entry = f.creature_entry
        WHERE f.map_id IN (645, 725)
        GROUP BY f.map_id, d.diff_mask
    ) force_totals
    GROUP BY map_id
) readiness
    ON readiness.map_id = cfg.map_id
SET cfg.enabled = 1
WHERE cfg.map_id IN (645, 725)
  AND readiness.difficulty_count = 2
  AND readiness.min_available_forces >= cfg.required_forces
  AND readiness.missing_template_count = 0
  AND readiness.missing_spawn_count = 0
  AND EXISTS
  (
      SELECT 1 FROM world1.item_template i
      INNER JOIN world1.item_script_names s ON s.Id = i.entry
      WHERE i.entry = 1007000
        AND i.bonding = 1
        AND (COALESCE(i.spellid_1, 0) <> 0 OR COALESCE(i.spellid_2, 0) <> 0
          OR COALESCE(i.spellid_3, 0) <> 0 OR COALESCE(i.spellid_4, 0) <> 0
          OR COALESCE(i.spellid_5, 0) <> 0)
        AND s.ScriptName = 'item_keystone_pilot'
  )
  AND EXISTS
  (
      SELECT 1 FROM world1.creature_template
      WHERE entry = 900001
        AND ScriptName = 'npc_keystone_steward'
        AND (npcflag & 1) <> 0
  )
  AND NOT EXISTS
  (
      SELECT 1
      FROM keystone_boss_data b
      LEFT JOIN world1.creature_template ct ON ct.entry = b.creature_entry
      WHERE b.map_id = cfg.map_id
        AND ct.entry IS NULL
  );

-- Read back the final gate result. enabled=1 is required before in-game testing.
SELECT map_id, enabled, required_forces, time_limit_seconds
FROM keystone_dungeon_config
WHERE map_id IN (645, 725)
ORDER BY map_id;


-- =============================================================================
-- END OF CHARACTER MIGRATIONS
-- Review conditional activation gate result sets. Maps still disabled must
-- remain disabled until their world1 prerequisites and objective coverage pass.
-- =============================================================================
