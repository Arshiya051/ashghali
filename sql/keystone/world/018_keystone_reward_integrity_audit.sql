-- Pars-WoW Keystone reward integrity fix and audit
-- MySQL 5.7 / world database
-- Removes the three explicitly retired +11 items and every Keystone/vendor/loot reference to them.
-- Audits the complete 11-dungeon x 14-tier reward pool matrix (154 pools).

START TRANSACTION;

DELETE FROM npc_vendor
WHERE item IN (1109000, 1109001, 1109002);

DELETE FROM item_script_names
WHERE id IN (1109000, 1109001, 1109002);

DELETE FROM reference_loot_template
WHERE item IN (1109000, 1109001, 1109002);

DELETE FROM keystone_dungeon_reward_item
WHERE item_entry IN (1109000, 1109001, 1109002);

DELETE FROM item_template
WHERE entry IN (1109000, 1109001, 1109002);

COMMIT;

-- Normalize all known generated tiers to their intended ItemLevel.
-- +2..+5 retain their original catalogue levels; +6..+15 use the explicit
-- tier progression defined by the Keystone reward design.
UPDATE item_template i
INNER JOIN keystone_dungeon_reward_item r ON r.item_entry = i.entry
SET i.ItemLevel = CASE r.keystone_level
    WHEN 6 THEN 368
    WHEN 7 THEN 373
    WHEN 8 THEN 375
    WHEN 9 THEN 377
    WHEN 10 THEN 380
    WHEN 11 THEN 383
    WHEN 12 THEN 386
    WHEN 13 THEN 389
    WHEN 14 THEN 392
    WHEN 15 THEN 395
    ELSE i.ItemLevel
END
WHERE r.keystone_level BETWEEN 6 AND 15;

DROP TEMPORARY TABLE IF EXISTS tmp_keystone_audit_maps;
CREATE TEMPORARY TABLE tmp_keystone_audit_maps
(
    map_id SMALLINT UNSIGNED NOT NULL PRIMARY KEY,
    dungeon_index TINYINT UNSIGNED NOT NULL,
    dungeon_name VARCHAR(80) NOT NULL
) ENGINE=MEMORY;

INSERT INTO tmp_keystone_audit_maps VALUES
(33, 0, 'Shadowfang Keep'),
(36, 1, 'The Deadmines'),
(568, 2, 'Zul\'Aman'),
(643, 3, 'Throne of the Tides'),
(644, 4, 'Halls of Origination'),
(645, 5, 'Blackrock Caverns'),
(657, 6, 'The Vortex Pinnacle'),
(670, 7, 'Grim Batol'),
(725, 8, 'The Stonecore'),
(755, 9, 'Lost City of the Tol\'vir'),
(939, 10, 'Well of Eternity');

DROP TEMPORARY TABLE IF EXISTS tmp_keystone_audit_levels;
CREATE TEMPORARY TABLE tmp_keystone_audit_levels
(
    keystone_level TINYINT UNSIGNED NOT NULL PRIMARY KEY
) ENGINE=MEMORY;

INSERT INTO tmp_keystone_audit_levels VALUES
(2),(3),(4),(5),(6),(7),(8),(9),(10),(11),(12),(13),(14),(15);

DROP TEMPORARY TABLE IF EXISTS tmp_keystone_audit_expected;
CREATE TEMPORARY TABLE tmp_keystone_audit_expected
(
    map_id SMALLINT UNSIGNED NOT NULL,
    dungeon_name VARCHAR(80) NOT NULL,
    keystone_level TINYINT UNSIGNED NOT NULL,
    loot_template_id MEDIUMINT UNSIGNED NOT NULL,
    ref_loot_id_1 MEDIUMINT UNSIGNED NOT NULL,
    ref_loot_id_2 MEDIUMINT UNSIGNED NOT NULL,
    PRIMARY KEY (map_id, keystone_level),
    UNIQUE KEY (loot_template_id)
) ENGINE=MEMORY;

INSERT INTO tmp_keystone_audit_expected
SELECT
    m.map_id,
    m.dungeon_name,
    l.keystone_level,
    CASE
        WHEN l.keystone_level <= 5
            THEN 16000000 + (m.dungeon_index * 4) + (l.keystone_level - 2)
        WHEN l.keystone_level <= 10
            THEN 16000044 + (m.dungeon_index * 5) + (l.keystone_level - 6)
        ELSE 16000099 + (m.dungeon_index * 5) + (l.keystone_level - 11)
    END AS loot_template_id,
    8300000 + (
        CASE
            WHEN l.keystone_level <= 5
                THEN (m.dungeon_index * 4) + (l.keystone_level - 2)
            WHEN l.keystone_level <= 10
                THEN 44 + (m.dungeon_index * 5) + (l.keystone_level - 6)
            ELSE 99 + (m.dungeon_index * 5) + (l.keystone_level - 11)
        END * 2
    ) AS ref_loot_id_1,
    8300001 + (
        CASE
            WHEN l.keystone_level <= 5
                THEN (m.dungeon_index * 4) + (l.keystone_level - 2)
            WHEN l.keystone_level <= 10
                THEN 44 + (m.dungeon_index * 5) + (l.keystone_level - 6)
            ELSE 99 + (m.dungeon_index * 5) + (l.keystone_level - 11)
        END * 2
    ) AS ref_loot_id_2
FROM tmp_keystone_audit_maps m
CROSS JOIN tmp_keystone_audit_levels l;

-- 1) Must return 154 expected rows, 154 unique loot IDs and 154 actual mappings.
SELECT
    (SELECT COUNT(*) FROM tmp_keystone_audit_expected) AS expected_pool_count,
    (SELECT COUNT(DISTINCT loot_template_id) FROM tmp_keystone_audit_expected) AS unique_expected_pool_ids,
    (SELECT COUNT(*) FROM keystone_dungeon_reward_loot_map
      WHERE keystone_level BETWEEN 2 AND 15
        AND map_id IN (33,36,568,643,644,645,657,670,725,755,939)) AS actual_mapping_rows;

-- 2) Any returned row is a missing or incorrect map/level -> loot ID mapping.
SELECT
    e.map_id, e.dungeon_name, e.keystone_level,
    e.loot_template_id AS expected_loot_id,
    a.loot_template_id AS actual_loot_id
FROM tmp_keystone_audit_expected e
LEFT JOIN keystone_dungeon_reward_loot_map a
    ON a.map_id = e.map_id AND a.keystone_level = e.keystone_level
WHERE a.map_id IS NULL OR a.loot_template_id <> e.loot_template_id
ORDER BY e.keystone_level, e.map_id;

-- 3) Each pool must have exactly two outer references with the expected IDs.
SELECT
    e.map_id, e.dungeon_name, e.keystone_level, e.loot_template_id,
    COUNT(g.entry) AS outer_rows,
    SUM(g.item = e.ref_loot_id_1) AS first_reference_rows,
    SUM(g.item = e.ref_loot_id_2) AS second_reference_rows
FROM tmp_keystone_audit_expected e
LEFT JOIN gameobject_loot_template g
    ON g.entry = e.loot_template_id
GROUP BY e.map_id, e.dungeon_name, e.keystone_level, e.loot_template_id,
         e.ref_loot_id_1, e.ref_loot_id_2
HAVING outer_rows <> 2 OR first_reference_rows <> 1 OR second_reference_rows <> 1
ORDER BY e.keystone_level, e.map_id;

-- 4) Every reference pool must contain the same item set as its map+level mapping.
-- Any returned row identifies a missing/extra reference item or an empty reference.
SELECT
    e.map_id, e.dungeon_name, e.keystone_level, e.loot_template_id,
    r.ref_id,
    (SELECT COUNT(*) FROM reference_loot_template x WHERE x.entry = r.ref_id) AS reference_item_count,
    (SELECT COUNT(*) FROM keystone_dungeon_reward_item k
      WHERE k.map_id = e.map_id AND k.keystone_level = e.keystone_level) AS expected_item_count,
    (SELECT COUNT(*) FROM reference_loot_template x
      INNER JOIN keystone_dungeon_reward_item k
        ON k.map_id = e.map_id AND k.keystone_level = e.keystone_level
       AND k.item_entry = x.item
      WHERE x.entry = r.ref_id) AS matching_item_count
FROM tmp_keystone_audit_expected e
JOIN (
    SELECT map_id, keystone_level, ref_loot_id_1 AS ref_id FROM tmp_keystone_audit_expected
    UNION ALL
    SELECT map_id, keystone_level, ref_loot_id_2 AS ref_id FROM tmp_keystone_audit_expected
) r ON r.map_id = e.map_id AND r.keystone_level = e.keystone_level
WHERE
    (SELECT COUNT(*) FROM reference_loot_template x WHERE x.entry = r.ref_id)
    <>
    (SELECT COUNT(*) FROM keystone_dungeon_reward_item k
      WHERE k.map_id = e.map_id AND k.keystone_level = e.keystone_level)
    OR
    (SELECT COUNT(*) FROM reference_loot_template x
      INNER JOIN keystone_dungeon_reward_item k
        ON k.map_id = e.map_id AND k.keystone_level = e.keystone_level
       AND k.item_entry = x.item
      WHERE x.entry = r.ref_id)
    <>
    (SELECT COUNT(*) FROM keystone_dungeon_reward_item k
      WHERE k.map_id = e.map_id AND k.keystone_level = e.keystone_level)
ORDER BY e.keystone_level, e.map_id, r.ref_id;

-- 5) Item template coverage and exact ItemLevel distribution for each tier.
-- This exposes every individual mismatch rather than hiding errors behind MIN/MAX.
SELECT
    r.keystone_level,
    COUNT(*) AS mapped_reward_rows,
    COUNT(i.entry) AS existing_item_templates,
    COUNT(*) - COUNT(i.entry) AS missing_item_templates,
    MIN(i.ItemLevel) AS min_item_level,
    MAX(i.ItemLevel) AS max_item_level
FROM keystone_dungeon_reward_item r
LEFT JOIN item_template i ON i.entry = r.item_entry
WHERE r.keystone_level BETWEEN 2 AND 15
GROUP BY r.keystone_level
ORDER BY r.keystone_level;

-- 6) Explicit retired-item verification. All three counts must be zero.
SELECT
    (SELECT COUNT(*) FROM item_template WHERE entry IN (1109000,1109001,1109002)) AS remaining_item_templates,
    (SELECT COUNT(*) FROM npc_vendor WHERE item IN (1109000,1109001,1109002)) AS remaining_vendor_links,
    (SELECT COUNT(*) FROM keystone_dungeon_reward_item WHERE item_entry IN (1109000,1109001,1109002)) AS remaining_reward_links,
    (SELECT COUNT(*) FROM reference_loot_template WHERE item IN (1109000,1109001,1109002)) AS remaining_reference_links;

-- 7) Per-item ItemLevel detail for every mapped reward item.
SELECT
    r.map_id, r.dungeon_name, r.keystone_level,
    r.item_entry, i.name, i.ItemLevel
FROM keystone_dungeon_reward_item r
LEFT JOIN item_template i ON i.entry = r.item_entry
WHERE r.keystone_level BETWEEN 2 AND 15
ORDER BY r.keystone_level, r.map_id, r.item_entry;
