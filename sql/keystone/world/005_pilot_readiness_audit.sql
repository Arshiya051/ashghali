-- Keystone Pilot live readiness audit (READ ONLY).
-- Run after importing the Keystone character/world migrations.
-- This script does not change any table or enable a dungeon.

USE `world1`;

-- 1) The item must exist, be bound on pickup, and be bound to the intended script.
SELECT
    expected.item_entry,
    i.name AS item_name,
    i.class,
    i.subclass,
    i.bonding,
    i.flags,
    i.spellid_1, i.spellid_2, i.spellid_3, i.spellid_4, i.spellid_5,
    s.ScriptName,
    CASE
        WHEN i.entry IS NULL THEN 'MISSING_ITEM_TEMPLATE'
        WHEN i.bonding <> 1 THEN 'NOT_BIND_ON_PICKUP'
        WHEN COALESCE(i.spellid_1, 0) = 0 AND COALESCE(i.spellid_2, 0) = 0
         AND COALESCE(i.spellid_3, 0) = 0 AND COALESCE(i.spellid_4, 0) = 0
         AND COALESCE(i.spellid_5, 0) = 0 THEN 'NO_CLIENT_USE_SPELL_CHECK_ITEM_USABILITY'
        WHEN s.ScriptName IS NULL THEN 'MISSING_SCRIPT_BINDING'
        WHEN s.ScriptName <> 'item_keystone_pilot' THEN 'SCRIPT_BINDING_CONFLICT'
        ELSE 'OK'
    END AS readiness
FROM (SELECT 1007000 AS item_entry) expected
LEFT JOIN item_template i ON i.entry = expected.item_entry
LEFT JOIN item_script_names s ON s.Id = expected.item_entry;

-- 2) NPC template and gossip script binding.
SELECT
    expected.npc_entry,
    ct.name,
    ct.npcflag,
    ct.ScriptName,
    CASE
        WHEN ct.entry IS NULL THEN 'MISSING_NPC_TEMPLATE'
        WHEN (ct.npcflag & 1) = 0 THEN 'GOSSIP_FLAG_MISSING'
        WHEN ct.ScriptName <> 'npc_keystone_steward' THEN 'SCRIPT_BINDING_MISMATCH'
        ELSE 'OK'
    END AS readiness
FROM (SELECT 900001 AS npc_entry) expected
LEFT JOIN creature_template ct ON ct.entry = expected.npc_entry;

-- 3) Force rows against the actual live spawn inventory, independently for
-- Normal (1) and Heroic (2). The computed pool is SUM(spawn_count * force value).
SELECT
    expected.map_id,
    expected.diff_mask AS difficulty_mask,
    cfg.required_forces,
    COALESCE(pool.available_forces, 0) AS available_forces,
    CASE
        WHEN cfg.map_id IS NULL THEN 'MISSING_DUNGEON_CONFIG'
        WHEN pool.available_forces IS NULL THEN 'MISSING_FORCE_POOL'
        WHEN pool.available_forces < cfg.required_forces THEN 'INSUFFICIENT_LIVE_FORCES'
        ELSE 'OK'
    END AS readiness
FROM
(
    SELECT 645 AS map_id, 1 AS diff_mask
    UNION ALL SELECT 645, 2
    UNION ALL SELECT 725, 1
    UNION ALL SELECT 725, 2
) expected
LEFT JOIN characters1.keystone_dungeon_config cfg
    ON cfg.map_id = expected.map_id
LEFT JOIN
(
    SELECT
        f.map_id,
        d.diff_mask,
        SUM(CASE WHEN c.guid IS NULL THEN 0 ELSE f.forces_value END) AS available_forces
    FROM characters1.keystone_creature_forces f
    INNER JOIN
    (
        SELECT 1 AS diff_mask
        UNION ALL SELECT 2
    ) d ON (f.difficulty_mask & d.diff_mask) <> 0
    LEFT JOIN creature c
        ON c.map = f.map_id
        AND c.id = f.creature_entry
        AND (c.spawnMask & d.diff_mask) <> 0
    GROUP BY f.map_id, d.diff_mask
) pool
    ON pool.map_id = expected.map_id
    AND pool.diff_mask = expected.diff_mask
ORDER BY expected.map_id, expected.diff_mask;

-- 4) Per-entry audit: missing templates and entries with no live spawn.
SELECT
    f.map_id,
    f.difficulty_mask,
    f.creature_entry,
    ct.name,
    f.forces_value,
    COUNT(c.guid) AS matching_live_spawns,
    CASE
        WHEN ct.entry IS NULL THEN 'MISSING_CREATURE_TEMPLATE'
        WHEN COUNT(c.guid) = 0 THEN 'NO_MATCHING_LIVE_SPAWN'
        ELSE 'OK'
    END AS readiness
FROM characters1.keystone_creature_forces f
LEFT JOIN creature_template ct ON ct.entry = f.creature_entry
LEFT JOIN creature c
    ON c.map = f.map_id
    AND c.id = f.creature_entry
    AND (c.spawnMask & f.difficulty_mask) <> 0
WHERE f.map_id IN (645, 725)
GROUP BY f.map_id, f.difficulty_mask, f.creature_entry, ct.entry, ct.name, f.forces_value
ORDER BY f.map_id, f.difficulty_mask, f.creature_entry;

-- 5) Boss template coverage.
SELECT
    b.map_id,
    b.difficulty_mask,
    b.boss_id,
    b.creature_entry,
    ct.name,
    CASE WHEN ct.entry IS NULL THEN 'MISSING_BOSS_TEMPLATE' ELSE 'OK' END AS readiness
FROM characters1.keystone_boss_data b
LEFT JOIN creature_template ct ON ct.entry = b.creature_entry
WHERE b.map_id IN (645, 725)
ORDER BY b.map_id, b.difficulty_mask, b.boss_id;

-- 6) Final script/template count summary.
SELECT
    (SELECT COUNT(*) FROM item_script_names WHERE Id = 1007000 AND ScriptName = 'item_keystone_pilot') AS item_binding_ok,
    (SELECT COUNT(*) FROM creature_template WHERE entry = 900001 AND ScriptName = 'npc_keystone_steward' AND (npcflag & 1) <> 0) AS steward_ok,
    (SELECT COUNT(*) FROM characters1.keystone_dungeon_config WHERE map_id IN (645, 725)) AS pilot_config_rows;
