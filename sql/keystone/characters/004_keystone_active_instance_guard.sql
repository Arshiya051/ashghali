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
