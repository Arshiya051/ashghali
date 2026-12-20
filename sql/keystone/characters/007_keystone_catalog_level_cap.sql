-- Restrict the active pilot to the supported physical Keystone catalogue (+2..+20).
-- Target database: characters1. Safe to re-run.

USE `characters1`;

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
