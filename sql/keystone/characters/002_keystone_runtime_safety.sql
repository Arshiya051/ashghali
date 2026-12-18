-- Idempotent upgrade for legacy Keystone schemas.
-- Run against characters1. Fresh installs from 001_keystone_schema.sql may skip it.
-- MySQL 5.7 compatible; each DDL operation is guarded by information_schema.
USE `characters1`;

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
PREPARE stmt FROM @ddl; EXECUTE stmt; DEALLOCLOCATE PREPARE stmt;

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
