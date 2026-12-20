-- Restrict the active pilot to the supported physical Keystone catalogue (+2..+20).
-- Target database: characters1. Safe to re-run.

USE `characters1`;

UPDATE `keystone_dungeon_config`
SET `max_keystone_level` = 20
WHERE `map_id` IN (645, 725);

SELECT `map_id`, `enabled`, `min_keystone_level`, `max_keystone_level`
FROM `keystone_dungeon_config`
WHERE `map_id` IN (645, 725)
ORDER BY `map_id`;
