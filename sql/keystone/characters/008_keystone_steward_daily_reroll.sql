-- Pars-WoW Keystone Steward: once-per-day random dungeon change.
-- Target database: characters1. Safe to re-run.
USE `characters1`;

CREATE TABLE IF NOT EXISTS `character_keystone_daily_actions` (
  `guid` INT UNSIGNED NOT NULL,
  `last_reroll_date` DATE NULL DEFAULT NULL,
  PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

SELECT `guid`, `last_reroll_date`
FROM `character_keystone_daily_actions`
ORDER BY `guid`
LIMIT 20;
