-- ============================================================================
-- PARS-WOW | Cataclysm Keystone Dungeon Loot Items - +2
-- Target: world1 | MySQL 5.7.40 | SQLyog compatible
--
-- Source: latest cata_heroic_item_source_index and
--         cata_heroic_item_template_backup snapshot.
-- Dungeon scope: all supplied dungeons that have source loot data, excluding
-- maps 568 (Zul'Aman), 755 (Lost City of the Tol'vir), and 859 (Zul'Gurub).
--
-- This script:
--   * Creates one NEW item per (dungeon map, original item) pair.
--   * Starts generated entries at 1008000.
--   * Preserves all original item fields except entry, name, stat_value1..10.
--   * Scales active stat slots by 2% using ROUND(value * 1.02).
--   * Keeps original item_template rows unchanged.
--   * Creates keystone_dungeon_item_catalog for later reward-cache integration.
--   * Is safe to run again: existing mappings/items are reused, not duplicated.
--
-- IMPORTANT:
--   * Does NOT modify creature_loot_template or any live dungeon loot table.
--     Reward-cache selection will use keystone_dungeon_item_catalog in the
--     next integration step, ensuring each map receives its own item pool.
--   * The supplied item_template schema has stat_value1..10 as the DB-editable
--     numeric stat slots. ItemLevel, RequiredLevel, weapon delay, spells,
--     sockets, durability, appearance/displayid and all other fields remain
--     unchanged. Values sourced from client DBC/DB2 cannot be changed here.
--   * If any unrelated item_template entry already occupies 1008000 or higher,
--     new allocation is blocked to prevent overwriting another custom item.
-- ============================================================================
USE `world1`;

SET @kw_latest_source := (
    SELECT MAX(`captured_at`)
    FROM `cata_heroic_item_source_index`
);

SET @kw_latest_items := (
    SELECT MAX(`captured_at`)
    FROM `cata_heroic_item_template_backup`
);

-- Persistent mapping: one generated item for each dungeon/original item/level.
CREATE TABLE IF NOT EXISTS `keystone_dungeon_item_catalog`
(
    `map_id` SMALLINT UNSIGNED NOT NULL,
    `dungeon_name` VARCHAR(80) NOT NULL,
    `keystone_level` TINYINT UNSIGNED NOT NULL,
    `original_entry` MEDIUMINT UNSIGNED NOT NULL,
    `new_entry` MEDIUMINT UNSIGNED NOT NULL AUTO_INCREMENT,
    `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (`map_id`, `keystone_level`, `original_entry`),
    UNIQUE KEY `uq_keystone_dungeon_item_new_entry` (`new_entry`),
    KEY `idx_keystone_dungeon_item_lookup` (`map_id`, `keystone_level`)
) ENGINE=InnoDB AUTO_INCREMENT=1008000 DEFAULT CHARSET=utf8;

-- Build the latest source item list, restricted to the 11 maps present in the
-- uploaded backup and excluding the three maps the owner asked us to skip.
DROP TEMPORARY TABLE IF EXISTS `tmp_kw_dungeon_items_plus2`;

CREATE TEMPORARY TABLE `tmp_kw_dungeon_items_plus2`
(
    `map_id` SMALLINT UNSIGNED NOT NULL,
    `dungeon_name` VARCHAR(80) NOT NULL,
    `original_entry` MEDIUMINT UNSIGNED NOT NULL,
    PRIMARY KEY (`map_id`, `original_entry`)
) ENGINE=InnoDB;

INSERT IGNORE INTO `tmp_kw_dungeon_items_plus2`
    (`map_id`, `dungeon_name`, `original_entry`)
SELECT DISTINCT
    s.`map_id`,
    s.`dungeon_name`,
    s.`item_entry`
FROM `cata_heroic_item_source_index` s
INNER JOIN `cata_heroic_item_template_backup` b
    ON b.`entry` = s.`item_entry`
   AND b.`captured_at` = @kw_latest_items
WHERE s.`captured_at` = @kw_latest_source
  AND s.`map_id` IN (33, 36, 643, 644, 645, 657, 670, 725, 938, 939, 940)
  AND s.`item_entry` > 0;

-- Collision guard. Entries already owned by this catalog are allowed;
-- unrelated entries at/above the requested starting range block new allocation.
SET @kw_unowned_entry_conflicts := (
    SELECT COUNT(*)
    FROM `item_template` i
    LEFT JOIN `keystone_dungeon_item_catalog` c
        ON c.`new_entry` = i.`entry`
    WHERE i.`entry` >= 1008000
      AND c.`new_entry` IS NULL
);

-- Add only missing (map, original item, +2) mappings.
-- The explicit NOT EXISTS avoids consuming AUTO_INCREMENT values on reruns.
INSERT INTO `keystone_dungeon_item_catalog`
    (`map_id`, `dungeon_name`, `keystone_level`, `original_entry`)
SELECT
    t.`map_id`,
    t.`dungeon_name`,
    2,
    t.`original_entry`
FROM `tmp_kw_dungeon_items_plus2` t
WHERE @kw_unowned_entry_conflicts = 0
  AND NOT EXISTS
  (
      SELECT 1
      FROM `keystone_dungeon_item_catalog` old
      WHERE old.`map_id` = t.`map_id`
        AND old.`keystone_level` = 2
        AND old.`original_entry` = t.`original_entry`
  )
ORDER BY t.`map_id`, t.`original_entry`;

-- Generate a schema-driven INSERT so every source item_template field is
-- copied exactly without relying on a hand-maintained column list.
-- Only entry, name and the ten active stat_value fields are transformed.
SET SESSION group_concat_max_len = 1048576;

SELECT GROUP_CONCAT(
           CONCAT('`', COLUMN_NAME, '`')
           ORDER BY ORDINAL_POSITION SEPARATOR ','
       )
INTO @kw_item_columns
FROM INFORMATION_SCHEMA.COLUMNS
WHERE TABLE_SCHEMA = DATABASE()
  AND TABLE_NAME = 'item_template';

SELECT GROUP_CONCAT(
           CASE
               WHEN COLUMN_NAME = 'entry'
                   THEN 'm.`new_entry`'
               WHEN COLUMN_NAME = 'name'
                   THEN 'CONCAT(LEFT(b.`name`, 255 - CHAR_LENGTH(\' [Keystone +2 (Pars-WoW)]\')), \' [Keystone +2 (Pars-WoW)]\')'
               WHEN COLUMN_NAME = 'stat_value1'
                   THEN 'IF(b.`stat_type1` <> 0 AND b.`stat_value1` <> 0, ROUND(b.`stat_value1` * 1.02), b.`stat_value1`)'
               WHEN COLUMN_NAME = 'stat_value2'
                   THEN 'IF(b.`stat_type2` <> 0 AND b.`stat_value2` <> 0, ROUND(b.`stat_value2` * 1.02), b.`stat_value2`)'
               WHEN COLUMN_NAME = 'stat_value3'
                   THEN 'IF(b.`stat_type3` <> 0 AND b.`stat_value3` <> 0, ROUND(b.`stat_value3` * 1.02), b.`stat_value3`)'
               WHEN COLUMN_NAME = 'stat_value4'
                   THEN 'IF(b.`stat_type4` <> 0 AND b.`stat_value4` <> 0, ROUND(b.`stat_value4` * 1.02), b.`stat_value4`)'
               WHEN COLUMN_NAME = 'stat_value5'
                   THEN 'IF(b.`stat_type5` <> 0 AND b.`stat_value5` <> 0, ROUND(b.`stat_value5` * 1.02), b.`stat_value5`)'
               WHEN COLUMN_NAME = 'stat_value6'
                   THEN 'IF(b.`stat_type6` <> 0 AND b.`stat_value6` <> 0, ROUND(b.`stat_value6` * 1.02), b.`stat_value6`)'
               WHEN COLUMN_NAME = 'stat_value7'
                   THEN 'IF(b.`stat_type7` <> 0 AND b.`stat_value7` <> 0, ROUND(b.`stat_value7` * 1.02), b.`stat_value7`)'
               WHEN COLUMN_NAME = 'stat_value8'
                   THEN 'IF(b.`stat_type8` <> 0 AND b.`stat_value8` <> 0, ROUND(b.`stat_value8` * 1.02), b.`stat_value8`)'
               WHEN COLUMN_NAME = 'stat_value9'
                   THEN 'IF(b.`stat_type9` <> 0 AND b.`stat_value9` <> 0, ROUND(b.`stat_value9` * 1.02), b.`stat_value9`)'
               WHEN COLUMN_NAME = 'stat_value10'
                   THEN 'IF(b.`stat_type10` <> 0 AND b.`stat_value10` <> 0, ROUND(b.`stat_value10` * 1.02), b.`stat_value10`)'
               ELSE CONCAT('b.`', COLUMN_NAME, '`')
           END
           ORDER BY ORDINAL_POSITION SEPARATOR ','
       )
INTO @kw_item_selects
FROM INFORMATION_SCHEMA.COLUMNS
WHERE TABLE_SCHEMA = DATABASE()
  AND TABLE_NAME = 'item_template';

-- If the supplied snapshot has no rows, or unrelated IDs collide, this
-- statement inserts zero rows rather than risking incorrect item replacement.
SET @kw_clone_sql := CONCAT(
    'INSERT INTO `item_template` (', @kw_item_columns, ') ',
    'SELECT ', @kw_item_selects, ' ',
    'FROM `keystone_dungeon_item_catalog` m ',
    'INNER JOIN `cata_heroic_item_template_backup` b ',
    'ON b.`entry` = m.`original_entry` ',
    'AND b.`captured_at` = ', QUOTE(@kw_latest_items), ' ',
    'LEFT JOIN `item_template` existing ',
    'ON existing.`entry` = m.`new_entry` ',
    'WHERE m.`keystone_level` = 2 ',
    'AND existing.`entry` IS NULL ',
    'AND ', IF(@kw_unowned_entry_conflicts = 0, '1=1', '1=0')
);

PREPARE kw_clone_stmt FROM @kw_clone_sql;
EXECUTE kw_clone_stmt;
DEALLOCATE PREPARE kw_clone_stmt;

-- ============================================================================
-- VERIFICATION
-- ============================================================================

SELECT
    @kw_latest_source AS source_snapshot_captured_at,
    @kw_latest_items AS item_template_snapshot_captured_at,
    @kw_unowned_entry_conflicts AS unrelated_entry_conflicts,
    (SELECT COUNT(*) FROM `tmp_kw_dungeon_items_plus2`) AS valid_dungeon_item_pairs,
    (SELECT COUNT(*)
       FROM `keystone_dungeon_item_catalog`
      WHERE `keystone_level` = 2) AS catalog_plus2_rows,
    (SELECT COUNT(*)
       FROM `keystone_dungeon_item_catalog` c
       INNER JOIN `item_template` i ON i.`entry` = c.`new_entry`
      WHERE c.`keystone_level` = 2) AS created_plus2_items;

SELECT
    c.`map_id`,
    c.`dungeon_name`,
    COUNT(*) AS catalog_items,
    MIN(c.`new_entry`) AS first_new_entry,
    MAX(c.`new_entry`) AS last_new_entry,
    SUM(i.`entry` IS NOT NULL) AS item_rows_created
FROM `keystone_dungeon_item_catalog` c
LEFT JOIN `item_template` i ON i.`entry` = c.`new_entry`
WHERE c.`keystone_level` = 2
GROUP BY c.`map_id`, c.`dungeon_name`
ORDER BY c.`map_id`;

-- Any rows returned here indicate a catalog mapping whose generated item
-- could not be created from the uploaded item_template snapshot.
SELECT
    c.`map_id`, c.`dungeon_name`, c.`original_entry`, c.`new_entry`
FROM `keystone_dungeon_item_catalog` c
LEFT JOIN `item_template` i ON i.`entry` = c.`new_entry`
WHERE c.`keystone_level` = 2
  AND i.`entry` IS NULL
ORDER BY c.`map_id`, c.`original_entry`;

-- Preview examples: original and generated item names/stat values.
SELECT
    c.`map_id`,
    c.`dungeon_name`,
    c.`original_entry`,
    original_item.`name` AS original_name,
    c.`new_entry`,
    generated_item.`name` AS keystone_name,
    original_item.`stat_value1` AS original_stat1,
    generated_item.`stat_value1` AS keystone_stat1,
    original_item.`stat_value2` AS original_stat2,
    generated_item.`stat_value2` AS keystone_stat2
FROM `keystone_dungeon_item_catalog` c
INNER JOIN `item_template` generated_item
    ON generated_item.`entry` = c.`new_entry`
INNER JOIN `cata_heroic_item_template_backup` original_item
    ON original_item.`entry` = c.`original_entry`
   AND original_item.`captured_at` = @kw_latest_items
WHERE c.`keystone_level` = 2
ORDER BY c.`map_id`, c.`original_entry`
LIMIT 50;

-- END. No original item or existing dungeon loot table has been modified.
