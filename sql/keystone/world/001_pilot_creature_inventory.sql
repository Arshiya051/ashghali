-- READ-ONLY inventory query for the Keystone Pilot maps.
-- Run this against the live World database (expected schema name: world4).
-- spawn_count is informational only. Do NOT derive Enemy Forces values from it.
-- Review the eligible creature entries in-game before populating keystone_creature_forces.

USE world4;

-- All database-spawned creature templates present on the two pilot maps.
SELECT
    c.map AS map_id,
    c.id AS creature_entry,
    ct.name,
    ct.rank,
    ct.minlevel,
    ct.maxlevel,
    ct.flags_extra,
    COUNT(*) AS spawn_count
FROM creature c
INNER JOIN creature_template ct ON ct.entry = c.id
WHERE c.map IN (645, 725)
GROUP BY c.map, c.id, ct.name, ct.rank, ct.minlevel, ct.maxlevel, ct.flags_extra
ORDER BY c.map, ct.rank DESC, ct.name, c.id;

-- Verify the nine boss-slot mappings seeded in the Character database
-- against the live World creature_template table.
SELECT
    b.map_id,
    b.difficulty_mask,
    b.boss_id,
    b.creature_entry,
    ct.name AS creature_name,
    CASE WHEN ct.entry IS NULL THEN 'MISSING_TEMPLATE' ELSE 'OK' END AS template_status
FROM characters.keystone_boss_data b
LEFT JOIN creature_template ct ON ct.entry = b.creature_entry
WHERE b.map_id IN (645, 725)
ORDER BY b.map_id, b.boss_id, b.difficulty_mask;

-- Verify the item_script_names binding after selecting a dedicated, soulbound
-- Keystone item template. A missing row means the item has not been bound yet.
SELECT
    s.Id AS item_entry,
    i.name AS item_name,
    i.bonding,
    i.flags,
    CASE WHEN i.entry IS NULL THEN 'MISSING_ITEM_TEMPLATE'
         WHEN i.bonding <> 1 THEN 'NOT_BIND_ON_PICKUP'
         ELSE 'OK' END AS item_status
FROM item_script_names s
LEFT JOIN item_template i ON i.entry = s.Id
WHERE s.ScriptName = 'item_keystone_pilot';
