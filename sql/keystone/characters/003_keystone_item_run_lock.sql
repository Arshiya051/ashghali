-- Idempotent upgrade for installations missing item/run reservation fields.
-- Run against characters1. Fresh installs from 001_keystone_schema.sql may skip it.
USE `characters1`;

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
