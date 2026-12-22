-- ============================================================================
-- PARS-WOW | Keystone readiness audit for End Time (938) and Hour of Twilight
-- (940). MySQL 5.7 / SQLyog compatible.
--
-- READ ONLY: temporary table + SELECT statements only. No game data is changed.
-- Run while connected to world1. Export every result set and retain it.
--
-- These are the two dungeons in the 11-dungeon steward list whose complete
-- objective seed was not present in the consolidated characters deployment
-- bundle. Do not invent Enemy Forces rows: build them from these live spawns.
-- ============================================================================
USE `world1`;

SELECT 'A. INSTANCE SCRIPT BINDINGS' AS section;
SELECT map, parent, script, allowMount
FROM instance_template
WHERE map IN (938, 940)
ORDER BY map;

SELECT 'B. MAP SPAWN INVENTORY BY SPAWN MASK' AS section;
SELECT
    c.map,
    c.spawnMask,
    COUNT(*) AS spawn_rows,
    COUNT(DISTINCT c.id) AS distinct_creature_entries
FROM creature c
WHERE c.map IN (938, 940)
GROUP BY c.map, c.spawnMask
ORDER BY c.map, c.spawnMask;

SELECT 'C. END TIME AND HOUR OF TWILIGHT BOSS TEMPLATE CHECK' AS section;
DROP TEMPORARY TABLE IF EXISTS tmp_keystone_938_940_bosses;
CREATE TEMPORARY TABLE tmp_keystone_938_940_bosses
(
    map_id SMALLINT UNSIGNED NOT NULL,
    boss_id TINYINT UNSIGNED NOT NULL,
    creature_entry INT UNSIGNED NOT NULL,
    boss_name VARCHAR(80) NOT NULL,
    PRIMARY KEY (map_id, boss_id)
) ENGINE=MEMORY;

-- End Time: four random shrine bosses and the final Murozond encounter.
INSERT INTO tmp_keystone_938_940_bosses VALUES
    (938, 0, 54123, 'Echo of Sylvanas'),
    (938, 1, 54431, 'Echo of Baine'),
    (938, 2, 54432, 'Murozond'),
    (938, 3, 54544, 'Echo of Tyrande'),
    (938, 4, 54445, 'Echo of Jaina'),
    (940, 0, 54590, 'Arcurion'),
    (940, 1, 54968, 'Asira Dawnslayer'),
    (940, 2, 54938, 'Archbishop Benedictus');

SELECT
    b.map_id,
    b.boss_id AS instance_encounter_id,
    b.creature_entry,
    b.boss_name,
    ct.name AS world_template_name,
    COUNT(c.guid) AS database_spawn_rows,
    CASE
        WHEN ct.entry IS NULL THEN 'MISSING_CREATURE_TEMPLATE'
        WHEN COUNT(c.guid) = 0 THEN 'DYNAMIC_OR_SUMMONED_CHECK_INSTANCE_SCRIPT'
        ELSE 'OK_TEMPLATE_AND_SPAWN'
    END AS status
FROM tmp_keystone_938_940_bosses b
LEFT JOIN creature_template ct ON ct.entry = b.creature_entry
LEFT JOIN creature c
    ON c.map = b.map_id
   AND c.id = b.creature_entry
GROUP BY b.map_id, b.boss_id, b.creature_entry, b.boss_name, ct.entry, ct.name
ORDER BY b.map_id, b.boss_id;

SELECT 'D. HOUR OF TWILIGHT SCRIPT-DECLARED TRASH CHECK' AS section;
-- These are the 11 trash entries declared in HourOfTwilight/hour_of_twilight.h.
SELECT
    expected.creature_entry,
    ct.name,
    COUNT(c.guid) AS map_spawn_rows,
    SUM(CASE WHEN (c.spawnMask & 2) <> 0 THEN 1 ELSE 0 END) AS heroic_spawn_rows,
    ct.faction_A,
    ct.faction_H,
    ct.npcflag,
    ct.unit_flags,
    ct.flags_extra,
    ct.rank,
    CASE
        WHEN ct.entry IS NULL THEN 'MISSING_TEMPLATE'
        WHEN COUNT(c.guid) = 0 THEN 'NO_MAP_SPAWN_REVIEW_SUMMONED'
        WHEN SUM(CASE WHEN (c.spawnMask & 2) <> 0 THEN 1 ELSE 0 END) = 0
            THEN 'NO_HEROIC_SPAWN_REVIEW'
        ELSE 'REVIEW_ELIGIBLE_TRASH'
    END AS status
FROM
(
    SELECT 55559 AS creature_entry UNION ALL
    SELECT 54632 UNION ALL
    SELECT 54633 UNION ALL
    SELECT 55106 UNION ALL
    SELECT 55107 UNION ALL
    SELECT 55109 UNION ALL
    SELECT 55111 UNION ALL
    SELECT 55112 UNION ALL
    SELECT 55636 UNION ALL
    SELECT 54686 UNION ALL
    SELECT 54696
) expected
LEFT JOIN creature_template ct ON ct.entry = expected.creature_entry
LEFT JOIN creature c
    ON c.map = 940
   AND c.id = expected.creature_entry
GROUP BY expected.creature_entry, ct.entry, ct.name, ct.faction_A, ct.faction_H,
         ct.npcflag, ct.unit_flags, ct.flags_extra, ct.rank
ORDER BY expected.creature_entry;

SELECT 'E. FULL END TIME CREATURE INVENTORY (CLASSIFY BEFORE SEEDING)' AS section;
SELECT
    c.id AS creature_entry,
    ct.name,
    COUNT(*) AS map_spawn_rows,
    SUM(CASE WHEN (c.spawnMask & 2) <> 0 THEN 1 ELSE 0 END) AS heroic_spawn_rows,
    ct.faction_A,
    ct.faction_H,
    ct.npcflag,
    ct.unit_flags,
    ct.flags_extra,
    ct.rank,
    ct.AIName,
    ct.ScriptName
FROM creature c
LEFT JOIN creature_template ct ON ct.entry = c.id
WHERE c.map = 938
GROUP BY c.id, ct.name, ct.faction_A, ct.faction_H, ct.npcflag,
         ct.unit_flags, ct.flags_extra, ct.rank, ct.AIName, ct.ScriptName
ORDER BY ct.name, c.id;

SELECT 'F. FULL HOUR OF TWILIGHT CREATURE INVENTORY (CLASSIFY BEFORE SEEDING)' AS section;
SELECT
    c.id AS creature_entry,
    ct.name,
    COUNT(*) AS map_spawn_rows,
    SUM(CASE WHEN (c.spawnMask & 2) <> 0 THEN 1 ELSE 0 END) AS heroic_spawn_rows,
    ct.faction_A,
    ct.faction_H,
    ct.npcflag,
    ct.unit_flags,
    ct.flags_extra,
    ct.rank,
    ct.AIName,
    ct.ScriptName
FROM creature c
LEFT JOIN creature_template ct ON ct.entry = c.id
WHERE c.map = 940
GROUP BY c.id, ct.name, ct.faction_A, ct.faction_H, ct.npcflag,
         ct.unit_flags, ct.flags_extra, ct.rank, ct.AIName, ct.ScriptName
ORDER BY ct.name, c.id;
