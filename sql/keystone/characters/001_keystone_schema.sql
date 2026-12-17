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

-- Deliberately no guessed creature entries or active dungeon rows are inserted.
-- Populate dungeon/boss/forces configuration only after validating your World DB.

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
