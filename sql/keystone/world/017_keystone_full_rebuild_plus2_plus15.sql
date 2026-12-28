-- ============================================================================
-- PARS-WOW | FULL KEYSTONE REBUILD (+2 through +15)
-- Cataclysm 4.3.4 | MySQL 5.7.40 | Target: world1
--
-- Rebuilds the reward path for the 11 currently supported reward dungeons:
--   * Keeps the existing 307-item +2 source catalogue as the authoritative
--     map_id/original_entry/item_entry mapping.
--   * Validates all +2..+10 gear before replacing any persistent Keystone data.
--   * Recreates +11..+15 from +10 templates with stable entry arithmetic.
--   * Rebuilds reward mappings, all 154 chest pools, reference loot and the
--     14 tier vendors (61001..61014).
--   * Fixes the root cause of empty chests: mincountOrRef is signed MEDIUMINT
--     (-8388608..8388607); old reference IDs 16001000+ overflowed.
--     New reference IDs 8300000..8300307 safely fit.
--
-- IMPORTANT:
--   1. Stop worldserver and back up world1 and characters1.
--   2. Run this ONE file while connected to world1.
--   3. Do not delete item_template rows: players may already own them.
--      Existing tier items are updated in place; only Keystone mappings,
--      reward pools and vendor inventories are replaced.
--   4. Normal Heroic boss loot tables are never modified.
--   5. Reward maps match KeystoneGetRewardLootTemplateId():
--      33,36,568,643,644,645,657,670,725,755,939.
--      Zul'Gurub (859), End Time (938), Hour of Twilight (940) are excluded
--      from this 11-dungeon reward catalogue.
--
-- Expected: 307 mapped items per tier, 11 dungeons per tier, 154 pools,
--           308 reference templates, 14 vendors x 307 items.
-- ============================================================================
USE world1;
SET NAMES utf8;
SET SESSION group_concat_max_len = 1048576;

-- Ensure mapping tables exist (same schema used by migrations 010/011/016).
CREATE TABLE IF NOT EXISTS keystone_dungeon_reward_item (
    map_id SMALLINT UNSIGNED NOT NULL,
    dungeon_name VARCHAR(80) NOT NULL,
    keystone_level TINYINT UNSIGNED NOT NULL,
    original_entry MEDIUMINT UNSIGNED NOT NULL,
    item_entry MEDIUMINT UNSIGNED NOT NULL,
    loot_template_id MEDIUMINT UNSIGNED NOT NULL,
    PRIMARY KEY (map_id, keystone_level, original_entry),
    UNIQUE KEY uq_keystone_reward_item_entry (item_entry),
    KEY idx_keystone_reward_pool (map_id, keystone_level)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;

CREATE TABLE IF NOT EXISTS keystone_dungeon_reward_loot_map (
    map_id SMALLINT UNSIGNED NOT NULL,
    dungeon_name VARCHAR(80) NOT NULL,
    keystone_level TINYINT UNSIGNED NOT NULL,
    loot_template_id MEDIUMINT UNSIGNED NOT NULL,
    PRIMARY KEY (map_id, keystone_level),
    UNIQUE KEY uq_keystone_reward_loot_template (loot_template_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;

-- Build the authoritative source map and tier definitions.
DROP TEMPORARY TABLE IF EXISTS tmp_keystone_rebuild_maps;
CREATE TEMPORARY TABLE tmp_keystone_rebuild_maps (
    map_id SMALLINT UNSIGNED NOT NULL PRIMARY KEY,
    dungeon_name VARCHAR(80) NOT NULL,
    dungeon_index TINYINT UNSIGNED NOT NULL
) ENGINE=MEMORY;

INSERT INTO tmp_keystone_rebuild_maps VALUES
(33,  'Shadowfang Keep',          0),
(36,  'The Deadmines',             1),
(568, 'Zul''Aman',                 2),
(643, 'Throne of the Tides',       3),
(644, 'Halls of Origination',      4),
(645, 'Blackrock Caverns',         5),
(657, 'The Vortex Pinnacle',       6),
(670, 'Grim Batol',                7),
(725, 'The Stonecore',             8),
(755, 'Lost City of the Tol''vir', 9),
(939, 'Well of Eternity',         10);

DROP TEMPORARY TABLE IF EXISTS tmp_keystone_rebuild_levels;
CREATE TEMPORARY TABLE tmp_keystone_rebuild_levels (
    keystone_level TINYINT UNSIGNED NOT NULL PRIMARY KEY,
    expected_item_level SMALLINT UNSIGNED NULL,
    stat_multiplier DECIMAL(5,2) NULL,
    vendor_entry MEDIUMINT UNSIGNED NOT NULL
) ENGINE=MEMORY;

INSERT INTO tmp_keystone_rebuild_levels VALUES
(2,  NULL,  NULL, 61001),
(3,  NULL,  NULL, 61002),
(4,  NULL,  NULL, 61003),
(5,  NULL,  NULL, 61004),
(6,  368,   NULL, 61005),
(7,  373,   NULL, 61006),
(8,  375,   NULL, 61007),
(9,  377,   NULL, 61008),
(10, 380,   NULL, 61009),
(11, 383, 1.15, 61010),
(12, 386, 1.17, 61011),
(13, 389, 1.19, 61012),
(14, 392, 1.21, 61013),
(15, 395, 1.23, 61014);

-- Snapshot +2 mappings before any persistent mapping rows are changed.
DROP TEMPORARY TABLE IF EXISTS tmp_keystone_rebuild_base_items;
CREATE TEMPORARY TABLE tmp_keystone_rebuild_base_items
ENGINE=InnoDB
AS
SELECT map_id, dungeon_name, original_entry, item_entry
FROM keystone_dungeon_reward_item
WHERE keystone_level = 2;

-- Preflight: any failed prerequisite stops before old Keystone rows are removed.
DROP PROCEDURE IF EXISTS keystone_full_rebuild_preflight;
DELIMITER $$
CREATE PROCEDURE keystone_full_rebuild_preflight()
BEGIN
    DECLARE v_count INT DEFAULT 0;
    DECLARE v_signed_column INT DEFAULT 0;

    SELECT COUNT(*) INTO v_count FROM tmp_keystone_rebuild_base_items;
    IF v_count <> 307 THEN
        SIGNAL SQLSTATE '45000'
            SET MESSAGE_TEXT = '+2 source mapping must contain exactly 307 rows.';
    END IF;

    SELECT COUNT(DISTINCT map_id) INTO v_count
    FROM tmp_keystone_rebuild_base_items;
    IF v_count <> 11 THEN
        SIGNAL SQLSTATE '45000'
            SET MESSAGE_TEXT = '+2 source mapping must cover exactly 11 reward dungeons.';
    END IF;

    SELECT COUNT(*) INTO v_count
    FROM tmp_keystone_rebuild_base_items b
    LEFT JOIN tmp_keystone_rebuild_maps m ON m.map_id = b.map_id
    WHERE m.map_id IS NULL;
    IF v_count <> 0 THEN
        SIGNAL SQLSTATE '45000'
            SET MESSAGE_TEXT = '+2 source mapping contains an unsupported dungeon map.';
    END IF;

    SELECT COUNT(*) INTO v_count
    FROM tmp_keystone_rebuild_base_items b
    INNER JOIN item_template original_item ON original_item.entry = b.original_entry;
    IF v_count <> 307 THEN
        SIGNAL SQLSTATE '45000'
            SET MESSAGE_TEXT = 'One or more original dungeon item templates are missing.';
    END IF;

    SELECT COUNT(*) INTO v_count
    FROM tmp_keystone_rebuild_base_items b
    WHERE b.item_entry NOT BETWEEN 1100000 AND 1100306;
    IF v_count <> 0 THEN
        SIGNAL SQLSTATE '45000'
            SET MESSAGE_TEXT = '+2 item entries do not match reserved range 1100000-1100306.';
    END IF;

    SELECT COUNT(*) INTO v_count
    FROM tmp_keystone_rebuild_base_items b
    CROSS JOIN tmp_keystone_rebuild_levels l
    INNER JOIN item_template tier_item
        ON tier_item.entry = b.item_entry + ((l.keystone_level - 2) * 1000)
    WHERE l.keystone_level BETWEEN 2 AND 10;
    IF v_count <> 2763 THEN
        SIGNAL SQLSTATE '45000'
            SET MESSAGE_TEXT = 'All 307 gear templates for each tier +2..+10 must exist first.';
    END IF;

    SELECT COUNT(*) INTO v_count
    FROM creature_template
    WHERE entry = 61000 AND (npcflag & 128) <> 0;
    IF v_count <> 1 THEN
        SIGNAL SQLSTATE '45000'
            SET MESSAGE_TEXT = 'Base vendor 61000 is missing or does not have the vendor NPC flag.';
    END IF;

    SELECT COUNT(*) INTO v_count FROM gameobject_template WHERE entry = 900002;
    IF v_count <> 1 THEN
        SIGNAL SQLSTATE '45000'
            SET MESSAGE_TEXT = 'Keystone reward chest template 900002 is missing.';
    END IF;

    SELECT COUNT(*) INTO v_count
    FROM reference_loot_template r
    WHERE r.entry BETWEEN 8300000 AND 8300307
      AND NOT EXISTS (
          SELECT 1
          FROM gameobject_loot_template g
          WHERE g.entry BETWEEN 16000000 AND 16000153
            AND g.item = r.entry
            AND g.mincountOrRef = -r.entry
      )
      AND NOT EXISTS (
          SELECT 1
          FROM information_schema.tables b
          WHERE b.table_schema = DATABASE()
            AND b.table_name = 'keystone_full_rebuild_bak_reference_loot'
      );
    IF v_count <> 0 THEN
        SIGNAL SQLSTATE '45000'
            SET MESSAGE_TEXT = 'Safe reference range is occupied by non-Keystone loot data.';
    END IF;

    SELECT COUNT(*) INTO v_count
    FROM creature_loot_template
    WHERE mincountOrRef BETWEEN -8300307 AND -8300000;
    IF v_count <> 0 THEN
        SIGNAL SQLSTATE '45000'
            SET MESSAGE_TEXT = 'Safe reference IDs are already used by creature loot.';
    END IF;

    SELECT COUNT(*) INTO v_signed_column
    FROM information_schema.columns
    WHERE table_schema = DATABASE()
      AND table_name = 'gameobject_loot_template'
      AND column_name = 'mincountOrRef'
      AND column_type NOT LIKE '%unsigned%';
    IF v_signed_column <> 1 THEN
        SIGNAL SQLSTATE '45000'
            SET MESSAGE_TEXT = 'gameobject_loot_template.mincountOrRef must be signed.';
    END IF;
END$$
DELIMITER ;

CALL keystone_full_rebuild_preflight();
DROP PROCEDURE keystone_full_rebuild_preflight;

-- One-time backups of old Keystone-owned rows.
CREATE TABLE IF NOT EXISTS keystone_full_rebuild_bak_reward_item LIKE keystone_dungeon_reward_item;
INSERT IGNORE INTO keystone_full_rebuild_bak_reward_item
SELECT * FROM keystone_dungeon_reward_item WHERE keystone_level BETWEEN 2 AND 15;

CREATE TABLE IF NOT EXISTS keystone_full_rebuild_bak_reward_map LIKE keystone_dungeon_reward_loot_map;
INSERT IGNORE INTO keystone_full_rebuild_bak_reward_map
SELECT * FROM keystone_dungeon_reward_loot_map WHERE keystone_level BETWEEN 2 AND 15;

CREATE TABLE IF NOT EXISTS keystone_full_rebuild_bak_gameobject_loot LIKE gameobject_loot_template;
INSERT IGNORE INTO keystone_full_rebuild_bak_gameobject_loot
SELECT * FROM gameobject_loot_template WHERE entry BETWEEN 16000000 AND 16000153;

CREATE TABLE IF NOT EXISTS keystone_full_rebuild_bak_reference_loot LIKE reference_loot_template;
INSERT IGNORE INTO keystone_full_rebuild_bak_reference_loot
SELECT * FROM reference_loot_template
WHERE entry BETWEEN 16001000 AND 16001307
   OR entry BETWEEN 8300000 AND 8300307;

CREATE TABLE IF NOT EXISTS keystone_full_rebuild_bak_vendor LIKE npc_vendor;
INSERT IGNORE INTO keystone_full_rebuild_bak_vendor
SELECT * FROM npc_vendor WHERE entry BETWEEN 61001 AND 61014;

CREATE TABLE IF NOT EXISTS keystone_full_rebuild_bak_vendor_template LIKE creature_template;
INSERT IGNORE INTO keystone_full_rebuild_bak_vendor_template
SELECT * FROM creature_template WHERE entry BETWEEN 61001 AND 61014;

CREATE TABLE IF NOT EXISTS keystone_full_rebuild_bak_all_tier_items LIKE item_template;
INSERT IGNORE INTO keystone_full_rebuild_bak_all_tier_items
SELECT * FROM item_template
WHERE entry BETWEEN 1100000 AND 1100306
   OR entry BETWEEN 1101000 AND 1101306
   OR entry BETWEEN 1102000 AND 1102306
   OR entry BETWEEN 1103000 AND 1103306
   OR entry BETWEEN 1104000 AND 1104306
   OR entry BETWEEN 1105000 AND 1105306
   OR entry BETWEEN 1106000 AND 1106306
   OR entry BETWEEN 1107000 AND 1107306
   OR entry BETWEEN 1108000 AND 1108306
   OR entry BETWEEN 1109000 AND 1109306
   OR entry BETWEEN 1110000 AND 1110306
   OR entry BETWEEN 1111000 AND 1111306
   OR entry BETWEEN 1112000 AND 1112306
   OR entry BETWEEN 1113000 AND 1113306;

-- Normalize known +6..+10 item levels.
UPDATE item_template tier_item
INNER JOIN tmp_keystone_rebuild_base_items b ON tier_item.entry = b.item_entry + 4000
SET tier_item.ItemLevel = 368;
UPDATE item_template tier_item
INNER JOIN tmp_keystone_rebuild_base_items b ON tier_item.entry = b.item_entry + 5000
SET tier_item.ItemLevel = 373;
UPDATE item_template tier_item
INNER JOIN tmp_keystone_rebuild_base_items b ON tier_item.entry = b.item_entry + 6000
SET tier_item.ItemLevel = 375;
UPDATE item_template tier_item
INNER JOIN tmp_keystone_rebuild_base_items b ON tier_item.entry = b.item_entry + 7000
SET tier_item.ItemLevel = 377;
UPDATE item_template tier_item
INNER JOIN tmp_keystone_rebuild_base_items b ON tier_item.entry = b.item_entry + 8000
SET tier_item.ItemLevel = 380;

-- Rebuild +11..+15 from +10 templates. Dynamic upsert follows this core's
-- actual item_template schema and updates existing rows rather than ignoring them.
DROP TEMPORARY TABLE IF EXISTS tmp_keystone_rebuild_tier_item;
CREATE TEMPORARY TABLE tmp_keystone_rebuild_tier_item LIKE item_template;

SELECT GROUP_CONCAT(CONCAT(CHAR(96), column_name, CHAR(96))
                    ORDER BY ordinal_position SEPARATOR ',')
INTO @keystone_item_columns
FROM information_schema.columns
WHERE table_schema = DATABASE() AND table_name = 'item_template';

SELECT GROUP_CONCAT(CONCAT(CHAR(96), column_name, CHAR(96), '=VALUES(',
                           CHAR(96), column_name, CHAR(96), ')')
                    ORDER BY ordinal_position SEPARATOR ',')
INTO @keystone_item_updates
FROM information_schema.columns
WHERE table_schema = DATABASE()
  AND table_name = 'item_template'
  AND column_name <> 'entry';

SET @keystone_item_upsert_sql = CONCAT(
    'INSERT INTO item_template (', @keystone_item_columns, ') ',
    'SELECT ', @keystone_item_columns, ' FROM tmp_keystone_rebuild_tier_item WHERE 1=1 ',
    'ON DUPLICATE KEY UPDATE ', @keystone_item_updates
);


-- +11: iLvl 383, 15% stats from original source.
TRUNCATE TABLE tmp_keystone_rebuild_tier_item;
INSERT INTO tmp_keystone_rebuild_tier_item
SELECT source_item.*
FROM item_template source_item
INNER JOIN tmp_keystone_rebuild_base_items b
    ON source_item.entry = b.item_entry + 8000;

UPDATE tmp_keystone_rebuild_tier_item t
INNER JOIN tmp_keystone_rebuild_base_items b
    ON t.entry = b.item_entry + 8000
INNER JOIN item_template original_item
    ON original_item.entry = b.original_entry
SET t.entry = b.item_entry + 9000,
    t.name = CONCAT(LEFT(original_item.name,
        255 - CHAR_LENGTH(' Mythic Keystone +11 - Pars-WoW')),
        ' Mythic Keystone +11 - Pars-WoW'),
    t.ItemLevel = 383,
    t.stat_value1 = IF(original_item.stat_type1 <> 0, ROUND(original_item.stat_value1 * 1.15), original_item.stat_value1),
    t.stat_value2 = IF(original_item.stat_type2 <> 0, ROUND(original_item.stat_value2 * 1.15), original_item.stat_value2),
    t.stat_value3 = IF(original_item.stat_type3 <> 0, ROUND(original_item.stat_value3 * 1.15), original_item.stat_value3),
    t.stat_value4 = IF(original_item.stat_type4 <> 0, ROUND(original_item.stat_value4 * 1.15), original_item.stat_value4),
    t.stat_value5 = IF(original_item.stat_type5 <> 0, ROUND(original_item.stat_value5 * 1.15), original_item.stat_value5),
    t.stat_value6 = IF(original_item.stat_type6 <> 0, ROUND(original_item.stat_value6 * 1.15), original_item.stat_value6),
    t.stat_value7 = IF(original_item.stat_type7 <> 0, ROUND(original_item.stat_value7 * 1.15), original_item.stat_value7),
    t.stat_value8 = IF(original_item.stat_type8 <> 0, ROUND(original_item.stat_value8 * 1.15), original_item.stat_value8),
    t.stat_value9 = IF(original_item.stat_type9 <> 0, ROUND(original_item.stat_value9 * 1.15), original_item.stat_value9),
    t.stat_value10 = IF(original_item.stat_type10 <> 0, ROUND(original_item.stat_value10 * 1.15), original_item.stat_value10);

PREPARE keystone_item_upsert_stmt FROM @keystone_item_upsert_sql;
EXECUTE keystone_item_upsert_stmt;
DEALLOCATE PREPARE keystone_item_upsert_stmt;


-- +12: iLvl 386, 17% stats from original source.
TRUNCATE TABLE tmp_keystone_rebuild_tier_item;
INSERT INTO tmp_keystone_rebuild_tier_item
SELECT source_item.*
FROM item_template source_item
INNER JOIN tmp_keystone_rebuild_base_items b
    ON source_item.entry = b.item_entry + 8000;

UPDATE tmp_keystone_rebuild_tier_item t
INNER JOIN tmp_keystone_rebuild_base_items b
    ON t.entry = b.item_entry + 8000
INNER JOIN item_template original_item
    ON original_item.entry = b.original_entry
SET t.entry = b.item_entry + 10000,
    t.name = CONCAT(LEFT(original_item.name,
        255 - CHAR_LENGTH(' Mythic Keystone +12 - Pars-WoW')),
        ' Mythic Keystone +12 - Pars-WoW'),
    t.ItemLevel = 386,
    t.stat_value1 = IF(original_item.stat_type1 <> 0, ROUND(original_item.stat_value1 * 1.17), original_item.stat_value1),
    t.stat_value2 = IF(original_item.stat_type2 <> 0, ROUND(original_item.stat_value2 * 1.17), original_item.stat_value2),
    t.stat_value3 = IF(original_item.stat_type3 <> 0, ROUND(original_item.stat_value3 * 1.17), original_item.stat_value3),
    t.stat_value4 = IF(original_item.stat_type4 <> 0, ROUND(original_item.stat_value4 * 1.17), original_item.stat_value4),
    t.stat_value5 = IF(original_item.stat_type5 <> 0, ROUND(original_item.stat_value5 * 1.17), original_item.stat_value5),
    t.stat_value6 = IF(original_item.stat_type6 <> 0, ROUND(original_item.stat_value6 * 1.17), original_item.stat_value6),
    t.stat_value7 = IF(original_item.stat_type7 <> 0, ROUND(original_item.stat_value7 * 1.17), original_item.stat_value7),
    t.stat_value8 = IF(original_item.stat_type8 <> 0, ROUND(original_item.stat_value8 * 1.17), original_item.stat_value8),
    t.stat_value9 = IF(original_item.stat_type9 <> 0, ROUND(original_item.stat_value9 * 1.17), original_item.stat_value9),
    t.stat_value10 = IF(original_item.stat_type10 <> 0, ROUND(original_item.stat_value10 * 1.17), original_item.stat_value10);

PREPARE keystone_item_upsert_stmt FROM @keystone_item_upsert_sql;
EXECUTE keystone_item_upsert_stmt;
DEALLOCATE PREPARE keystone_item_upsert_stmt;


-- +13: iLvl 389, 19% stats from original source.
TRUNCATE TABLE tmp_keystone_rebuild_tier_item;
INSERT INTO tmp_keystone_rebuild_tier_item
SELECT source_item.*
FROM item_template source_item
INNER JOIN tmp_keystone_rebuild_base_items b
    ON source_item.entry = b.item_entry + 8000;

UPDATE tmp_keystone_rebuild_tier_item t
INNER JOIN tmp_keystone_rebuild_base_items b
    ON t.entry = b.item_entry + 8000
INNER JOIN item_template original_item
    ON original_item.entry = b.original_entry
SET t.entry = b.item_entry + 11000,
    t.name = CONCAT(LEFT(original_item.name,
        255 - CHAR_LENGTH(' Mythic Keystone +13 - Pars-WoW')),
        ' Mythic Keystone +13 - Pars-WoW'),
    t.ItemLevel = 389,
    t.stat_value1 = IF(original_item.stat_type1 <> 0, ROUND(original_item.stat_value1 * 1.19), original_item.stat_value1),
    t.stat_value2 = IF(original_item.stat_type2 <> 0, ROUND(original_item.stat_value2 * 1.19), original_item.stat_value2),
    t.stat_value3 = IF(original_item.stat_type3 <> 0, ROUND(original_item.stat_value3 * 1.19), original_item.stat_value3),
    t.stat_value4 = IF(original_item.stat_type4 <> 0, ROUND(original_item.stat_value4 * 1.19), original_item.stat_value4),
    t.stat_value5 = IF(original_item.stat_type5 <> 0, ROUND(original_item.stat_value5 * 1.19), original_item.stat_value5),
    t.stat_value6 = IF(original_item.stat_type6 <> 0, ROUND(original_item.stat_value6 * 1.19), original_item.stat_value6),
    t.stat_value7 = IF(original_item.stat_type7 <> 0, ROUND(original_item.stat_value7 * 1.19), original_item.stat_value7),
    t.stat_value8 = IF(original_item.stat_type8 <> 0, ROUND(original_item.stat_value8 * 1.19), original_item.stat_value8),
    t.stat_value9 = IF(original_item.stat_type9 <> 0, ROUND(original_item.stat_value9 * 1.19), original_item.stat_value9),
    t.stat_value10 = IF(original_item.stat_type10 <> 0, ROUND(original_item.stat_value10 * 1.19), original_item.stat_value10);

PREPARE keystone_item_upsert_stmt FROM @keystone_item_upsert_sql;
EXECUTE keystone_item_upsert_stmt;
DEALLOCATE PREPARE keystone_item_upsert_stmt;


-- +14: iLvl 392, 21% stats from original source.
TRUNCATE TABLE tmp_keystone_rebuild_tier_item;
INSERT INTO tmp_keystone_rebuild_tier_item
SELECT source_item.*
FROM item_template source_item
INNER JOIN tmp_keystone_rebuild_base_items b
    ON source_item.entry = b.item_entry + 8000;

UPDATE tmp_keystone_rebuild_tier_item t
INNER JOIN tmp_keystone_rebuild_base_items b
    ON t.entry = b.item_entry + 8000
INNER JOIN item_template original_item
    ON original_item.entry = b.original_entry
SET t.entry = b.item_entry + 12000,
    t.name = CONCAT(LEFT(original_item.name,
        255 - CHAR_LENGTH(' Mythic Keystone +14 - Pars-WoW')),
        ' Mythic Keystone +14 - Pars-WoW'),
    t.ItemLevel = 392,
    t.stat_value1 = IF(original_item.stat_type1 <> 0, ROUND(original_item.stat_value1 * 1.21), original_item.stat_value1),
    t.stat_value2 = IF(original_item.stat_type2 <> 0, ROUND(original_item.stat_value2 * 1.21), original_item.stat_value2),
    t.stat_value3 = IF(original_item.stat_type3 <> 0, ROUND(original_item.stat_value3 * 1.21), original_item.stat_value3),
    t.stat_value4 = IF(original_item.stat_type4 <> 0, ROUND(original_item.stat_value4 * 1.21), original_item.stat_value4),
    t.stat_value5 = IF(original_item.stat_type5 <> 0, ROUND(original_item.stat_value5 * 1.21), original_item.stat_value5),
    t.stat_value6 = IF(original_item.stat_type6 <> 0, ROUND(original_item.stat_value6 * 1.21), original_item.stat_value6),
    t.stat_value7 = IF(original_item.stat_type7 <> 0, ROUND(original_item.stat_value7 * 1.21), original_item.stat_value7),
    t.stat_value8 = IF(original_item.stat_type8 <> 0, ROUND(original_item.stat_value8 * 1.21), original_item.stat_value8),
    t.stat_value9 = IF(original_item.stat_type9 <> 0, ROUND(original_item.stat_value9 * 1.21), original_item.stat_value9),
    t.stat_value10 = IF(original_item.stat_type10 <> 0, ROUND(original_item.stat_value10 * 1.21), original_item.stat_value10);

PREPARE keystone_item_upsert_stmt FROM @keystone_item_upsert_sql;
EXECUTE keystone_item_upsert_stmt;
DEALLOCATE PREPARE keystone_item_upsert_stmt;


-- +15: iLvl 395, 23% stats from original source.
TRUNCATE TABLE tmp_keystone_rebuild_tier_item;
INSERT INTO tmp_keystone_rebuild_tier_item
SELECT source_item.*
FROM item_template source_item
INNER JOIN tmp_keystone_rebuild_base_items b
    ON source_item.entry = b.item_entry + 8000;

UPDATE tmp_keystone_rebuild_tier_item t
INNER JOIN tmp_keystone_rebuild_base_items b
    ON t.entry = b.item_entry + 8000
INNER JOIN item_template original_item
    ON original_item.entry = b.original_entry
SET t.entry = b.item_entry + 13000,
    t.name = CONCAT(LEFT(original_item.name,
        255 - CHAR_LENGTH(' Mythic Keystone +15 - Pars-WoW')),
        ' Mythic Keystone +15 - Pars-WoW'),
    t.ItemLevel = 395,
    t.stat_value1 = IF(original_item.stat_type1 <> 0, ROUND(original_item.stat_value1 * 1.23), original_item.stat_value1),
    t.stat_value2 = IF(original_item.stat_type2 <> 0, ROUND(original_item.stat_value2 * 1.23), original_item.stat_value2),
    t.stat_value3 = IF(original_item.stat_type3 <> 0, ROUND(original_item.stat_value3 * 1.23), original_item.stat_value3),
    t.stat_value4 = IF(original_item.stat_type4 <> 0, ROUND(original_item.stat_value4 * 1.23), original_item.stat_value4),
    t.stat_value5 = IF(original_item.stat_type5 <> 0, ROUND(original_item.stat_value5 * 1.23), original_item.stat_value5),
    t.stat_value6 = IF(original_item.stat_type6 <> 0, ROUND(original_item.stat_value6 * 1.23), original_item.stat_value6),
    t.stat_value7 = IF(original_item.stat_type7 <> 0, ROUND(original_item.stat_value7 * 1.23), original_item.stat_value7),
    t.stat_value8 = IF(original_item.stat_type8 <> 0, ROUND(original_item.stat_value8 * 1.23), original_item.stat_value8),
    t.stat_value9 = IF(original_item.stat_type9 <> 0, ROUND(original_item.stat_value9 * 1.23), original_item.stat_value9),
    t.stat_value10 = IF(original_item.stat_type10 <> 0, ROUND(original_item.stat_value10 * 1.23), original_item.stat_value10);

PREPARE keystone_item_upsert_stmt FROM @keystone_item_upsert_sql;
EXECUTE keystone_item_upsert_stmt;
DEALLOCATE PREPARE keystone_item_upsert_stmt;


-- Rebuild all reward mappings from +2's authoritative dungeon/item pairs.
DROP TEMPORARY TABLE IF EXISTS tmp_keystone_rebuild_pools;
CREATE TEMPORARY TABLE tmp_keystone_rebuild_pools (
    map_id SMALLINT UNSIGNED NOT NULL,
    dungeon_name VARCHAR(80) NOT NULL,
    dungeon_index TINYINT UNSIGNED NOT NULL,
    keystone_level TINYINT UNSIGNED NOT NULL,
    loot_template_id MEDIUMINT UNSIGNED NOT NULL,
    ref_loot_id_1 MEDIUMINT UNSIGNED NOT NULL,
    ref_loot_id_2 MEDIUMINT UNSIGNED NOT NULL,
    PRIMARY KEY (map_id, keystone_level),
    UNIQUE KEY uq_keystone_rebuild_pool (loot_template_id),
    UNIQUE KEY uq_keystone_rebuild_ref1 (ref_loot_id_1),
    UNIQUE KEY uq_keystone_rebuild_ref2 (ref_loot_id_2)
) ENGINE=MEMORY;

INSERT INTO tmp_keystone_rebuild_pools
SELECT
    m.map_id,
    m.dungeon_name,
    m.dungeon_index,
    l.keystone_level,
    CASE
        WHEN l.keystone_level <= 5
            THEN 16000000 + (m.dungeon_index * 4) + (l.keystone_level - 2)
        WHEN l.keystone_level <= 10
            THEN 16000044 + (m.dungeon_index * 5) + (l.keystone_level - 6)
        ELSE 16000099 + (m.dungeon_index * 5) + (l.keystone_level - 11)
    END,
    8300000 + (
        CASE
            WHEN l.keystone_level <= 5
                THEN (m.dungeon_index * 4) + (l.keystone_level - 2)
            WHEN l.keystone_level <= 10
                THEN 44 + (m.dungeon_index * 5) + (l.keystone_level - 6)
            ELSE 99 + (m.dungeon_index * 5) + (l.keystone_level - 11)
        END * 2
    ),
    8300001 + (
        CASE
            WHEN l.keystone_level <= 5
                THEN (m.dungeon_index * 4) + (l.keystone_level - 2)
            WHEN l.keystone_level <= 10
                THEN 44 + (m.dungeon_index * 5) + (l.keystone_level - 6)
            ELSE 99 + (m.dungeon_index * 5) + (l.keystone_level - 11)
        END * 2
    )
FROM tmp_keystone_rebuild_maps m
CROSS JOIN tmp_keystone_rebuild_levels l;

DELETE FROM keystone_dungeon_reward_item WHERE keystone_level BETWEEN 2 AND 15;
DELETE FROM keystone_dungeon_reward_loot_map WHERE keystone_level BETWEEN 2 AND 15;

INSERT INTO keystone_dungeon_reward_loot_map
    (map_id, dungeon_name, keystone_level, loot_template_id)
SELECT map_id, dungeon_name, keystone_level, loot_template_id
FROM tmp_keystone_rebuild_pools;

INSERT INTO keystone_dungeon_reward_item
    (map_id, dungeon_name, keystone_level, original_entry, item_entry, loot_template_id)
SELECT
    b.map_id,
    m.dungeon_name,
    l.keystone_level,
    b.original_entry,
    b.item_entry + ((l.keystone_level - 2) * 1000),
    p.loot_template_id
FROM tmp_keystone_rebuild_base_items b
INNER JOIN tmp_keystone_rebuild_maps m ON m.map_id = b.map_id
CROSS JOIN tmp_keystone_rebuild_levels l
INNER JOIN tmp_keystone_rebuild_pools p
    ON p.map_id = b.map_id AND p.keystone_level = l.keystone_level;

-- Rebuild all 154 chest loot pools. Outer rolls are independent: 100% first,
-- 50% second. Each nested reference chooses one equal-chance item from its
-- own dungeon/tier. New negative reference values safely fit signed MEDIUMINT.
DELETE FROM gameobject_loot_template WHERE entry BETWEEN 16000000 AND 16000153;
DELETE FROM reference_loot_template
WHERE entry BETWEEN 16001000 AND 16001307
   OR entry BETWEEN 8300000 AND 8300307;

INSERT INTO gameobject_loot_template
    (entry, item, ChanceOrQuestChance, lootmode, groupid, mincountOrRef, maxcount)
SELECT loot_template_id, ref_loot_id_1, 100, 1, 0, -ref_loot_id_1, 1
FROM tmp_keystone_rebuild_pools;

INSERT INTO gameobject_loot_template
    (entry, item, ChanceOrQuestChance, lootmode, groupid, mincountOrRef, maxcount)
SELECT loot_template_id, ref_loot_id_2, 50, 1, 0, -ref_loot_id_2, 1
FROM tmp_keystone_rebuild_pools;

INSERT INTO reference_loot_template
    (entry, item, ChanceOrQuestChance, lootmode, groupid, mincountOrRef, maxcount)
SELECT p.ref_loot_id_1, r.item_entry, 0, 1, 1, 1, 1
FROM tmp_keystone_rebuild_pools p
INNER JOIN keystone_dungeon_reward_item r
    ON r.map_id = p.map_id AND r.keystone_level = p.keystone_level;

INSERT INTO reference_loot_template
    (entry, item, ChanceOrQuestChance, lootmode, groupid, mincountOrRef, maxcount)
SELECT p.ref_loot_id_2, r.item_entry, 0, 1, 1, 1, 1
FROM tmp_keystone_rebuild_pools p
INNER JOIN keystone_dungeon_reward_item r
    ON r.map_id = p.map_id AND r.keystone_level = p.keystone_level;

-- Rebuild all tier vendor NPC templates from known-good base template 61000.
-- Existing world creature spawns are preserved; only templates/inventories update.
-- These templates are not auto-spawned: use ".npc add 61001" .. ".npc add 61014"
-- at the desired locations if the server does not already have creature spawns.
DROP TEMPORARY TABLE IF EXISTS tmp_keystone_vendor_base;
CREATE TEMPORARY TABLE tmp_keystone_vendor_base LIKE creature_template;
INSERT INTO tmp_keystone_vendor_base
SELECT * FROM creature_template WHERE entry = 61000;

SELECT GROUP_CONCAT(CONCAT(CHAR(96), column_name, CHAR(96))
                    ORDER BY ordinal_position SEPARATOR ',')
INTO @keystone_vendor_columns
FROM information_schema.columns
WHERE table_schema = DATABASE() AND table_name = 'creature_template';

SELECT GROUP_CONCAT(
    CASE
        WHEN column_name = 'entry' THEN 'tiers.vendor_entry'
        WHEN column_name = 'name' THEN 'CONCAT(''Pars-WoW Mythic Keystone +'',
             tiers.keystone_level, '' Vendor'')'
        WHEN column_name = 'subname' THEN '''Mythic Dungeon Equipment'''
        ELSE CONCAT('base_vendor.', CHAR(96), column_name, CHAR(96))
    END
    ORDER BY ordinal_position SEPARATOR ',')
INTO @keystone_vendor_select
FROM information_schema.columns
WHERE table_schema = DATABASE() AND table_name = 'creature_template';

SELECT GROUP_CONCAT(CONCAT(CHAR(96), column_name, CHAR(96), '=VALUES(',
                           CHAR(96), column_name, CHAR(96), ')')
                    ORDER BY ordinal_position SEPARATOR ',')
INTO @keystone_vendor_updates
FROM information_schema.columns
WHERE table_schema = DATABASE()
  AND table_name = 'creature_template'
  AND column_name <> 'entry';

SET @keystone_vendor_upsert_sql = CONCAT(
    'INSERT INTO creature_template (', @keystone_vendor_columns, ') ',
    'SELECT ', @keystone_vendor_select, ' ',
    'FROM tmp_keystone_vendor_base base_vendor ',
    'CROSS JOIN tmp_keystone_rebuild_levels tiers ',
    'WHERE base_vendor.entry = 61000 ',
    'ON DUPLICATE KEY UPDATE ', @keystone_vendor_updates
);

PREPARE keystone_vendor_upsert_stmt FROM @keystone_vendor_upsert_sql;
EXECUTE keystone_vendor_upsert_stmt;
DEALLOCATE PREPARE keystone_vendor_upsert_stmt;

DELETE FROM npc_vendor WHERE entry BETWEEN 61001 AND 61014;

INSERT INTO npc_vendor
    (entry, slot, item, maxcount, incrtime, ExtendedCost, type)
SELECT l.vendor_entry, 0, r.item_entry, 0, 0, 0, 1
FROM tmp_keystone_rebuild_levels l
INNER JOIN keystone_dungeon_reward_item r
    ON r.keystone_level = l.keystone_level
INNER JOIN item_template i ON i.entry = r.item_entry;

-- Final audits: every result should match the expected counts and no missing
-- item templates / invalid signed references should remain.
SELECT
    r.keystone_level,
    COUNT(*) AS mapped_items,
    COUNT(DISTINCT r.map_id) AS dungeon_count,
    COUNT(i.entry) AS existing_item_templates,
    COUNT(*) - COUNT(i.entry) AS missing_item_templates,
    MIN(i.ItemLevel) AS min_item_level,
    MAX(i.ItemLevel) AS max_item_level
FROM keystone_dungeon_reward_item r
LEFT JOIN item_template i ON i.entry = r.item_entry
WHERE r.keystone_level BETWEEN 2 AND 15
GROUP BY r.keystone_level
ORDER BY r.keystone_level;

SELECT ct.entry AS vendor_entry, ct.name, ct.subname, COUNT(nv.item) AS vendor_items
FROM creature_template ct
LEFT JOIN npc_vendor nv ON nv.entry = ct.entry
WHERE ct.entry BETWEEN 61001 AND 61014
GROUP BY ct.entry, ct.name, ct.subname
ORDER BY ct.entry;

SELECT
    COUNT(DISTINCT entry) AS chest_pool_count,
    COUNT(*) AS outer_reference_rows,
    SUM(groupid = 0) AS valid_independent_rolls,
    SUM(mincountOrRef < 0 AND mincountOrRef >= -8388607
        AND -mincountOrRef = item) AS valid_signed_reference_values
FROM gameobject_loot_template
WHERE entry BETWEEN 16000000 AND 16000153;

SELECT
    COUNT(DISTINCT entry) AS safe_reference_count,
    COUNT(*) AS nested_item_rows,
    SUM(groupid = 1 AND ChanceOrQuestChance = 0
        AND mincountOrRef = 1 AND maxcount = 1) AS valid_nested_item_rows
FROM reference_loot_template
WHERE entry BETWEEN 8300000 AND 8300307;

SELECT r.map_id, r.dungeon_name, r.keystone_level,
       COUNT(*) AS pool_items, COUNT(i.entry) AS valid_item_templates
FROM keystone_dungeon_reward_item r
LEFT JOIN item_template i ON i.entry = r.item_entry
WHERE r.keystone_level BETWEEN 2 AND 15
GROUP BY r.map_id, r.dungeon_name, r.keystone_level
ORDER BY r.map_id, r.keystone_level;

-- Activation-key catalogue and Steward checks (read-only).
-- The 14-dungeon key catalogue is intentionally preserved; three maps remain
-- excluded from the current 11-dungeon reward-pool mapping.
SELECT
    COUNT(i.entry) AS activation_key_items,
    SUM(s.ScriptName = 'item_keystone_pilot') AS script_bound_key_items,
    MIN(i.entry) AS first_key_entry,
    MAX(i.entry) AS last_key_entry
FROM item_template i
LEFT JOIN item_script_names s ON s.Id = i.entry
WHERE i.entry BETWEEN 1007001 AND 1007266;

SELECT entry, name, npcflag, ScriptName,
       CASE
           WHEN entry = 900001 AND ScriptName = 'npc_keystone_steward'
               THEN 'STEWARD_SCRIPT_OK'
           WHEN entry BETWEEN 61001 AND 61014 AND (npcflag & 128) <> 0
               THEN 'VENDOR_FLAG_OK'
           WHEN entry = 61000 AND (npcflag & 128) <> 0
               THEN 'BASE_VENDOR_OK'
           ELSE 'CHECK_NPC_TEMPLATE'
       END AS template_status
FROM creature_template
WHERE entry IN (900001, 61000)
   OR entry BETWEEN 61001 AND 61014
ORDER BY entry;

-- This installer intentionally does not query or modify characters1.
-- Keystone boss/forces objectives, player keys and progress remain untouched.

DROP TEMPORARY TABLE IF EXISTS tmp_keystone_vendor_base;
DROP TEMPORARY TABLE IF EXISTS tmp_keystone_rebuild_tier_item;
DROP TEMPORARY TABLE IF EXISTS tmp_keystone_rebuild_pools;
DROP TEMPORARY TABLE IF EXISTS tmp_keystone_rebuild_base_items;
DROP TEMPORARY TABLE IF EXISTS tmp_keystone_rebuild_levels;
DROP TEMPORARY TABLE IF EXISTS tmp_keystone_rebuild_maps;
