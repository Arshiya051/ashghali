-- ============================================================================
-- PARS-WOW | Keystone +16 through +25 gear, physical keys, vendors and chests
-- Cataclysm 4.3.4 | MySQL 5.7.40 | Target: world1
--
-- Adds 307 equipment items per tier, 10 dedicated vendor NPCs, +21..+25
-- physical Keystone items for all 14 catalog dungeons, and 110 reward pools
-- (11 supported reward dungeons x 10 tiers).
--
-- Stat bonuses are cumulative over the original source item:
-- +16 25%, +17 27%, +18 29%, +19 31%, +20 33%,
-- +21 34%, +22 36%, +23 37%, +24 42%, +25 47%.
-- Each tier is recalculated from original_entry (not rounded prior-tier data).
--
-- Existing +2..+20 physical Keystone IDs are preserved. +21..+25 use the
-- appended range 1007267..1007336. Existing +2..+15 reward pools are untouched.
-- Re-running this file is safe; only the new reserved ranges are rebuilt.
-- ============================================================================
USE world1;
SET NAMES utf8;

-- --------------------------------------------------------------------------
-- 1) Generate the 10 equipment tiers from the verified +15 templates.
-- --------------------------------------------------------------------------
DROP TEMPORARY TABLE IF EXISTS tmp_keystone_plus15_items;
CREATE TEMPORARY TABLE tmp_keystone_plus15_items LIKE item_template;

-- +16: ItemLevel 400, +25% over original source stats.
DELETE FROM tmp_keystone_plus15_items;
INSERT INTO tmp_keystone_plus15_items SELECT * FROM item_template WHERE entry BETWEEN 1113000 AND 1113306;
UPDATE tmp_keystone_plus15_items t
JOIN keystone_dungeon_reward_item r ON r.item_entry=t.entry AND r.keystone_level=15
JOIN item_template original_item ON original_item.entry=r.original_entry
SET t.entry=t.entry+1000,
    t.name=REPLACE(t.name,'Mythic Keystone +15','Mythic Keystone +16'),
    t.ItemLevel=400,
    t.stat_value1=ROUND(original_item.stat_value1 * 1.25),
    t.stat_value2=ROUND(original_item.stat_value2 * 1.25),
    t.stat_value3=ROUND(original_item.stat_value3 * 1.25),
    t.stat_value4=ROUND(original_item.stat_value4 * 1.25),
    t.stat_value5=ROUND(original_item.stat_value5 * 1.25),
    t.stat_value6=ROUND(original_item.stat_value6 * 1.25),
    t.stat_value7=ROUND(original_item.stat_value7 * 1.25),
    t.stat_value8=ROUND(original_item.stat_value8 * 1.25),
    t.stat_value9=ROUND(original_item.stat_value9 * 1.25),
    t.stat_value10=ROUND(original_item.stat_value10 * 1.25);
INSERT INTO item_template SELECT * FROM tmp_keystone_plus15_items
ON DUPLICATE KEY UPDATE name=VALUES(name), ItemLevel=VALUES(ItemLevel),
    stat_value1=VALUES(stat_value1),
    stat_value2=VALUES(stat_value2),
    stat_value3=VALUES(stat_value3),
    stat_value4=VALUES(stat_value4),
    stat_value5=VALUES(stat_value5),
    stat_value6=VALUES(stat_value6),
    stat_value7=VALUES(stat_value7),
    stat_value8=VALUES(stat_value8),
    stat_value9=VALUES(stat_value9),
    stat_value10=VALUES(stat_value10);

-- +17: ItemLevel 405, +27% over original source stats.
DELETE FROM tmp_keystone_plus15_items;
INSERT INTO tmp_keystone_plus15_items SELECT * FROM item_template WHERE entry BETWEEN 1113000 AND 1113306;
UPDATE tmp_keystone_plus15_items t
JOIN keystone_dungeon_reward_item r ON r.item_entry=t.entry AND r.keystone_level=15
JOIN item_template original_item ON original_item.entry=r.original_entry
SET t.entry=t.entry+2000,
    t.name=REPLACE(t.name,'Mythic Keystone +15','Mythic Keystone +17'),
    t.ItemLevel=405,
    t.stat_value1=ROUND(original_item.stat_value1 * 1.27),
    t.stat_value2=ROUND(original_item.stat_value2 * 1.27),
    t.stat_value3=ROUND(original_item.stat_value3 * 1.27),
    t.stat_value4=ROUND(original_item.stat_value4 * 1.27),
    t.stat_value5=ROUND(original_item.stat_value5 * 1.27),
    t.stat_value6=ROUND(original_item.stat_value6 * 1.27),
    t.stat_value7=ROUND(original_item.stat_value7 * 1.27),
    t.stat_value8=ROUND(original_item.stat_value8 * 1.27),
    t.stat_value9=ROUND(original_item.stat_value9 * 1.27),
    t.stat_value10=ROUND(original_item.stat_value10 * 1.27);
INSERT INTO item_template SELECT * FROM tmp_keystone_plus15_items
ON DUPLICATE KEY UPDATE name=VALUES(name), ItemLevel=VALUES(ItemLevel),
    stat_value1=VALUES(stat_value1),
    stat_value2=VALUES(stat_value2),
    stat_value3=VALUES(stat_value3),
    stat_value4=VALUES(stat_value4),
    stat_value5=VALUES(stat_value5),
    stat_value6=VALUES(stat_value6),
    stat_value7=VALUES(stat_value7),
    stat_value8=VALUES(stat_value8),
    stat_value9=VALUES(stat_value9),
    stat_value10=VALUES(stat_value10);

-- +18: ItemLevel 410, +29% over original source stats.
DELETE FROM tmp_keystone_plus15_items;
INSERT INTO tmp_keystone_plus15_items SELECT * FROM item_template WHERE entry BETWEEN 1113000 AND 1113306;
UPDATE tmp_keystone_plus15_items t
JOIN keystone_dungeon_reward_item r ON r.item_entry=t.entry AND r.keystone_level=15
JOIN item_template original_item ON original_item.entry=r.original_entry
SET t.entry=t.entry+3000,
    t.name=REPLACE(t.name,'Mythic Keystone +15','Mythic Keystone +18'),
    t.ItemLevel=410,
    t.stat_value1=ROUND(original_item.stat_value1 * 1.29),
    t.stat_value2=ROUND(original_item.stat_value2 * 1.29),
    t.stat_value3=ROUND(original_item.stat_value3 * 1.29),
    t.stat_value4=ROUND(original_item.stat_value4 * 1.29),
    t.stat_value5=ROUND(original_item.stat_value5 * 1.29),
    t.stat_value6=ROUND(original_item.stat_value6 * 1.29),
    t.stat_value7=ROUND(original_item.stat_value7 * 1.29),
    t.stat_value8=ROUND(original_item.stat_value8 * 1.29),
    t.stat_value9=ROUND(original_item.stat_value9 * 1.29),
    t.stat_value10=ROUND(original_item.stat_value10 * 1.29);
INSERT INTO item_template SELECT * FROM tmp_keystone_plus15_items
ON DUPLICATE KEY UPDATE name=VALUES(name), ItemLevel=VALUES(ItemLevel),
    stat_value1=VALUES(stat_value1),
    stat_value2=VALUES(stat_value2),
    stat_value3=VALUES(stat_value3),
    stat_value4=VALUES(stat_value4),
    stat_value5=VALUES(stat_value5),
    stat_value6=VALUES(stat_value6),
    stat_value7=VALUES(stat_value7),
    stat_value8=VALUES(stat_value8),
    stat_value9=VALUES(stat_value9),
    stat_value10=VALUES(stat_value10);

-- +19: ItemLevel 415, +31% over original source stats.
DELETE FROM tmp_keystone_plus15_items;
INSERT INTO tmp_keystone_plus15_items SELECT * FROM item_template WHERE entry BETWEEN 1113000 AND 1113306;
UPDATE tmp_keystone_plus15_items t
JOIN keystone_dungeon_reward_item r ON r.item_entry=t.entry AND r.keystone_level=15
JOIN item_template original_item ON original_item.entry=r.original_entry
SET t.entry=t.entry+4000,
    t.name=REPLACE(t.name,'Mythic Keystone +15','Mythic Keystone +19'),
    t.ItemLevel=415,
    t.stat_value1=ROUND(original_item.stat_value1 * 1.31),
    t.stat_value2=ROUND(original_item.stat_value2 * 1.31),
    t.stat_value3=ROUND(original_item.stat_value3 * 1.31),
    t.stat_value4=ROUND(original_item.stat_value4 * 1.31),
    t.stat_value5=ROUND(original_item.stat_value5 * 1.31),
    t.stat_value6=ROUND(original_item.stat_value6 * 1.31),
    t.stat_value7=ROUND(original_item.stat_value7 * 1.31),
    t.stat_value8=ROUND(original_item.stat_value8 * 1.31),
    t.stat_value9=ROUND(original_item.stat_value9 * 1.31),
    t.stat_value10=ROUND(original_item.stat_value10 * 1.31);
INSERT INTO item_template SELECT * FROM tmp_keystone_plus15_items
ON DUPLICATE KEY UPDATE name=VALUES(name), ItemLevel=VALUES(ItemLevel),
    stat_value1=VALUES(stat_value1),
    stat_value2=VALUES(stat_value2),
    stat_value3=VALUES(stat_value3),
    stat_value4=VALUES(stat_value4),
    stat_value5=VALUES(stat_value5),
    stat_value6=VALUES(stat_value6),
    stat_value7=VALUES(stat_value7),
    stat_value8=VALUES(stat_value8),
    stat_value9=VALUES(stat_value9),
    stat_value10=VALUES(stat_value10);

-- +20: ItemLevel 420, +33% over original source stats.
DELETE FROM tmp_keystone_plus15_items;
INSERT INTO tmp_keystone_plus15_items SELECT * FROM item_template WHERE entry BETWEEN 1113000 AND 1113306;
UPDATE tmp_keystone_plus15_items t
JOIN keystone_dungeon_reward_item r ON r.item_entry=t.entry AND r.keystone_level=15
JOIN item_template original_item ON original_item.entry=r.original_entry
SET t.entry=t.entry+5000,
    t.name=REPLACE(t.name,'Mythic Keystone +15','Mythic Keystone +20'),
    t.ItemLevel=420,
    t.stat_value1=ROUND(original_item.stat_value1 * 1.33),
    t.stat_value2=ROUND(original_item.stat_value2 * 1.33),
    t.stat_value3=ROUND(original_item.stat_value3 * 1.33),
    t.stat_value4=ROUND(original_item.stat_value4 * 1.33),
    t.stat_value5=ROUND(original_item.stat_value5 * 1.33),
    t.stat_value6=ROUND(original_item.stat_value6 * 1.33),
    t.stat_value7=ROUND(original_item.stat_value7 * 1.33),
    t.stat_value8=ROUND(original_item.stat_value8 * 1.33),
    t.stat_value9=ROUND(original_item.stat_value9 * 1.33),
    t.stat_value10=ROUND(original_item.stat_value10 * 1.33);
INSERT INTO item_template SELECT * FROM tmp_keystone_plus15_items
ON DUPLICATE KEY UPDATE name=VALUES(name), ItemLevel=VALUES(ItemLevel),
    stat_value1=VALUES(stat_value1),
    stat_value2=VALUES(stat_value2),
    stat_value3=VALUES(stat_value3),
    stat_value4=VALUES(stat_value4),
    stat_value5=VALUES(stat_value5),
    stat_value6=VALUES(stat_value6),
    stat_value7=VALUES(stat_value7),
    stat_value8=VALUES(stat_value8),
    stat_value9=VALUES(stat_value9),
    stat_value10=VALUES(stat_value10);

-- +21: ItemLevel 425, +34% over original source stats.
DELETE FROM tmp_keystone_plus15_items;
INSERT INTO tmp_keystone_plus15_items SELECT * FROM item_template WHERE entry BETWEEN 1113000 AND 1113306;
UPDATE tmp_keystone_plus15_items t
JOIN keystone_dungeon_reward_item r ON r.item_entry=t.entry AND r.keystone_level=15
JOIN item_template original_item ON original_item.entry=r.original_entry
SET t.entry=t.entry+6000,
    t.name=REPLACE(t.name,'Mythic Keystone +15','Mythic Keystone +21'),
    t.ItemLevel=425,
    t.stat_value1=ROUND(original_item.stat_value1 * 1.34),
    t.stat_value2=ROUND(original_item.stat_value2 * 1.34),
    t.stat_value3=ROUND(original_item.stat_value3 * 1.34),
    t.stat_value4=ROUND(original_item.stat_value4 * 1.34),
    t.stat_value5=ROUND(original_item.stat_value5 * 1.34),
    t.stat_value6=ROUND(original_item.stat_value6 * 1.34),
    t.stat_value7=ROUND(original_item.stat_value7 * 1.34),
    t.stat_value8=ROUND(original_item.stat_value8 * 1.34),
    t.stat_value9=ROUND(original_item.stat_value9 * 1.34),
    t.stat_value10=ROUND(original_item.stat_value10 * 1.34);
INSERT INTO item_template SELECT * FROM tmp_keystone_plus15_items
ON DUPLICATE KEY UPDATE name=VALUES(name), ItemLevel=VALUES(ItemLevel),
    stat_value1=VALUES(stat_value1),
    stat_value2=VALUES(stat_value2),
    stat_value3=VALUES(stat_value3),
    stat_value4=VALUES(stat_value4),
    stat_value5=VALUES(stat_value5),
    stat_value6=VALUES(stat_value6),
    stat_value7=VALUES(stat_value7),
    stat_value8=VALUES(stat_value8),
    stat_value9=VALUES(stat_value9),
    stat_value10=VALUES(stat_value10);

-- +22: ItemLevel 430, +36% over original source stats.
DELETE FROM tmp_keystone_plus15_items;
INSERT INTO tmp_keystone_plus15_items SELECT * FROM item_template WHERE entry BETWEEN 1113000 AND 1113306;
UPDATE tmp_keystone_plus15_items t
JOIN keystone_dungeon_reward_item r ON r.item_entry=t.entry AND r.keystone_level=15
JOIN item_template original_item ON original_item.entry=r.original_entry
SET t.entry=t.entry+7000,
    t.name=REPLACE(t.name,'Mythic Keystone +15','Mythic Keystone +22'),
    t.ItemLevel=430,
    t.stat_value1=ROUND(original_item.stat_value1 * 1.36),
    t.stat_value2=ROUND(original_item.stat_value2 * 1.36),
    t.stat_value3=ROUND(original_item.stat_value3 * 1.36),
    t.stat_value4=ROUND(original_item.stat_value4 * 1.36),
    t.stat_value5=ROUND(original_item.stat_value5 * 1.36),
    t.stat_value6=ROUND(original_item.stat_value6 * 1.36),
    t.stat_value7=ROUND(original_item.stat_value7 * 1.36),
    t.stat_value8=ROUND(original_item.stat_value8 * 1.36),
    t.stat_value9=ROUND(original_item.stat_value9 * 1.36),
    t.stat_value10=ROUND(original_item.stat_value10 * 1.36);
INSERT INTO item_template SELECT * FROM tmp_keystone_plus15_items
ON DUPLICATE KEY UPDATE name=VALUES(name), ItemLevel=VALUES(ItemLevel),
    stat_value1=VALUES(stat_value1),
    stat_value2=VALUES(stat_value2),
    stat_value3=VALUES(stat_value3),
    stat_value4=VALUES(stat_value4),
    stat_value5=VALUES(stat_value5),
    stat_value6=VALUES(stat_value6),
    stat_value7=VALUES(stat_value7),
    stat_value8=VALUES(stat_value8),
    stat_value9=VALUES(stat_value9),
    stat_value10=VALUES(stat_value10);

-- +23: ItemLevel 435, +37% over original source stats.
DELETE FROM tmp_keystone_plus15_items;
INSERT INTO tmp_keystone_plus15_items SELECT * FROM item_template WHERE entry BETWEEN 1113000 AND 1113306;
UPDATE tmp_keystone_plus15_items t
JOIN keystone_dungeon_reward_item r ON r.item_entry=t.entry AND r.keystone_level=15
JOIN item_template original_item ON original_item.entry=r.original_entry
SET t.entry=t.entry+8000,
    t.name=REPLACE(t.name,'Mythic Keystone +15','Mythic Keystone +23'),
    t.ItemLevel=435,
    t.stat_value1=ROUND(original_item.stat_value1 * 1.37),
    t.stat_value2=ROUND(original_item.stat_value2 * 1.37),
    t.stat_value3=ROUND(original_item.stat_value3 * 1.37),
    t.stat_value4=ROUND(original_item.stat_value4 * 1.37),
    t.stat_value5=ROUND(original_item.stat_value5 * 1.37),
    t.stat_value6=ROUND(original_item.stat_value6 * 1.37),
    t.stat_value7=ROUND(original_item.stat_value7 * 1.37),
    t.stat_value8=ROUND(original_item.stat_value8 * 1.37),
    t.stat_value9=ROUND(original_item.stat_value9 * 1.37),
    t.stat_value10=ROUND(original_item.stat_value10 * 1.37);
INSERT INTO item_template SELECT * FROM tmp_keystone_plus15_items
ON DUPLICATE KEY UPDATE name=VALUES(name), ItemLevel=VALUES(ItemLevel),
    stat_value1=VALUES(stat_value1),
    stat_value2=VALUES(stat_value2),
    stat_value3=VALUES(stat_value3),
    stat_value4=VALUES(stat_value4),
    stat_value5=VALUES(stat_value5),
    stat_value6=VALUES(stat_value6),
    stat_value7=VALUES(stat_value7),
    stat_value8=VALUES(stat_value8),
    stat_value9=VALUES(stat_value9),
    stat_value10=VALUES(stat_value10);

-- +24: ItemLevel 440, +42% over original source stats.
DELETE FROM tmp_keystone_plus15_items;
INSERT INTO tmp_keystone_plus15_items SELECT * FROM item_template WHERE entry BETWEEN 1113000 AND 1113306;
UPDATE tmp_keystone_plus15_items t
JOIN keystone_dungeon_reward_item r ON r.item_entry=t.entry AND r.keystone_level=15
JOIN item_template original_item ON original_item.entry=r.original_entry
SET t.entry=t.entry+9000,
    t.name=REPLACE(t.name,'Mythic Keystone +15','Mythic Keystone +24'),
    t.ItemLevel=440,
    t.stat_value1=ROUND(original_item.stat_value1 * 1.42),
    t.stat_value2=ROUND(original_item.stat_value2 * 1.42),
    t.stat_value3=ROUND(original_item.stat_value3 * 1.42),
    t.stat_value4=ROUND(original_item.stat_value4 * 1.42),
    t.stat_value5=ROUND(original_item.stat_value5 * 1.42),
    t.stat_value6=ROUND(original_item.stat_value6 * 1.42),
    t.stat_value7=ROUND(original_item.stat_value7 * 1.42),
    t.stat_value8=ROUND(original_item.stat_value8 * 1.42),
    t.stat_value9=ROUND(original_item.stat_value9 * 1.42),
    t.stat_value10=ROUND(original_item.stat_value10 * 1.42);
INSERT INTO item_template SELECT * FROM tmp_keystone_plus15_items
ON DUPLICATE KEY UPDATE name=VALUES(name), ItemLevel=VALUES(ItemLevel),
    stat_value1=VALUES(stat_value1),
    stat_value2=VALUES(stat_value2),
    stat_value3=VALUES(stat_value3),
    stat_value4=VALUES(stat_value4),
    stat_value5=VALUES(stat_value5),
    stat_value6=VALUES(stat_value6),
    stat_value7=VALUES(stat_value7),
    stat_value8=VALUES(stat_value8),
    stat_value9=VALUES(stat_value9),
    stat_value10=VALUES(stat_value10);

-- +25: ItemLevel 450, +47% over original source stats.
DELETE FROM tmp_keystone_plus15_items;
INSERT INTO tmp_keystone_plus15_items SELECT * FROM item_template WHERE entry BETWEEN 1113000 AND 1113306;
UPDATE tmp_keystone_plus15_items t
JOIN keystone_dungeon_reward_item r ON r.item_entry=t.entry AND r.keystone_level=15
JOIN item_template original_item ON original_item.entry=r.original_entry
SET t.entry=t.entry+10000,
    t.name=REPLACE(t.name,'Mythic Keystone +15','Mythic Keystone +25'),
    t.ItemLevel=450,
    t.stat_value1=ROUND(original_item.stat_value1 * 1.47),
    t.stat_value2=ROUND(original_item.stat_value2 * 1.47),
    t.stat_value3=ROUND(original_item.stat_value3 * 1.47),
    t.stat_value4=ROUND(original_item.stat_value4 * 1.47),
    t.stat_value5=ROUND(original_item.stat_value5 * 1.47),
    t.stat_value6=ROUND(original_item.stat_value6 * 1.47),
    t.stat_value7=ROUND(original_item.stat_value7 * 1.47),
    t.stat_value8=ROUND(original_item.stat_value8 * 1.47),
    t.stat_value9=ROUND(original_item.stat_value9 * 1.47),
    t.stat_value10=ROUND(original_item.stat_value10 * 1.47);
INSERT INTO item_template SELECT * FROM tmp_keystone_plus15_items
ON DUPLICATE KEY UPDATE name=VALUES(name), ItemLevel=VALUES(ItemLevel),
    stat_value1=VALUES(stat_value1),
    stat_value2=VALUES(stat_value2),
    stat_value3=VALUES(stat_value3),
    stat_value4=VALUES(stat_value4),
    stat_value5=VALUES(stat_value5),
    stat_value6=VALUES(stat_value6),
    stat_value7=VALUES(stat_value7),
    stat_value8=VALUES(stat_value8),
    stat_value9=VALUES(stat_value9),
    stat_value10=VALUES(stat_value10);

DROP TEMPORARY TABLE IF EXISTS tmp_keystone_plus15_items;

-- --------------------------------------------------------------------------
-- 2) Create dedicated equipment vendors 61015..61024 from the established
--    vendor template 61000. Each vendor receives the 307 items for its tier.
-- --------------------------------------------------------------------------
DROP TEMPORARY TABLE IF EXISTS tmp_keystone_vendor_template;
CREATE TEMPORARY TABLE tmp_keystone_vendor_template LIKE creature_template;

DELETE FROM tmp_keystone_vendor_template;
INSERT INTO tmp_keystone_vendor_template SELECT * FROM creature_template WHERE entry=61000 LIMIT 1;
UPDATE tmp_keystone_vendor_template SET entry=61015, name='Pars-WoW Mythic Keystone +16 Vendor', subname='Mythic Dungeon Equipment';
INSERT INTO creature_template SELECT * FROM tmp_keystone_vendor_template
ON DUPLICATE KEY UPDATE name=VALUES(name), subname=VALUES(subname);
INSERT IGNORE INTO npc_vendor (entry,slot,item,maxcount,incrtime,ExtendedCost,type)
SELECT 61015,0,entry,0,0,0,1 FROM item_template WHERE entry BETWEEN 1114000 AND 1114306 ORDER BY entry;

DELETE FROM tmp_keystone_vendor_template;
INSERT INTO tmp_keystone_vendor_template SELECT * FROM creature_template WHERE entry=61000 LIMIT 1;
UPDATE tmp_keystone_vendor_template SET entry=61016, name='Pars-WoW Mythic Keystone +17 Vendor', subname='Mythic Dungeon Equipment';
INSERT INTO creature_template SELECT * FROM tmp_keystone_vendor_template
ON DUPLICATE KEY UPDATE name=VALUES(name), subname=VALUES(subname);
INSERT IGNORE INTO npc_vendor (entry,slot,item,maxcount,incrtime,ExtendedCost,type)
SELECT 61016,0,entry,0,0,0,1 FROM item_template WHERE entry BETWEEN 1115000 AND 1115306 ORDER BY entry;

DELETE FROM tmp_keystone_vendor_template;
INSERT INTO tmp_keystone_vendor_template SELECT * FROM creature_template WHERE entry=61000 LIMIT 1;
UPDATE tmp_keystone_vendor_template SET entry=61017, name='Pars-WoW Mythic Keystone +18 Vendor', subname='Mythic Dungeon Equipment';
INSERT INTO creature_template SELECT * FROM tmp_keystone_vendor_template
ON DUPLICATE KEY UPDATE name=VALUES(name), subname=VALUES(subname);
INSERT IGNORE INTO npc_vendor (entry,slot,item,maxcount,incrtime,ExtendedCost,type)
SELECT 61017,0,entry,0,0,0,1 FROM item_template WHERE entry BETWEEN 1116000 AND 1116306 ORDER BY entry;

DELETE FROM tmp_keystone_vendor_template;
INSERT INTO tmp_keystone_vendor_template SELECT * FROM creature_template WHERE entry=61000 LIMIT 1;
UPDATE tmp_keystone_vendor_template SET entry=61018, name='Pars-WoW Mythic Keystone +19 Vendor', subname='Mythic Dungeon Equipment';
INSERT INTO creature_template SELECT * FROM tmp_keystone_vendor_template
ON DUPLICATE KEY UPDATE name=VALUES(name), subname=VALUES(subname);
INSERT IGNORE INTO npc_vendor (entry,slot,item,maxcount,incrtime,ExtendedCost,type)
SELECT 61018,0,entry,0,0,0,1 FROM item_template WHERE entry BETWEEN 1117000 AND 1117306 ORDER BY entry;

DELETE FROM tmp_keystone_vendor_template;
INSERT INTO tmp_keystone_vendor_template SELECT * FROM creature_template WHERE entry=61000 LIMIT 1;
UPDATE tmp_keystone_vendor_template SET entry=61019, name='Pars-WoW Mythic Keystone +20 Vendor', subname='Mythic Dungeon Equipment';
INSERT INTO creature_template SELECT * FROM tmp_keystone_vendor_template
ON DUPLICATE KEY UPDATE name=VALUES(name), subname=VALUES(subname);
INSERT IGNORE INTO npc_vendor (entry,slot,item,maxcount,incrtime,ExtendedCost,type)
SELECT 61019,0,entry,0,0,0,1 FROM item_template WHERE entry BETWEEN 1118000 AND 1118306 ORDER BY entry;

DELETE FROM tmp_keystone_vendor_template;
INSERT INTO tmp_keystone_vendor_template SELECT * FROM creature_template WHERE entry=61000 LIMIT 1;
UPDATE tmp_keystone_vendor_template SET entry=61020, name='Pars-WoW Mythic Keystone +21 Vendor', subname='Mythic Dungeon Equipment';
INSERT INTO creature_template SELECT * FROM tmp_keystone_vendor_template
ON DUPLICATE KEY UPDATE name=VALUES(name), subname=VALUES(subname);
INSERT IGNORE INTO npc_vendor (entry,slot,item,maxcount,incrtime,ExtendedCost,type)
SELECT 61020,0,entry,0,0,0,1 FROM item_template WHERE entry BETWEEN 1119000 AND 1119306 ORDER BY entry;

DELETE FROM tmp_keystone_vendor_template;
INSERT INTO tmp_keystone_vendor_template SELECT * FROM creature_template WHERE entry=61000 LIMIT 1;
UPDATE tmp_keystone_vendor_template SET entry=61021, name='Pars-WoW Mythic Keystone +22 Vendor', subname='Mythic Dungeon Equipment';
INSERT INTO creature_template SELECT * FROM tmp_keystone_vendor_template
ON DUPLICATE KEY UPDATE name=VALUES(name), subname=VALUES(subname);
INSERT IGNORE INTO npc_vendor (entry,slot,item,maxcount,incrtime,ExtendedCost,type)
SELECT 61021,0,entry,0,0,0,1 FROM item_template WHERE entry BETWEEN 1120000 AND 1120306 ORDER BY entry;

DELETE FROM tmp_keystone_vendor_template;
INSERT INTO tmp_keystone_vendor_template SELECT * FROM creature_template WHERE entry=61000 LIMIT 1;
UPDATE tmp_keystone_vendor_template SET entry=61022, name='Pars-WoW Mythic Keystone +23 Vendor', subname='Mythic Dungeon Equipment';
INSERT INTO creature_template SELECT * FROM tmp_keystone_vendor_template
ON DUPLICATE KEY UPDATE name=VALUES(name), subname=VALUES(subname);
INSERT IGNORE INTO npc_vendor (entry,slot,item,maxcount,incrtime,ExtendedCost,type)
SELECT 61022,0,entry,0,0,0,1 FROM item_template WHERE entry BETWEEN 1121000 AND 1121306 ORDER BY entry;

DELETE FROM tmp_keystone_vendor_template;
INSERT INTO tmp_keystone_vendor_template SELECT * FROM creature_template WHERE entry=61000 LIMIT 1;
UPDATE tmp_keystone_vendor_template SET entry=61023, name='Pars-WoW Mythic Keystone +24 Vendor', subname='Mythic Dungeon Equipment';
INSERT INTO creature_template SELECT * FROM tmp_keystone_vendor_template
ON DUPLICATE KEY UPDATE name=VALUES(name), subname=VALUES(subname);
INSERT IGNORE INTO npc_vendor (entry,slot,item,maxcount,incrtime,ExtendedCost,type)
SELECT 61023,0,entry,0,0,0,1 FROM item_template WHERE entry BETWEEN 1122000 AND 1122306 ORDER BY entry;

DELETE FROM tmp_keystone_vendor_template;
INSERT INTO tmp_keystone_vendor_template SELECT * FROM creature_template WHERE entry=61000 LIMIT 1;
UPDATE tmp_keystone_vendor_template SET entry=61024, name='Pars-WoW Mythic Keystone +25 Vendor', subname='Mythic Dungeon Equipment';
INSERT INTO creature_template SELECT * FROM tmp_keystone_vendor_template
ON DUPLICATE KEY UPDATE name=VALUES(name), subname=VALUES(subname);
INSERT IGNORE INTO npc_vendor (entry,slot,item,maxcount,incrtime,ExtendedCost,type)
SELECT 61024,0,entry,0,0,0,1 FROM item_template WHERE entry BETWEEN 1123000 AND 1123306 ORDER BY entry;

DROP TEMPORARY TABLE IF EXISTS tmp_keystone_vendor_template;

-- --------------------------------------------------------------------------
-- 3) Add the +21..+25 physical Keystone items without moving any existing
--    +2..+20 item IDs. The 14-dungeon catalog layout is preserved.
-- --------------------------------------------------------------------------
DROP TEMPORARY TABLE IF EXISTS tmp_keystone_key_item;
CREATE TEMPORARY TABLE tmp_keystone_key_item LIKE item_template;

DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007267, name='Blackrock Caverns Keystone +21 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +21 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007267,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007268, name='Blackrock Caverns Keystone +22 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +22 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007268,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007269, name='Blackrock Caverns Keystone +23 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +23 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007269,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007270, name='Blackrock Caverns Keystone +24 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +24 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007270,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007271, name='Blackrock Caverns Keystone +25 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +25 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007271,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007272, name='The Stonecore Keystone +21 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +21 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007272,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007273, name='The Stonecore Keystone +22 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +22 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007273,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007274, name='The Stonecore Keystone +23 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +23 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007274,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007275, name='The Stonecore Keystone +24 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +24 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007275,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007276, name='The Stonecore Keystone +25 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +25 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007276,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007277, name='The Vortex Pinnacle Keystone +21 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +21 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007277,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007278, name='The Vortex Pinnacle Keystone +22 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +22 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007278,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007279, name='The Vortex Pinnacle Keystone +23 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +23 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007279,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007280, name='The Vortex Pinnacle Keystone +24 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +24 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007280,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007281, name='The Vortex Pinnacle Keystone +25 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +25 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007281,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007282, name='Shadowfang Keep Keystone +21 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +21 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007282,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007283, name='Shadowfang Keep Keystone +22 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +22 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007283,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007284, name='Shadowfang Keep Keystone +23 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +23 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007284,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007285, name='Shadowfang Keep Keystone +24 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +24 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007285,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007286, name='Shadowfang Keep Keystone +25 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +25 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007286,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007287, name='The Deadmines Keystone +21 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +21 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007287,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007288, name='The Deadmines Keystone +22 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +22 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007288,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007289, name='The Deadmines Keystone +23 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +23 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007289,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007290, name='The Deadmines Keystone +24 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +24 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007290,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007291, name='The Deadmines Keystone +25 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +25 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007291,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007292, name='Zul''Aman Keystone +21 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +21 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007292,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007293, name='Zul''Aman Keystone +22 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +22 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007293,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007294, name='Zul''Aman Keystone +23 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +23 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007294,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007295, name='Zul''Aman Keystone +24 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +24 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007295,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007296, name='Zul''Aman Keystone +25 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +25 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007296,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007297, name='Throne of the Tides Keystone +21 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +21 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007297,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007298, name='Throne of the Tides Keystone +22 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +22 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007298,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007299, name='Throne of the Tides Keystone +23 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +23 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007299,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007300, name='Throne of the Tides Keystone +24 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +24 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007300,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007301, name='Throne of the Tides Keystone +25 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +25 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007301,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007302, name='Halls of Origination Keystone +21 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +21 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007302,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007303, name='Halls of Origination Keystone +22 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +22 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007303,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007304, name='Halls of Origination Keystone +23 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +23 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007304,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007305, name='Halls of Origination Keystone +24 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +24 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007305,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007306, name='Halls of Origination Keystone +25 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +25 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007306,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007307, name='Grim Batol Keystone +21 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +21 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007307,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007308, name='Grim Batol Keystone +22 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +22 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007308,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007309, name='Grim Batol Keystone +23 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +23 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007309,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007310, name='Grim Batol Keystone +24 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +24 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007310,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007311, name='Grim Batol Keystone +25 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +25 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007311,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007312, name='Lost City of the Tol''vir Keystone +21 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +21 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007312,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007313, name='Lost City of the Tol''vir Keystone +22 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +22 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007313,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007314, name='Lost City of the Tol''vir Keystone +23 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +23 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007314,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007315, name='Lost City of the Tol''vir Keystone +24 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +24 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007315,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007316, name='Lost City of the Tol''vir Keystone +25 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +25 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007316,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007317, name='Zul''Gurub Keystone +21 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +21 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007317,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007318, name='Zul''Gurub Keystone +22 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +22 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007318,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007319, name='Zul''Gurub Keystone +23 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +23 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007319,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007320, name='Zul''Gurub Keystone +24 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +24 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007320,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007321, name='Zul''Gurub Keystone +25 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +25 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007321,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007322, name='End Time Keystone +21 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +21 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007322,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007323, name='End Time Keystone +22 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +22 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007323,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007324, name='End Time Keystone +23 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +23 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007324,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007325, name='End Time Keystone +24 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +24 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007325,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007326, name='End Time Keystone +25 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +25 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007326,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007327, name='Well of Eternity Keystone +21 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +21 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007327,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007328, name='Well of Eternity Keystone +22 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +22 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007328,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007329, name='Well of Eternity Keystone +23 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +23 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007329,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007330, name='Well of Eternity Keystone +24 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +24 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007330,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007331, name='Well of Eternity Keystone +25 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +25 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007331,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007332, name='Hour of Twilight Keystone +21 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +21 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007332,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007333, name='Hour of Twilight Keystone +22 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +22 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007333,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007334, name='Hour of Twilight Keystone +23 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +23 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007334,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007335, name='Hour of Twilight Keystone +24 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +24 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007335,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DELETE FROM tmp_keystone_key_item;
INSERT INTO tmp_keystone_key_item SELECT * FROM item_template WHERE entry=28769 LIMIT 1;
UPDATE tmp_keystone_key_item SET entry=1007336, name='Hour of Twilight Keystone +25 (Pars-WoW)', Quality=4, Flags=2048, FlagsExtra=8192, stackable=1, spellid_1=8599, spelltrigger_1=0, spellcharges_1=0, spellcooldown_1=-1, bonding=1, description='Right-click inside the matching Heroic dungeon to begin a +25 Mythic Keystone challenge.';
INSERT INTO item_template SELECT * FROM tmp_keystone_key_item
ON DUPLICATE KEY UPDATE name=VALUES(name), displayid=VALUES(displayid), Quality=VALUES(Quality), Flags=VALUES(Flags), FlagsExtra=VALUES(FlagsExtra), stackable=VALUES(stackable), spellid_1=VALUES(spellid_1), spelltrigger_1=VALUES(spelltrigger_1), spellcharges_1=VALUES(spellcharges_1), spellcooldown_1=VALUES(spellcooldown_1), bonding=VALUES(bonding), description=VALUES(description);
INSERT INTO item_script_names (Id,ScriptName) VALUES (1007336,'item_keystone_pilot') ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
DROP TEMPORARY TABLE IF EXISTS tmp_keystone_key_item;

-- --------------------------------------------------------------------------
-- 4) Build the 110 new map+tier chest pools and their 220 reference pools.
--    Each chest rolls one guaranteed random item and an independent 50% roll.
-- --------------------------------------------------------------------------
DROP TEMPORARY TABLE IF EXISTS tmp_keystone_reward_maps;
CREATE TEMPORARY TABLE tmp_keystone_reward_maps (
  map_id SMALLINT UNSIGNED NOT NULL PRIMARY KEY,
  dungeon_name VARCHAR(80) NOT NULL,
  dungeon_index TINYINT UNSIGNED NOT NULL
) ENGINE=MEMORY;
INSERT INTO tmp_keystone_reward_maps VALUES
(33,'Shadowfang Keep',0),
(36,'The Deadmines',1),
(568,'Zul''Aman',2),
(643,'Throne of the Tides',3),
(644,'Halls of Origination',4),
(645,'Blackrock Caverns',5),
(657,'The Vortex Pinnacle',6),
(670,'Grim Batol',7),
(725,'The Stonecore',8),
(755,'Lost City of the Tol''vir',9),
(939,'Well of Eternity',10);

DROP TEMPORARY TABLE IF EXISTS tmp_keystone_reward_levels;
CREATE TEMPORARY TABLE tmp_keystone_reward_levels (
  keystone_level TINYINT UNSIGNED NOT NULL PRIMARY KEY,
  expected_item_level SMALLINT UNSIGNED NOT NULL
) ENGINE=MEMORY;
INSERT INTO tmp_keystone_reward_levels VALUES
(16,400),(17,405),(18,410),(19,415),(20,420),(21,425),(22,430),(23,435),(24,440),(25,450);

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
SELECT m.map_id,m.dungeon_name,l.keystone_level,
       16000154 + m.dungeon_index*10 + (l.keystone_level-16),
       16001308 + (m.dungeon_index*10 + (l.keystone_level-16))*2,
       16001309 + (m.dungeon_index*10 + (l.keystone_level-16))*2
FROM tmp_keystone_reward_maps m CROSS JOIN tmp_keystone_reward_levels l;

-- Extend the character-side dungeon cap for every supported reward dungeon.
INSERT INTO keystone_dungeon_reward_loot_map (map_id,dungeon_name,keystone_level,loot_template_id)
SELECT map_id,dungeon_name,keystone_level,loot_template_id FROM tmp_keystone_reward_pools
ON DUPLICATE KEY UPDATE dungeon_name=VALUES(dungeon_name), loot_template_id=VALUES(loot_template_id);

-- Register the generated equipment by its original item and dungeon.
INSERT INTO keystone_dungeon_reward_item
  (map_id,dungeon_name,keystone_level,original_entry,item_entry,loot_template_id)
SELECT base.map_id,base.dungeon_name,l.keystone_level,base.original_entry,tier_item.entry,p.loot_template_id
FROM keystone_dungeon_reward_item base
JOIN item_template original_item ON original_item.entry=base.original_entry
JOIN tmp_keystone_reward_levels l
JOIN item_template tier_item
  ON tier_item.name=CONCAT(original_item.name,' Mythic Keystone +',l.keystone_level,' - Pars-WoW')
 AND tier_item.ItemLevel=l.expected_item_level
JOIN tmp_keystone_reward_pools p ON p.map_id=base.map_id AND p.keystone_level=l.keystone_level
WHERE base.keystone_level=2
ON DUPLICATE KEY UPDATE dungeon_name=VALUES(dungeon_name), item_entry=VALUES(item_entry), loot_template_id=VALUES(loot_template_id);

-- Rebuild only this migration's reserved loot IDs.
DELETE FROM gameobject_loot_template WHERE entry BETWEEN 16000154 AND 16000263;
DELETE FROM reference_loot_template WHERE entry BETWEEN 16001308 AND 16001527;

INSERT INTO gameobject_loot_template
  (entry,item,ChanceOrQuestChance,lootmode,groupid,mincountOrRef,maxcount)
SELECT loot_template_id,ref_loot_id_1,100,1,0,-ref_loot_id_1,1 FROM tmp_keystone_reward_pools;
INSERT INTO gameobject_loot_template
  (entry,item,ChanceOrQuestChance,lootmode,groupid,mincountOrRef,maxcount)
SELECT loot_template_id,ref_loot_id_2,50,1,0,-ref_loot_id_2,1 FROM tmp_keystone_reward_pools;

INSERT INTO reference_loot_template
  (entry,item,ChanceOrQuestChance,lootmode,groupid,mincountOrRef,maxcount)
SELECT p.ref_loot_id_1,r.item_entry,0,1,1,1,1
FROM tmp_keystone_reward_pools p
JOIN keystone_dungeon_reward_item r ON r.map_id=p.map_id AND r.keystone_level=p.keystone_level;
INSERT INTO reference_loot_template
  (entry,item,ChanceOrQuestChance,lootmode,groupid,mincountOrRef,maxcount)
SELECT p.ref_loot_id_2,r.item_entry,0,1,1,1,1
FROM tmp_keystone_reward_pools p
JOIN keystone_dungeon_reward_item r ON r.map_id=p.map_id AND r.keystone_level=p.keystone_level;

-- --------------------------------------------------------------------------
-- 5) Verification result sets. Expected: 307 items/tier, 70 new keys,
--    10 vendors with 307 rows each, 110 pools with two outer refs each.
-- --------------------------------------------------------------------------
SELECT CASE
  WHEN entry BETWEEN 1114000 AND 1114306 THEN 16
  WHEN entry BETWEEN 1115000 AND 1115306 THEN 17
  WHEN entry BETWEEN 1116000 AND 1116306 THEN 18
  WHEN entry BETWEEN 1117000 AND 1117306 THEN 19
  WHEN entry BETWEEN 1118000 AND 1118306 THEN 20
  WHEN entry BETWEEN 1119000 AND 1119306 THEN 21
  WHEN entry BETWEEN 1120000 AND 1120306 THEN 22
  WHEN entry BETWEEN 1121000 AND 1121306 THEN 23
  WHEN entry BETWEEN 1122000 AND 1122306 THEN 24
  WHEN entry BETWEEN 1123000 AND 1123306 THEN 25
  ELSE NULL END AS keystone_level,
  COUNT(*) AS item_count, MIN(ItemLevel) AS min_item_level, MAX(ItemLevel) AS max_item_level
FROM item_template
WHERE entry BETWEEN 1114000 AND 1114306
   OR entry BETWEEN 1115000 AND 1115306
   OR entry BETWEEN 1116000 AND 1116306
   OR entry BETWEEN 1117000 AND 1117306
   OR entry BETWEEN 1118000 AND 1118306
   OR entry BETWEEN 1119000 AND 1119306
   OR entry BETWEEN 1120000 AND 1120306
   OR entry BETWEEN 1121000 AND 1121306
   OR entry BETWEEN 1122000 AND 1122306
   OR entry BETWEEN 1123000 AND 1123306
GROUP BY keystone_level ORDER BY keystone_level;

SELECT keystone_level,COUNT(*) AS mapped_items,COUNT(DISTINCT map_id) AS dungeon_count,
       MIN(item_entry) AS first_item,MAX(item_entry) AS last_item
FROM keystone_dungeon_reward_item WHERE keystone_level BETWEEN 16 AND 25
GROUP BY keystone_level ORDER BY keystone_level;

SELECT entry AS vendor_entry,name,subname FROM creature_template
WHERE entry BETWEEN 61015 AND 61024 ORDER BY entry;
SELECT entry AS vendor_entry,COUNT(*) AS vendor_item_count FROM npc_vendor
WHERE entry BETWEEN 61015 AND 61024 GROUP BY entry ORDER BY entry;

SELECT COUNT(*) AS physical_keystone_items,
       SUM(s.Id IS NOT NULL) AS script_bound_keystone_items
FROM item_template i
LEFT JOIN item_script_names s ON s.Id=i.entry AND s.ScriptName='item_keystone_pilot'
WHERE i.entry BETWEEN 1007267 AND 1007336;

SELECT COUNT(*) AS expected_pools,
       (SELECT COUNT(*) FROM keystone_dungeon_reward_loot_map WHERE keystone_level BETWEEN 16 AND 25 AND map_id IN (33,36,568,643,644,645,657,670,725,755,939)) AS mapped_pools
FROM tmp_keystone_reward_pools;

SELECT p.loot_template_id,COUNT(g.entry) AS outer_reference_rows,
       SUM(g.item=p.ref_loot_id_1) AS first_ref_rows,
       SUM(g.item=p.ref_loot_id_2) AS second_ref_rows
FROM tmp_keystone_reward_pools p
LEFT JOIN gameobject_loot_template g ON g.entry=p.loot_template_id
GROUP BY p.loot_template_id,p.ref_loot_id_1,p.ref_loot_id_2
HAVING outer_reference_rows<>2 OR first_ref_rows<>1 OR second_ref_rows<>1;

SELECT r.keystone_level,COUNT(*) AS mapped_reward_items,
       COUNT(i.entry) AS existing_templates,MIN(i.ItemLevel) AS min_item_level,MAX(i.ItemLevel) AS max_item_level
FROM keystone_dungeon_reward_item r
LEFT JOIN item_template i ON i.entry=r.item_entry
WHERE r.keystone_level BETWEEN 16 AND 25
GROUP BY r.keystone_level ORDER BY r.keystone_level;

DROP TEMPORARY TABLE IF EXISTS tmp_keystone_reward_pools;
DROP TEMPORARY TABLE IF EXISTS tmp_keystone_reward_levels;
DROP TEMPORARY TABLE IF EXISTS tmp_keystone_reward_maps;
