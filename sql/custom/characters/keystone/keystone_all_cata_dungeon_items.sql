-- ============================================================================
-- Pars-WoW Keystone: expand the physical item catalogue to all 14 Cataclysm
-- 4.3.4 five-player dungeons, levels +2 through +20.
--
-- Run against world1. MySQL 5.7 compatible.
-- Safe/idempotent for item creation: INSERT IGNORE preserves existing rows.
-- Existing pilot IDs are preserved:
--   1007001-1007019 Blackrock Caverns
--   1007020-1007038 The Stonecore
--   1007039-1007057 The Vortex Pinnacle
--
-- New dungeon config rows are inserted DISABLED. They must remain disabled
-- until their boss and Enemy Forces objective data has passed the live-spawn
-- audit. This script does not invent objective rows or enable unverified maps.
-- ============================================================================

USE `world1`;

SET @old_group_concat_max_len := @@SESSION.group_concat_max_len;
SET SESSION group_concat_max_len = 65535;

DROP TEMPORARY TABLE IF EXISTS tmp_keystone_catalog_maps;
CREATE TEMPORARY TABLE tmp_keystone_catalog_maps
(
    map_id SMALLINT UNSIGNED NOT NULL PRIMARY KEY,
    dungeon_name VARCHAR(80) NOT NULL,
    item_offset INT UNSIGNED NOT NULL
) ENGINE=MEMORY;

INSERT INTO tmp_keystone_catalog_maps VALUES
 (645, 'Blackrock Caverns', 0),
 (725, 'The Stonecore', 19),
 (657, 'The Vortex Pinnacle', 38),
 (33, 'Shadowfang Keep', 57),
 (36, 'The Deadmines', 76),
 (568, 'Zul\'Aman', 95),
 (643, 'Throne of the Tides', 114),
 (644, 'Halls of Origination', 133),
 (670, 'Grim Batol', 152),
 (755, 'Lost City of the Tol\'vir', 171),
 (859, 'Zul\'Gurub', 190),
 (938, 'End Time', 209),
 (939, 'Well of Eternity', 228),
 (940, 'Hour of Twilight', 247);

DROP TEMPORARY TABLE IF EXISTS tmp_keystone_catalog_levels;
CREATE TEMPORARY TABLE tmp_keystone_catalog_levels
(
    keystone_level TINYINT UNSIGNED NOT NULL PRIMARY KEY
) ENGINE=MEMORY;

INSERT INTO tmp_keystone_catalog_levels VALUES
 (2),(3),(4),(5),(6),(7),(8),(9),(10),(11),
 (12),(13),(14),(15),(16),(17),(18),(19),(20);

DROP TEMPORARY TABLE IF EXISTS tmp_keystone_catalog_items;
CREATE TEMPORARY TABLE tmp_keystone_catalog_items
(
    item_entry INT UNSIGNED NOT NULL PRIMARY KEY,
    map_id SMALLINT UNSIGNED NOT NULL,
    dungeon_name VARCHAR(80) NOT NULL,
    keystone_level TINYINT UNSIGNED NOT NULL
) ENGINE=MEMORY;

INSERT INTO tmp_keystone_catalog_items
    (item_entry, map_id, dungeon_name, keystone_level)
SELECT
    1007001 + m.item_offset + (l.keystone_level - 2),
    m.map_id, m.dungeon_name, l.keystone_level
FROM tmp_keystone_catalog_maps m
CROSS JOIN tmp_keystone_catalog_levels l;

-- Never overwrite an unrelated custom item if its entry happens to
-- collide with the reserved Keystone range. Only missing rows are cloned;
-- existing rows are updated/rebound only when already bound to our script.
DROP TEMPORARY TABLE IF EXISTS tmp_keystone_catalog_new_items;
CREATE TEMPORARY TABLE tmp_keystone_catalog_new_items
ENGINE=MEMORY
AS
SELECT keys.*
FROM tmp_keystone_catalog_items keys
LEFT JOIN item_template existing ON existing.entry = keys.item_entry
WHERE existing.entry IS NULL;

DROP TEMPORARY TABLE IF EXISTS tmp_keystone_catalog_conflicts;
CREATE TEMPORARY TABLE tmp_keystone_catalog_conflicts
ENGINE=MEMORY
AS
SELECT keys.item_entry, keys.map_id, keys.dungeon_name, keys.keystone_level,
       existing.name AS existing_item_name,
       scripts.ScriptName AS existing_script_name
FROM tmp_keystone_catalog_items keys
INNER JOIN item_template existing ON existing.entry = keys.item_entry
LEFT JOIN item_script_names scripts ON scripts.Id = keys.item_entry
WHERE COALESCE(scripts.ScriptName, '') <> 'item_keystone_pilot';

-- Clone the complete legacy item template without hard-coding the many
-- version-specific item_template columns. Only missing IDs are inserted.
SELECT
    GROUP_CONCAT(CONCAT('`', COLUMN_NAME, '`')
                 ORDER BY ORDINAL_POSITION SEPARATOR ','),
    GROUP_CONCAT(CONCAT('base.`', COLUMN_NAME, '`')
                 ORDER BY ORDINAL_POSITION SEPARATOR ',')
INTO @item_insert_columns, @item_select_columns
FROM INFORMATION_SCHEMA.COLUMNS
WHERE TABLE_SCHEMA = DATABASE()
  AND TABLE_NAME = 'item_template'
  AND COLUMN_NAME <> 'entry';

SET @clone_sql = CONCAT(
    'INSERT IGNORE INTO item_template (`entry`,', @item_insert_columns, ') ',
    'SELECT keys.item_entry,', @item_select_columns, ' ',
    'FROM item_template base ',
    'CROSS JOIN tmp_keystone_catalog_new_items keys ',
    'WHERE base.entry = 1007000'
);

PREPARE keystone_clone_stmt FROM @clone_sql;
EXECUTE keystone_clone_stmt;
DEALLOCATE PREPARE keystone_clone_stmt;

-- Give every key a distinct, readable name while retaining the legacy
-- item's model, icon, use spell, quality, and other client-facing properties.
UPDATE item_template item
INNER JOIN tmp_keystone_catalog_items keys
    ON keys.item_entry = item.entry
LEFT JOIN tmp_keystone_catalog_conflicts conflicts
    ON conflicts.item_entry = keys.item_entry
SET item.name = CONCAT('Keystone: ', keys.dungeon_name, ' +', keys.keystone_level),
    item.description = CONCAT('Cataclysm Keystone for ', keys.dungeon_name,
                              '. Level +', keys.keystone_level, '.')
WHERE conflicts.item_entry IS NULL;

-- Bind only newly created items and rows already recognized as Keystone keys.
-- Existing unrelated custom items are reported below and left untouched.
INSERT INTO item_script_names (Id, ScriptName)
SELECT keys.item_entry, 'item_keystone_pilot'
FROM tmp_keystone_catalog_items keys
LEFT JOIN tmp_keystone_catalog_conflicts conflicts
    ON conflicts.item_entry = keys.item_entry
WHERE conflicts.item_entry IS NULL
ON DUPLICATE KEY UPDATE ScriptName = VALUES(ScriptName);

-- Add missing configuration rows only. Existing pilot settings and any
-- previously configured values are preserved. New maps stay disabled until
-- objective data is audited and seeded.
INSERT IGNORE INTO `characters1`.`keystone_dungeon_config`
(
    map_id, enabled, time_limit_seconds, required_forces,
    health_damage_multiplier_per_level, min_keystone_level, max_keystone_level,
    two_upgrade_remaining_percent, three_upgrade_remaining_percent
)
VALUES
 (33, 0, 1800, 1, 1.08, 2, 20, 40, 60),
 (36, 0, 1800, 1, 1.08, 2, 20, 40, 60),
 (568, 0, 1800, 1, 1.08, 2, 20, 40, 60),
 (643, 0, 1800, 1, 1.08, 2, 20, 40, 60),
 (644, 0, 1800, 1, 1.08, 2, 20, 40, 60),
 (670, 0, 1800, 1, 1.08, 2, 20, 40, 60),
 (755, 0, 1800, 1, 1.08, 2, 20, 40, 60),
 (859, 0, 1800, 1, 1.08, 2, 20, 40, 60),
 (938, 0, 1800, 1, 1.08, 2, 20, 40, 60),
 (939, 0, 1800, 1, 1.08, 2, 20, 40, 60),
 (940, 0, 1800, 1, 1.08, 2, 20, 40, 60);

SELECT
    COUNT(*) AS expected_catalogue_items,
    MIN(item_entry) AS first_item_entry,
    MAX(item_entry) AS last_item_entry
FROM tmp_keystone_catalog_items;

SELECT COUNT(*) AS newly_created_item_rows
FROM tmp_keystone_catalog_new_items;

SELECT *
FROM tmp_keystone_catalog_conflicts
ORDER BY item_entry;

SELECT
    keys.map_id,
    keys.dungeon_name,
    COUNT(item.entry) AS created_or_existing_items,
    MIN(keys.item_entry) AS first_item_entry,
    MAX(keys.item_entry) AS last_item_entry
FROM tmp_keystone_catalog_items keys
LEFT JOIN item_template item ON item.entry = keys.item_entry
GROUP BY keys.map_id, keys.dungeon_name
ORDER BY keys.map_id;

SET SESSION group_concat_max_len = @old_group_concat_max_len;
