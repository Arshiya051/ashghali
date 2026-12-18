-- Upgrade an installation that already applied the earlier Keystone schema.
-- Run exactly once against the CHARACTER database after a backup.
-- Fresh installs using the current 001_keystone_schema.sql must skip this file.

ALTER TABLE `character_keystone`
  ADD COLUMN `active_run_id` BIGINT UNSIGNED NULL DEFAULT NULL AFTER `is_depleted`,
  ADD KEY `idx_character_keystone_active_run` (`active_run_id`);

ALTER TABLE `keystone_runs`
  ADD COLUMN `key_owner_guid` INT UNSIGNED NOT NULL DEFAULT 0 AFTER `keystone_level`,
  ADD COLUMN `key_item_guid` INT UNSIGNED NOT NULL DEFAULT 0 AFTER `key_owner_guid`,
  ADD KEY `idx_keystone_run_key` (`key_owner_guid`, `key_item_guid`, `state`);

ALTER TABLE `keystone_dungeon_config`
  ADD COLUMN `two_upgrade_remaining_percent` TINYINT UNSIGNED NOT NULL DEFAULT 40 AFTER `max_keystone_level`,
  ADD COLUMN `three_upgrade_remaining_percent` TINYINT UNSIGNED NOT NULL DEFAULT 60 AFTER `two_upgrade_remaining_percent`;
