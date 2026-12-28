-- ============================================================================
-- PARS-WOW | Keystone +11 through +15 equipment, vendors and reward cache
-- Target: world1 | MySQL 5.7.40 | Cataclysm 4.3.4
--
-- Prerequisites:
--   1. +2..+5 equipment and reward mapping installed.
--   2. +6..+10 equipment installed (entries 1104000-1108306).
--   3. sql/keystone/world/011_keystone_reward_cache_plus6_plus10.sql imported.
--   4. Base vendor creature_template entry 61000 exists.
--
-- Adds 307 items for each tier (1,535 total):
--   +11: 1109000-1109306 | iLvl 383 | +15% stats vs original source item
--   +12: 1110000-1110306 | iLvl 386 | +17% stats vs original source item
--   +13: 1111000-1111306 | iLvl 389 | +19% stats vs original source item
--   +14: 1112000-1112306 | iLvl 392 | +21% stats vs original source item
--   +15: 1113000-1113306 | iLvl 395 | +23% stats vs original source item
--
-- Each new tier adds 2 percentage points over the previous tier's
-- original-item scaling. Stats are recalculated from the original item row,
-- not compounded from rounded prior-tier values. Display IDs, item types,
-- sockets, procs, weapon delay and all other source properties are preserved.
--
-- Vendor NPCs (cloned from 61000):
--   +11: 61010 | +12: 61011 | +13: 61012 | +14: 61013 | +15: 61014
--
-- Reward cache pools:
--   Gameobject loot templates: 16000099-16000153 (55 map/tier pools)
--   Reference loot templates: 16001198-16001307 (110 references)
--   One guaranteed random item + independent 50% second item.
--
-- Additive: INSERT IGNORE for new item, NPC and vendor rows.
-- Only the reserved new loot-pool IDs are rebuilt. Normal boss loot is untouched.
-- ============================================================================

USE world1;
SET NAMES utf8;

-- --------------------------------------------------------------------------
-- 1) Generate +11..+15 from the existing +10 item set.
--    Re-read +10 for every tier to keep all non-stat item data identical.
-- --------------------------------------------------------------------------

DROP TEMPORARY TABLE IF EXISTS tmp_keystone_plus10_items;
CREATE TEMPORARY TABLE tmp_keystone_plus10_items LIKE item_template;

-- +11: 15% over original source stats, ItemLevel 383.
INSERT INTO tmp_keystone_plus10_items
SELECT * FROM item_template WHERE entry BETWEEN 1108000 AND 1108306;

UPDATE tmp_keystone_plus10_items t
JOIN keystone_dungeon_reward_item r
  ON r.item_entry = t.entry AND r.keystone_level = 10
JOIN item_template original_item
  ON original_item.entry = r.original_entry
SET t.entry = t.entry + 1000,
    t.name = REPLACE(t.name, 'Mythic Keystone +10', 'Mythic Keystone +11'),
    t.ItemLevel = 383,
    t.stat_value1 = ROUND(original_item.stat_value1 * 1.15),
    t.stat_value2 = ROUND(original_item.stat_value2 * 1.15),
    t.stat_value3 = ROUND(original_item.stat_value3 * 1.15),
    t.stat_value4 = ROUND(original_item.stat_value4 * 1.15),
    t.stat_value5 = ROUND(original_item.stat_value5 * 1.15),
    t.stat_value6 = ROUND(original_item.stat_value6 * 1.15),
    t.stat_value7 = ROUND(original_item.stat_value7 * 1.15),
    t.stat_value8 = ROUND(original_item.stat_value8 * 1.15),
    t.stat_value9 = ROUND(original_item.stat_value9 * 1.15),
    t.stat_value10 = ROUND(original_item.stat_value10 * 1.15);

INSERT IGNORE INTO item_template SELECT * FROM tmp_keystone_plus10_items;

-- +12: 17% over original source stats, ItemLevel 386.
DELETE FROM tmp_keystone_plus10_items;
INSERT INTO tmp_keystone_plus10_items
SELECT * FROM item_template WHERE entry BETWEEN 1108000 AND 1108306;

UPDATE tmp_keystone_plus10_items t
JOIN keystone_dungeon_reward_item r
  ON r.item_entry = t.entry AND r.keystone_level = 10
JOIN item_template original_item
  ON original_item.entry = r.original_entry
SET t.entry = t.entry + 2000,
    t.name = REPLACE(t.name, 'Mythic Keystone +10', 'Mythic Keystone +12'),
    t.ItemLevel = 386,
    t.stat_value1 = ROUND(original_item.stat_value1 * 1.17),
    t.stat_value2 = ROUND(original_item.stat_value2 * 1.17),
    t.stat_value3 = ROUND(original_item.stat_value3 * 1.17),
    t.stat_value4 = ROUND(original_item.stat_value4 * 1.17),
    t.stat_value5 = ROUND(original_item.stat_value5 * 1.17),
    t.stat_value6 = ROUND(original_item.stat_value6 * 1.17),
    t.stat_value7 = ROUND(original_item.stat_value7 * 1.17),
    t.stat_value8 = ROUND(original_item.stat_value8 * 1.17),
    t.stat_value9 = ROUND(original_item.stat_value9 * 1.17),
    t.stat_value10 = ROUND(original_item.stat_value10 * 1.17);

INSERT IGNORE INTO item_template SELECT * FROM tmp_keystone_plus10_items;

-- +13: 19% over original source stats, ItemLevel 389.
DELETE FROM tmp_keystone_plus10_items;
INSERT INTO tmp_keystone_plus10_items
SELECT * FROM item_template WHERE entry BETWEEN 1108000 AND 1108306;

UPDATE tmp_keystone_plus10_items t
JOIN keystone_dungeon_reward_item r
  ON r.item_entry = t.entry AND r.keystone_level = 10
JOIN item_template original_item
  ON original_item.entry = r.original_entry
SET t.entry = t.entry + 3000,
    t.name = REPLACE(t.name, 'Mythic Keystone +10', 'Mythic Keystone +13'),
    t.ItemLevel = 389,
    t.stat_value1 = ROUND(original_item.stat_value1 * 1.19),
    t.stat_value2 = ROUND(original_item.stat_value2 * 1.19),
    t.stat_value3 = ROUND(original_item.stat_value3 * 1.19),
    t.stat_value4 = ROUND(original_item.stat_value4 * 1.19),
    t.stat_value5 = ROUND(original_item.stat_value5 * 1.19),
    t.stat_value6 = ROUND(original_item.stat_value6 * 1.19),
    t.stat_value7 = ROUND(original_item.stat_value7 * 1.19),
    t.stat_value8 = ROUND(original_item.stat_value8 * 1.19),
    t.stat_value9 = ROUND(original_item.stat_value9 * 1.19),
    t.stat_value10 = ROUND(original_item.stat_value10 * 1.19);

INSERT IGNORE INTO item_template SELECT * FROM tmp_keystone_plus10_items;

-- +14: 21% over original source stats, ItemLevel 392.
DELETE FROM tmp_keystone_plus10_items;
INSERT INTO tmp_keystone_plus10_items
SELECT * FROM item_template WHERE entry BETWEEN 1108000 AND 1108306;

UPDATE tmp_keystone_plus10_items t
JOIN keystone_dungeon_reward_item r
  ON r.item_entry = t.entry AND r.keystone_level = 10
JOIN item_template original_item
  ON original_item.entry = r.original_entry
SET t.entry = t.entry + 4000,
    t.name = REPLACE(t.name, 'Mythic Keystone +10', 'Mythic Keystone +14'),
    t.ItemLevel = 392,
    t.stat_value1 = ROUND(original_item.stat_value1 * 1.21),
    t.stat_value2 = ROUND(original_item.stat_value2 * 1.21),
    t.stat_value3 = ROUND(original_item.stat_value3 * 1.21),
    t.stat_value4 = ROUND(original_item.stat_value4 * 1.21),
    t.stat_value5 = ROUND(original_item.stat_value5 * 1.21),
    t.stat_value6 = ROUND(original_item.stat_value6 * 1.21),
    t.stat_value7 = ROUND(original_item.stat_value7 * 1.21),
    t.stat_value8 = ROUND(original_item.stat_value8 * 1.21),
    t.stat_value9 = ROUND(original_item.stat_value9 * 1.21),
    t.stat_value10 = ROUND(original_item.stat_value10 * 1.21);

INSERT IGNORE INTO item_template SELECT * FROM tmp_keystone_plus10_items;

-- +15: 23% over original source stats, ItemLevel 395.
DELETE FROM tmp_keystone_plus10_items;
INSERT INTO tmp_keystone_plus10_items
SELECT * FROM item_template WHERE entry BETWEEN 1108000 AND 1108306;

UPDATE tmp_keystone_plus10_items t
JOIN keystone_dungeon_reward_item r
  ON r.item_entry = t.entry AND r.keystone_level = 10
JOIN item_template original_item
  ON original_item.entry = r.original_entry
SET t.entry = t.entry + 5000,
    t.name = REPLACE(t.name, 'Mythic Keystone +10', 'Mythic Keystone +15'),
    t.ItemLevel = 395,
    t.stat_value1 = ROUND(original_item.stat_value1 * 1.23),
    t.stat_value2 = ROUND(original_item.stat_value2 * 1.23),
    t.stat_value3 = ROUND(original_item.stat_value3 * 1.23),
    t.stat_value4 = ROUND(original_item.stat_value4 * 1.23),
    t.stat_value5 = ROUND(original_item.stat_value5 * 1.23),
    t.stat_value6 = ROUND(original_item.stat_value6 * 1.23),
    t.stat_value7 = ROUND(original_item.stat_value7 * 1.23),
    t.stat_value8 = ROUND(original_item.stat_value8 * 1.23),
    t.stat_value9 = ROUND(original_item.stat_value9 * 1.23),
    t.stat_value10 = ROUND(original_item.stat_value10 * 1.23);

INSERT IGNORE INTO item_template SELECT * FROM tmp_keystone_plus10_items;
DROP TEMPORARY TABLE IF EXISTS tmp_keystone_plus10_items;

-- Item-template audit: each tier must contain exactly 307 rows.
SELECT
    CASE
      WHEN entry BETWEEN 1109000 AND 1109306 THEN 11
      WHEN entry BETWEEN 1110000 AND 1110306 THEN 12
      WHEN entry BETWEEN 1111000 AND 1111306 THEN 13
      WHEN entry BETWEEN 1112000 AND 1112306 THEN 14
      WHEN entry BETWEEN 1113000 AND 1113306 THEN 15
    END AS keystone_level,
    COUNT(*) AS item_count,
    MIN(ItemLevel) AS min_item_level,
    MAX(ItemLevel) AS max_item_level
FROM item_template
WHERE entry BETWEEN 1109000 AND 1113306
  AND (
       entry BETWEEN 1109000 AND 1109306
    OR entry BETWEEN 1110000 AND 1110306
    OR entry BETWEEN 1111000 AND 1111306
    OR entry BETWEEN 1112000 AND 1112306
    OR entry BETWEEN 1113000 AND 1113306
  )
GROUP BY keystone_level
ORDER BY keystone_level;

-- --------------------------------------------------------------------------
-- 2) Create five dedicated vendors, preserving the existing 61000 appearance.
-- --------------------------------------------------------------------------

DROP TEMPORARY TABLE IF EXISTS tmp_keystone_vendor_template;
CREATE TEMPORARY TABLE tmp_keystone_vendor_template LIKE creature_template;

DELETE FROM tmp_keystone_vendor_template;
INSERT INTO tmp_keystone_vendor_template
SELECT * FROM creature_template WHERE entry = 61000 LIMIT 1;
UPDATE tmp_keystone_vendor_template
SET entry = 61010,
    name = 'Pars-WoW Mythic Keystone +11 Vendor',
    subname = 'Mythic Dungeon Equipment';
INSERT IGNORE INTO creature_template SELECT * FROM tmp_keystone_vendor_template;
INSERT IGNORE INTO npc_vendor (entry,slot,item,maxcount,incrtime,ExtendedCost,type)
SELECT 61010,0,entry,0,0,0,1 FROM item_template
WHERE entry BETWEEN 1109000 AND 1109306 ORDER BY entry;

DELETE FROM tmp_keystone_vendor_template;
INSERT INTO tmp_keystone_vendor_template
SELECT * FROM creature_template WHERE entry = 61000 LIMIT 1;
UPDATE tmp_keystone_vendor_template
SET entry = 61011,
    name = 'Pars-WoW Mythic Keystone +12 Vendor',
    subname = 'Mythic Dungeon Equipment';
INSERT IGNORE INTO creature_template SELECT * FROM tmp_keystone_vendor_template;
INSERT IGNORE INTO npc_vendor (entry,slot,item,maxcount,incrtime,ExtendedCost,type)
SELECT 61011,0,entry,0,0,0,1 FROM item_template
WHERE entry BETWEEN 1110000 AND 1110306 ORDER BY entry;

DELETE FROM tmp_keystone_vendor_template;
INSERT INTO tmp_keystone_vendor_template
SELECT * FROM creature_template WHERE entry = 61000 LIMIT 1;
UPDATE tmp_keystone_vendor_template
SET entry = 61012,
    name = 'Pars-WoW Mythic Keystone +13 Vendor',
    subname = 'Mythic Dungeon Equipment';
INSERT IGNORE INTO creature_template SELECT * FROM tmp_keystone_vendor_template;
INSERT IGNORE INTO npc_vendor (entry,slot,item,maxcount,incrtime,ExtendedCost,type)
SELECT 61012,0,entry,0,0,0,1 FROM item_template
WHERE entry BETWEEN 1111000 AND 1111306 ORDER BY entry;

DELETE FROM tmp_keystone_vendor_template;
INSERT INTO tmp_keystone_vendor_template
SELECT * FROM creature_template WHERE entry = 61000 LIMIT 1;
UPDATE tmp_keystone_vendor_template
SET entry = 61013,
    name = 'Pars-WoW Mythic Keystone +14 Vendor',
    subname = 'Mythic Dungeon Equipment';
INSERT IGNORE INTO creature_template SELECT * FROM tmp_keystone_vendor_template;
INSERT IGNORE INTO npc_vendor (entry,slot,item,maxcount,incrtime,ExtendedCost,type)
SELECT 61013,0,entry,0,0,0,1 FROM item_template
WHERE entry BETWEEN 1112000 AND 1112306 ORDER BY entry;

DELETE FROM tmp_keystone_vendor_template;
INSERT INTO tmp_keystone_vendor_template
SELECT * FROM creature_template WHERE entry = 61000 LIMIT 1;
UPDATE tmp_keystone_vendor_template
SET entry = 61014,
    name = 'Pars-WoW Mythic Keystone +15 Vendor',
    subname = 'Mythic Dungeon Equipment';
INSERT IGNORE INTO creature_template SELECT * FROM tmp_keystone_vendor_template;
INSERT IGNORE INTO npc_vendor (entry,slot,item,maxcount,incrtime,ExtendedCost,type)
SELECT 61014,0,entry,0,0,0,1 FROM item_template
WHERE entry BETWEEN 1113000 AND 1113306 ORDER BY entry;

DROP TEMPORARY TABLE IF EXISTS tmp_keystone_vendor_template;

-- --------------------------------------------------------------------------
-- 3) Create 55 new map+tier chest pools for the 11 supported dungeons.
-- --------------------------------------------------------------------------

DROP TEMPORARY TABLE IF EXISTS tmp_keystone_reward_maps;
CREATE TEMPORARY TABLE tmp_keystone_reward_maps (
    map_id SMALLINT UNSIGNED NOT NULL PRIMARY KEY,
    dungeon_name VARCHAR(80) NOT NULL,
    dungeon_index TINYINT UNSIGNED NOT NULL
) ENGINE=MEMORY;

INSERT INTO tmp_keystone_reward_maps (map_id,dungeon_name,dungeon_index) VALUES
(33,'Shadowfang Keep',0),
(36,'The Deadmines',1),
(568,'Zul\'Aman',2),
(643,'Throne of the Tides',3),
(644,'Halls of Origination',4),
(645,'Blackrock Caverns',5),
(657,'The Vortex Pinnacle',6),
(670,'Grim Batol',7),
(725,'The Stonecore',8),
(755,'Lost City of the Tol\'vir',9),
(939,'Well of Eternity',10);

DROP TEMPORARY TABLE IF EXISTS tmp_keystone_reward_levels;
CREATE TEMPORARY TABLE tmp_keystone_reward_levels (
    keystone_level TINYINT UNSIGNED NOT NULL PRIMARY KEY,
    expected_item_level SMALLINT UNSIGNED NOT NULL
) ENGINE=MEMORY;

INSERT INTO tmp_keystone_reward_levels (keystone_level,expected_item_level) VALUES
(11,383),(12,386),(13,389),(14,392),(15,395);

DROP TEMPORARY TABLE IF EXISTS tmp_keystone_reward_pools;
CREATE TEMPORARY TABLE tmp_keystone_reward_pools (
    map_id SMALLINT UNSIGNED NOT NULL,
    dungeon_name VARCHAR(80) NOT NULL,
    keystone_level TINYINT UNSIGNED NOT NULL,
    loot_template_id MEDIUMINT UNSIGNED NOT NULL,
    ref_loot_id_1 MEDIUMINT UNSIGNED NOT NULL,
    ref_loot_id_2 MEDIUMINT UNSIGNED NOT NULL,
    PRIMARY KEY (map_id,keystone_level),
    UNIQUE KEY (loot_template_id),
    UNIQUE KEY (ref_loot_id_1),
    UNIQUE KEY (ref_loot_id_2)
) ENGINE=MEMORY;

INSERT INTO tmp_keystone_reward_pools
    (map_id,dungeon_name,keystone_level,loot_template_id,ref_loot_id_1,ref_loot_id_2)
SELECT m.map_id,m.dungeon_name,l.keystone_level,
       16000099 + m.dungeon_index * 5 + (l.keystone_level - 11),
       16001198 + (m.dungeon_index * 5 + (l.keystone_level - 11)) * 2,
       16001199 + (m.dungeon_index * 5 + (l.keystone_level - 11)) * 2
FROM tmp_keystone_reward_maps m
CROSS JOIN tmp_keystone_reward_levels l;

-- Map each new tier item back to the original dungeon's source item.
-- The +2 reward rows are the authoritative map_id/original_entry catalogue.
INSERT INTO keystone_dungeon_reward_loot_map
    (map_id,dungeon_name,keystone_level,loot_template_id)
SELECT map_id,dungeon_name,keystone_level,loot_template_id
FROM tmp_keystone_reward_pools
ON DUPLICATE KEY UPDATE
    dungeon_name=VALUES(dungeon_name),
    loot_template_id=VALUES(loot_template_id);

INSERT INTO keystone_dungeon_reward_item
    (map_id,dungeon_name,keystone_level,original_entry,item_entry,loot_template_id)
SELECT base.map_id,base.dungeon_name,l.keystone_level,
       base.original_entry,tier_item.entry,p.loot_template_id
FROM keystone_dungeon_reward_item base
JOIN item_template original_item
  ON original_item.entry = base.original_entry
JOIN tmp_keystone_reward_levels l
JOIN item_template tier_item
  ON tier_item.name = CONCAT(original_item.name,
       ' Mythic Keystone +', l.keystone_level, ' - Pars-WoW')
 AND tier_item.ItemLevel = l.expected_item_level
JOIN tmp_keystone_reward_pools p
  ON p.map_id = base.map_id
 AND p.keystone_level = l.keystone_level
WHERE base.keystone_level = 2
ON DUPLICATE KEY UPDATE
    dungeon_name=VALUES(dungeon_name),
    item_entry=VALUES(item_entry),
    loot_template_id=VALUES(loot_template_id);

-- Rebuild only this migration's reserved loot IDs.
DELETE FROM gameobject_loot_template
WHERE entry BETWEEN 16000099 AND 16000153;
DELETE FROM reference_loot_template
WHERE entry BETWEEN 16001198 AND 16001307;

INSERT INTO gameobject_loot_template
    (entry,item,ChanceOrQuestChance,lootmode,groupid,mincountOrRef,maxcount)
SELECT loot_template_id,ref_loot_id_1,100,1,0,-ref_loot_id_1,1
FROM tmp_keystone_reward_pools;

INSERT INTO gameobject_loot_template
    (entry,item,ChanceOrQuestChance,lootmode,groupid,mincountOrRef,maxcount)
SELECT loot_template_id,ref_loot_id_2,50,1,0,-ref_loot_id_2,1
FROM tmp_keystone_reward_pools;

INSERT INTO reference_loot_template
    (entry,item,ChanceOrQuestChance,lootmode,groupid,mincountOrRef,maxcount)
SELECT p.ref_loot_id_1,r.item_entry,0,1,1,1,1
FROM tmp_keystone_reward_pools p
JOIN keystone_dungeon_reward_item r
  ON r.map_id=p.map_id AND r.keystone_level=p.keystone_level;

INSERT INTO reference_loot_template
    (entry,item,ChanceOrQuestChance,lootmode,groupid,mincountOrRef,maxcount)
SELECT p.ref_loot_id_2,r.item_entry,0,1,1,1,1
FROM tmp_keystone_reward_pools p
JOIN keystone_dungeon_reward_item r
  ON r.map_id=p.map_id AND r.keystone_level=p.keystone_level;

-- --------------------------------------------------------------------------
-- 4) Verification. Expected: 307 items per tier, 55 pools, 5 vendors with
--    307 vendor rows each, and 307 items in each map/tier reward pool.
-- --------------------------------------------------------------------------

SELECT keystone_level,COUNT(*) AS mapped_items,
       COUNT(DISTINCT map_id) AS dungeon_count,
       MIN(item_entry) AS first_item,MAX(item_entry) AS last_item
FROM keystone_dungeon_reward_item
WHERE keystone_level BETWEEN 11 AND 15
GROUP BY keystone_level
ORDER BY keystone_level;

SELECT COUNT(*) AS new_reward_pools
FROM keystone_dungeon_reward_loot_map
WHERE keystone_level BETWEEN 11 AND 15;

SELECT entry AS vendor_entry,name,subname
FROM creature_template
WHERE entry BETWEEN 61010 AND 61014
ORDER BY entry;

SELECT entry AS vendor_entry,COUNT(*) AS vendor_item_count
FROM npc_vendor
WHERE entry BETWEEN 61010 AND 61014
GROUP BY entry
ORDER BY entry;

SELECT entry AS loot_template_id,
       COUNT(*) AS reference_rolls,
       SUM(groupid=0) AS independent_rolls,
       SUM(groupid<>0) AS incorrectly_grouped_rolls
FROM gameobject_loot_template
WHERE entry BETWEEN 16000099 AND 16000153
GROUP BY entry
ORDER BY entry;

DROP TEMPORARY TABLE IF EXISTS tmp_keystone_reward_pools;
DROP TEMPORARY TABLE IF EXISTS tmp_keystone_reward_levels;
DROP TEMPORARY TABLE IF EXISTS tmp_keystone_reward_maps;
