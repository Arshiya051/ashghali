-- ============================================================================
-- Pars-WoW Keystone: live-spawn readiness audit for all 14 Cataclysm dungeons.
-- MySQL 5.7. Run while connected to world1.
--
-- READ ONLY: temporary tables + SELECT statements only.
-- This does not enable any dungeon and does not change source or Keystone data.
--
-- Export all result sets (especially section C) from SQLyog and retain the
-- output. It is the authoritative input for per-dungeon boss/forces seeding.
-- ============================================================================

USE `world1`;

DROP TEMPORARY TABLE IF EXISTS tmp_keystone_cata_maps;
CREATE TEMPORARY TABLE tmp_keystone_cata_maps
(
    map_id SMALLINT UNSIGNED NOT NULL PRIMARY KEY,
    dungeon_name VARCHAR(80) NOT NULL
) ENGINE=MEMORY;

INSERT INTO tmp_keystone_cata_maps VALUES
 (33, 'Shadowfang Keep'),
 (36, 'The Deadmines'),
 (568, 'Zul\'Aman'),
 (643, 'Throne of the Tides'),
 (644, 'Halls of Origination'),
 (645, 'Blackrock Caverns'),
 (657, 'The Vortex Pinnacle'),
 (670, 'Grim Batol'),
 (725, 'The Stonecore'),
 (755, 'Lost City of the Tol\'vir'),
 (859, 'Zul\'Gurub'),
 (938, 'End Time'),
 (939, 'Well of Eternity'),
 (940, 'Hour of Twilight');

DROP TEMPORARY TABLE IF EXISTS tmp_keystone_cata_difficulties;
CREATE TEMPORARY TABLE tmp_keystone_cata_difficulties
(
    difficulty_mask TINYINT UNSIGNED NOT NULL PRIMARY KEY,
    difficulty_name VARCHAR(16) NOT NULL
) ENGINE=MEMORY;

INSERT INTO tmp_keystone_cata_difficulties VALUES
 (1, 'Normal'),
 (2, 'Heroic');

SELECT 'A. DUNGEON MAP / INSTANCE SCRIPT / SPAWN COUNTS' AS section;

SELECT
    m.map_id,
    m.dungeon_name,
    it.script AS instance_script,
    (SELECT COUNT(*) FROM creature c WHERE c.map = m.map_id) AS all_spawn_rows,
    (SELECT COUNT(DISTINCT c.id) FROM creature c WHERE c.map = m.map_id) AS distinct_creature_entries,
    (SELECT COUNT(*) FROM creature c WHERE c.map = m.map_id AND (c.spawnMask & 1) <> 0) AS normal_spawn_rows,
    (SELECT COUNT(*) FROM creature c WHERE c.map = m.map_id AND (c.spawnMask & 2) <> 0) AS heroic_spawn_rows
FROM tmp_keystone_cata_maps m
LEFT JOIN instance_template it ON it.map = m.map_id
ORDER BY m.map_id;

SELECT 'B. SPAWN COUNTS BY DIFFICULTY' AS section;

SELECT
    m.map_id,
    m.dungeon_name,
    d.difficulty_mask,
    d.difficulty_name,
    COUNT(c.guid) AS matching_spawn_rows,
    COUNT(DISTINCT c.id) AS distinct_creature_entries
FROM tmp_keystone_cata_maps m
CROSS JOIN tmp_keystone_cata_difficulties d
LEFT JOIN creature c
    ON c.map = m.map_id
   AND (c.spawnMask & d.difficulty_mask) <> 0
GROUP BY m.map_id, m.dungeon_name, d.difficulty_mask, d.difficulty_name
ORDER BY m.map_id, d.difficulty_mask;

SELECT 'C. ALL SPAWNED CREATURE TEMPLATES (SOURCE OF TRASH/FORCES AUDIT)' AS section;

SELECT
    m.map_id,
    m.dungeon_name,
    c.id AS creature_entry,
    ct.name AS creature_name,
    c.spawnMask,
    COUNT(*) AS spawn_count,
    ct.rank,
    ct.type AS creature_type,
    ct.npcflag,
    ct.unit_flags,
    ct.flags_extra,
    ct.faction_A,
    ct.faction_H,
    ct.difficulty_entry_1,
    ct.difficulty_entry_2,
    ct.difficulty_entry_3,
    ct.AIName,
    ct.ScriptName
FROM tmp_keystone_cata_maps m
INNER JOIN creature c ON c.map = m.map_id
LEFT JOIN creature_template ct ON ct.entry = c.id
GROUP BY
    m.map_id, m.dungeon_name, c.id, ct.name, c.spawnMask,
    ct.rank, ct.type, ct.npcflag, ct.unit_flags, ct.flags_extra,
    ct.faction_A, ct.faction_H, ct.difficulty_entry_1,
    ct.difficulty_entry_2, ct.difficulty_entry_3, ct.AIName, ct.ScriptName
ORDER BY m.map_id, c.id, c.spawnMask;

SELECT 'D. BOSS SCRIPT / RANK CANDIDATES (REVIEW AGAINST INSTANCE SCRIPT)' AS section;

SELECT DISTINCT
    m.map_id,
    m.dungeon_name,
    c.id AS creature_entry,
    ct.name AS creature_name,
    ct.rank,
    ct.AIName,
    ct.ScriptName,
    COUNT(*) AS spawn_count
FROM tmp_keystone_cata_maps m
INNER JOIN creature c ON c.map = m.map_id
INNER JOIN creature_template ct ON ct.entry = c.id
WHERE ct.rank > 0
   OR ct.ScriptName LIKE 'boss\_%'
GROUP BY m.map_id, m.dungeon_name, c.id, ct.name, ct.rank, ct.AIName, ct.ScriptName
ORDER BY m.map_id, c.id;

SELECT 'E. CURRENT KEYSTONE DUNGEON CONFIG' AS section;

SELECT
    cfg.map_id,
    m.dungeon_name,
    cfg.enabled,
    cfg.time_limit_seconds,
    cfg.required_forces,
    cfg.health_damage_multiplier_per_level,
    cfg.min_keystone_level,
    cfg.max_keystone_level,
    cfg.two_upgrade_remaining_percent,
    cfg.three_upgrade_remaining_percent
FROM `characters1`.`keystone_dungeon_config` cfg
LEFT JOIN tmp_keystone_cata_maps m ON m.map_id = cfg.map_id
WHERE cfg.map_id IN (SELECT map_id FROM tmp_keystone_cata_maps)
ORDER BY cfg.map_id;

SELECT 'F. CURRENT KEYSTONE BOSS DATA' AS section;

SELECT
    b.map_id,
    m.dungeon_name,
    b.difficulty_mask,
    b.boss_id,
    b.creature_entry,
    ct.name AS creature_name,
    COUNT(c.guid) AS matching_spawn_rows
FROM `characters1`.`keystone_boss_data` b
LEFT JOIN tmp_keystone_cata_maps m ON m.map_id = b.map_id
LEFT JOIN creature_template ct ON ct.entry = b.creature_entry
LEFT JOIN creature c
    ON c.map = b.map_id
   AND c.id = b.creature_entry
   AND (c.spawnMask & b.difficulty_mask) <> 0
WHERE b.map_id IN (SELECT map_id FROM tmp_keystone_cata_maps)
GROUP BY b.map_id, m.dungeon_name, b.difficulty_mask, b.boss_id,
         b.creature_entry, ct.name
ORDER BY b.map_id, b.difficulty_mask, b.boss_id;

SELECT 'G. CURRENT KEYSTONE ENEMY FORCES DATA' AS section;

SELECT
    f.map_id,
    m.dungeon_name,
    f.difficulty_mask,
    f.creature_entry,
    ct.name AS creature_name,
    f.forces_value,
    f.is_boss,
    COUNT(c.guid) AS matching_spawn_rows
FROM `characters1`.`keystone_creature_forces` f
LEFT JOIN tmp_keystone_cata_maps m ON m.map_id = f.map_id
LEFT JOIN creature_template ct ON ct.entry = f.creature_entry
LEFT JOIN creature c
    ON c.map = f.map_id
   AND c.id = f.creature_entry
   AND (c.spawnMask & f.difficulty_mask) <> 0
WHERE f.map_id IN (SELECT map_id FROM tmp_keystone_cata_maps)
GROUP BY f.map_id, m.dungeon_name, f.difficulty_mask,
         f.creature_entry, ct.name, f.forces_value, f.is_boss
ORDER BY f.map_id, f.difficulty_mask, f.creature_entry;

SELECT 'H. LIVE FORCE CAPACITY BY DIFFICULTY (SPAWN-WEIGHTED)' AS section;

SELECT
    m.map_id,
    m.dungeon_name,
    d.difficulty_mask,
    d.difficulty_name,
    COUNT(c.guid) AS total_spawn_rows,
    SUM(CASE WHEN f.creature_entry IS NOT NULL AND f.is_boss = 0
             THEN f.forces_value ELSE 0 END) AS entry_weight_sum,
    SUM(CASE WHEN f.creature_entry IS NOT NULL AND f.is_boss = 0
             THEN f.forces_value ELSE 0 END) AS configured_force_weight_by_entry
FROM tmp_keystone_cata_maps m
CROSS JOIN tmp_keystone_cata_difficulties d
LEFT JOIN creature c
    ON c.map = m.map_id
   AND (c.spawnMask & d.difficulty_mask) <> 0
LEFT JOIN `characters1`.`keystone_creature_forces` f
    ON f.map_id = m.map_id
   AND f.creature_entry = c.id
   AND (f.difficulty_mask & d.difficulty_mask) <> 0
GROUP BY m.map_id, m.dungeon_name, d.difficulty_mask, d.difficulty_name
ORDER BY m.map_id, d.difficulty_mask;

SELECT 'I. MISSING CREATURE TEMPLATES' AS section;

SELECT
    m.map_id,
    m.dungeon_name,
    c.id AS missing_creature_entry,
    COUNT(*) AS spawn_count
FROM tmp_keystone_cata_maps m
INNER JOIN creature c ON c.map = m.map_id
LEFT JOIN creature_template ct ON ct.entry = c.id
WHERE ct.entry IS NULL
GROUP BY m.map_id, m.dungeon_name, c.id
ORDER BY m.map_id, c.id;
