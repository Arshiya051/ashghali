-- READ-ONLY inventory query for the Keystone Pilot maps.
-- Run against the live World database: world1.
-- spawn_count is informational only. Do NOT derive Enemy Forces values from it.
USE `world1`;

SELECT
    c.map AS map_id, c.id AS creature_entry, ct.name, ct.rank,
    ct.minlevel, ct.maxlevel, ct.flags_extra, COUNT(*) AS spawn_count
FROM creature c
INNER JOIN creature_template ct ON ct.entry = c.id
WHERE c.map IN (645, 725)
GROUP BY c.map, c.id, ct.name, ct.rank, ct.minlevel, ct.maxlevel, ct.flags_extra
ORDER BY c.map, ct.rank DESC, ct.name, c.id;

SELECT
    c.guid AS spawn_guid, c.id AS creature_entry, ct.name,
    c.map AS map_id, c.zone, c.area, c.spawnMask, c.phaseMask,
    ct.rank, ct.minlevel, ct.maxlevel, ct.type, ct.type_flags,
    ct.npcflag, ct.unit_flags, ct.flags_extra, ct.VehicleId,
    ct.AIName, ct.ScriptName, ct.InhabitType
FROM creature c
INNER JOIN creature_template ct ON ct.entry = c.id
WHERE c.map IN (645, 725)
ORDER BY c.map, ct.rank DESC, ct.name, c.id, c.guid;

-- Verify boss mappings in characters1 against World creature templates.
SELECT
    b.map_id, b.difficulty_mask, b.boss_id, b.creature_entry,
    ct.name AS creature_name,
    CASE WHEN ct.entry IS NULL THEN 'MISSING_TEMPLATE' ELSE 'OK' END AS template_status
FROM characters1.keystone_boss_data b
LEFT JOIN creature_template ct ON ct.entry = b.creature_entry
WHERE b.map_id IN (645, 725)
ORDER BY b.map_id, b.boss_id, b.difficulty_mask;

SELECT
    s.Id AS item_entry, i.name AS item_name, i.bonding, i.flags,
    CASE WHEN i.entry IS NULL THEN 'MISSING_ITEM_TEMPLATE'
         WHEN i.bonding <> 1 THEN 'NOT_BIND_ON_PICKUP'
         ELSE 'OK' END AS item_status
FROM item_script_names s
LEFT JOIN item_template i ON i.entry = s.Id
WHERE s.ScriptName = 'item_keystone_pilot';
