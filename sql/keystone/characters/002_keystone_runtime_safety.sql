-- Upgrade an installation created with the original 001_keystone_schema.sql.
-- Run exactly once against the CHARACTER database after a backup.
-- Fresh installs should use the corrected 001 migration and skip this file.

ALTER TABLE `keystone_runs`
  DROP INDEX `uq_keystone_instance`,
  ADD KEY `idx_keystone_instance` (`map_id`, `instance_id`),
  ADD COLUMN `reward_claimed` TINYINT(1) NOT NULL DEFAULT 0 AFTER `result_level`;

ALTER TABLE `keystone_boss_data`
  DROP INDEX `uq_keystone_boss_entry`,
  DROP PRIMARY KEY,
  ADD COLUMN `difficulty_mask` TINYINT UNSIGNED NOT NULL DEFAULT 1 AFTER `map_id`,
  ADD PRIMARY KEY (`map_id`, `difficulty_mask`, `boss_id`),
  ADD UNIQUE KEY `uq_keystone_boss_entry` (`map_id`, `difficulty_mask`, `creature_entry`);

ALTER TABLE `keystone_creature_forces`
  DROP PRIMARY KEY,
  ADD COLUMN `difficulty_mask` TINYINT UNSIGNED NOT NULL DEFAULT 1 AFTER `map_id`,
  ADD PRIMARY KEY (`map_id`, `difficulty_mask`, `creature_entry`);
