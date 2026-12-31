-- Pars-WoW Keystone Steward: daily reroll pricing and one-level downgrade support.
-- Target: characters1 | MySQL 5.7.40 | Safe to re-run.
-- First random dungeon change per calendar day is free.
-- Second costs 1,000g; third costs 5,000g; fourth and later cost 10,000g.

USE `characters1`;

CREATE TABLE IF NOT EXISTS `character_keystone_daily_actions` (
  `guid` INT UNSIGNED NOT NULL,
  `last_reroll_date` DATE NULL DEFAULT NULL,
  `rerolls_today` INT UNSIGNED NOT NULL DEFAULT 0,
  PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

SET @ddl = IF(
  NOT EXISTS(
    SELECT 1 FROM information_schema.columns
    WHERE table_schema = DATABASE()
      AND table_name = 'character_keystone_daily_actions'
      AND column_name = 'rerolls_today'
  ),
  'ALTER TABLE character_keystone_daily_actions ADD COLUMN rerolls_today INT UNSIGNED NOT NULL DEFAULT 0 AFTER last_reroll_date',
  'SELECT ''rerolls_today already exists'' AS migration_note'
);
PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;

-- Normalize stale counters from earlier dates without charging players.
UPDATE character_keystone_daily_actions
SET rerolls_today = 0
WHERE last_reroll_date IS NULL OR last_reroll_date <> CURDATE();

-- Verification: this table should now expose today's counter per character.
SELECT guid, last_reroll_date, rerolls_today
FROM character_keystone_daily_actions
ORDER BY guid
LIMIT 50;

-- Expected price by rerolls_today BEFORE the next change:
-- 0 -> 0g, 1 -> 1,000g, 2 -> 5,000g, 3+ -> 10,000g.
