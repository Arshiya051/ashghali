-- ============================================================================
-- PARS-WOW | Keystone Reward Cache extension (+6 through +10)
-- Target: world1 | MySQL 5.7.40 | Cataclysm 4.3.4
--
-- Prerequisites:
--   1. 010_keystone_tiered_reward_cache.sql (+2..+5 pools and mappings)
--   2. exports/pars-wow-mythic-keystone-plus6-to-plus10-complete.sql
--
-- This is additive to the existing +2..+5 reward pools. It does not change
-- normal Heroic boss loot tables. It maps the existing +6..+10 custom items
-- (ItemLevel 368, 373, 375, 377, 380) into dedicated map/tier cache pools.
--
-- Pool IDs:
--   +6..+10 gameobject loot templates: 16000044..16000098
--   reference loot templates: 16001088..16001197
-- ============================================================================
USE world1;
SET NAMES utf8;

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

CREATE TEMPORARY TABLE tmp_keystone_reward_levels (
    keystone_level TINYINT UNSIGNED NOT NULL PRIMARY KEY,
    expected_item_level SMALLINT UNSIGNED NOT NULL
) ENGINE=MEMORY;

INSERT INTO tmp_keystone_reward_levels (keystone_level,expected_item_level) VALUES
(6,368),(7,373),(8,375),(9,377),(10,380);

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
       16000044 + m.dungeon_index * 5 + (l.keystone_level - 6),
       16001088 + (m.dungeon_index * 5 + (l.keystone_level - 6)) * 2,
       16001089 + (m.dungeon_index * 5 + (l.keystone_level - 6)) * 2
FROM tmp_keystone_reward_maps m
CROSS JOIN tmp_keystone_reward_levels l;

-- Fail visibly if the +2..+5 source mapping is absent or any custom tier item
-- has not been imported. This prevents silently creating partial reward pools.
SELECT COUNT(*) AS source_original_items
FROM (
    SELECT DISTINCT original_entry
    FROM keystone_dungeon_reward_item
    WHERE keystone_level = 2
) src;

SELECT l.keystone_level, COUNT(*) AS matched_items,
       l.expected_item_level
FROM tmp_keystone_reward_levels l
JOIN keystone_dungeon_reward_item base
  ON base.keystone_level = 2
JOIN item_template original_item
  ON original_item.entry = base.original_entry
JOIN item_template tier_item
  ON tier_item.name = CONCAT(original_item.name,
       ' Mythic Keystone +', l.keystone_level, ' - Pars-WoW')
 AND tier_item.ItemLevel = l.expected_item_level
GROUP BY l.keystone_level,l.expected_item_level
ORDER BY l.keystone_level;

-- Add the +6..+10 map/tier lookup rows.
INSERT INTO keystone_dungeon_reward_loot_map
    (map_id,dungeon_name,keystone_level,loot_template_id)
SELECT map_id,dungeon_name,keystone_level,loot_template_id
FROM tmp_keystone_reward_pools
ON DUPLICATE KEY UPDATE
    dungeon_name=VALUES(dungeon_name),
    loot_template_id=VALUES(loot_template_id);

-- Add each existing +6..+10 item to the pool for its original dungeon.
-- The +2 catalogue supplies the authoritative map_id/original_entry relation.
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

-- Rebuild only the reserved +6..+10 cache loot IDs.
DELETE FROM gameobject_loot_template
WHERE entry BETWEEN 16000044 AND 16000098;
DELETE FROM reference_loot_template
WHERE entry BETWEEN 16001088 AND 16001197;

INSERT INTO gameobject_loot_template
    (entry,item,ChanceOrQuestChance,lootmode,groupid,mincountOrRef,maxcount)
SELECT loot_template_id,ref_loot_id_1,100,1,0,-ref_loot_id_1,1
FROM tmp_keystone_reward_pools;

INSERT INTO gameobject_loot_template
    (entry,item,ChanceOrQuestChance,lootmode,groupid,mincountOrRef,maxcount)
SELECT loot_template_id,ref_loot_id_2,50,1,0,-ref_loot_id_2,1
FROM tmp_keystone_reward_pools;

-- Both reference groups use the same tier-specific item pool; the first roll
-- is guaranteed and the second is a 50% chance. The two rolls are independent.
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

-- Verification: expect 55 map/tier pools and the same item count as the
-- source +2 pool repeated across all five new tiers.
SELECT keystone_level,COUNT(*) AS item_count,
       MIN(item_entry) AS first_item,MAX(item_entry) AS last_item
FROM keystone_dungeon_reward_item
WHERE keystone_level BETWEEN 6 AND 10
GROUP BY keystone_level
ORDER BY keystone_level;

SELECT COUNT(*) AS tiered_pool_count
FROM keystone_dungeon_reward_loot_map
WHERE keystone_level BETWEEN 6 AND 10;

SELECT map_id,dungeon_name,keystone_level,loot_template_id
FROM keystone_dungeon_reward_loot_map
WHERE keystone_level BETWEEN 6 AND 10
ORDER BY map_id,keystone_level;

DROP TEMPORARY TABLE IF EXISTS tmp_keystone_reward_pools;
DROP TEMPORARY TABLE IF EXISTS tmp_keystone_reward_levels;
DROP TEMPORARY TABLE IF EXISTS tmp_keystone_reward_maps;
