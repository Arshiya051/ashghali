-- ============================================================================
-- PARS-WOW | The Vortex Pinnacle (Map 657) Keystone readiness audit
-- Run against world1 AFTER characters/008_vortex_pinnacle_keystone.sql.
-- READ ONLY: does not enable the map or modify any game/Keystone data.
--
-- Review the Heroic spawn inventory and all difficulty_entry mappings before
-- enabling. Runtime credit uses the creature entry visible in the instance,
-- which may be a difficulty variant rather than the base creature.id.
-- ============================================================================

USE `world1`;

-- 1) Every database spawn in Heroic Vortex Pinnacle, with runtime difficulty
-- variants and classification against the configured force/boss tables.
SELECT
    c.map AS map_id,
    c.id AS base_spawn_entry,
    ct.name AS base_creature_name,
    ct.difficulty_entry_1,
    ct.difficulty_entry_2,
    ct.difficulty_entry_3,
    c.spawnMask,
    c.phaseMask,
    ct.faction_A,
    ct.faction_H,
    ct.npcflag,
    ct.rank,
    ct.type,
    ct.type_flags,
    ct.flags_extra,
    ct.ScriptName,
    COUNT(*) AS live_spawn_count,
    CASE
        WHEN boss.creature_entry IS NOT NULL THEN 'BOSS_CONFIGURED'
        WHEN force_row.creature_entry IS NOT NULL THEN 'FORCE_CONFIGURED'
        WHEN (ct.flags_extra & 1) <> 0 THEN 'DUNGEON_BOSS_FLAG_REVIEW'
        WHEN ct.npcflag <> 0 THEN 'NPC_SERVICE_REVIEW'
        ELSE 'UNCLASSIFIED_REVIEW'
    END AS keystone_classification
FROM creature c
INNER JOIN creature_template ct ON ct.entry = c.id
LEFT JOIN
(
    SELECT DISTINCT map_id, creature_entry
    FROM characters1.keystone_creature_forces
    WHERE map_id = 657 AND (difficulty_mask & 2) <> 0
) force_row
    ON force_row.map_id = c.map AND force_row.creature_entry = c.id
LEFT JOIN
(
    SELECT DISTINCT map_id, creature_entry
    FROM characters1.keystone_boss_data
    WHERE map_id = 657 AND (difficulty_mask & 2) <> 0
) boss
    ON boss.map_id = c.map AND boss.creature_entry = c.id
WHERE c.map = 657
  AND (c.spawnMask & 2) <> 0
GROUP BY
    c.map, c.id, ct.name, ct.difficulty_entry_1, ct.difficulty_entry_2,
    ct.difficulty_entry_3, c.spawnMask, c.phaseMask, ct.faction_A,
    ct.faction_H, ct.npcflag, ct.rank, ct.type, ct.type_flags,
    ct.flags_extra, ct.ScriptName, force_row.creature_entry, boss.creature_entry
ORDER BY keystone_classification, ct.name, c.id;

-- 2) All Heroic base spawn entries absent from both force and boss mappings.
-- The output must be reviewed: some are scripted helpers, not trash.
SELECT
    c.id AS base_spawn_entry,
    ct.name AS base_creature_name,
    ct.difficulty_entry_1,
    ct.difficulty_entry_2,
    ct.difficulty_entry_3,
    COUNT(*) AS live_spawn_count,
    GROUP_CONCAT(DISTINCT c.spawnMask ORDER BY c.spawnMask) AS spawn_masks,
    ct.faction_A,
    ct.faction_H,
    ct.npcflag,
    ct.rank,
    ct.type,
    ct.type_flags,
    ct.flags_extra,
    ct.ScriptName
FROM creature c
INNER JOIN creature_template ct ON ct.entry = c.id
LEFT JOIN
(
    SELECT DISTINCT map_id, creature_entry
    FROM characters1.keystone_creature_forces
    WHERE map_id = 657 AND (difficulty_mask & 2) <> 0
) force_row
    ON force_row.map_id = c.map AND force_row.creature_entry = c.id
LEFT JOIN
(
    SELECT DISTINCT map_id, creature_entry
    FROM characters1.keystone_boss_data
    WHERE map_id = 657 AND (difficulty_mask & 2) <> 0
) boss
    ON boss.map_id = c.map AND boss.creature_entry = c.id
WHERE c.map = 657
  AND (c.spawnMask & 2) <> 0
  AND force_row.creature_entry IS NULL
  AND boss.creature_entry IS NULL
GROUP BY
    c.id, ct.name, ct.difficulty_entry_1, ct.difficulty_entry_2,
    ct.difficulty_entry_3, ct.faction_A, ct.faction_H, ct.npcflag,
    ct.rank, ct.type, ct.type_flags, ct.flags_extra, ct.ScriptName
ORDER BY live_spawn_count DESC, ct.name, c.id;

-- 3) Configured Heroic force pool and per-entry availability.
SELECT
    f.creature_entry AS configured_runtime_entry,
    ct.name AS configured_creature_name,
    f.forces_value,
    COUNT(c.guid) AS matching_base_spawns,
    COUNT(c.guid) * f.forces_value AS maximum_force_points
FROM characters1.keystone_creature_forces f
LEFT JOIN creature_template ct ON ct.entry = f.creature_entry
LEFT JOIN creature c
    ON c.map = f.map_id
   AND c.id = f.creature_entry
   AND (c.spawnMask & 2) <> 0
WHERE f.map_id = 657
  AND (f.difficulty_mask & 2) <> 0
GROUP BY f.creature_entry, ct.name, f.forces_value
ORDER BY f.creature_entry;

-- 4) Boss templates and Heroic spawn availability.
SELECT
    b.boss_id,
    b.creature_entry,
    ct.name AS boss_name,
    ct.difficulty_entry_1,
    ct.difficulty_entry_2,
    ct.difficulty_entry_3,
    COUNT(c.guid) AS matching_heroic_spawns
FROM characters1.keystone_boss_data b
LEFT JOIN creature_template ct ON ct.entry = b.creature_entry
LEFT JOIN creature c
    ON c.map = b.map_id
   AND c.id = b.creature_entry
   AND (c.spawnMask & 2) <> 0
WHERE b.map_id = 657
  AND (b.difficulty_mask & 2) <> 0
GROUP BY
    b.boss_id, b.creature_entry, ct.name,
    ct.difficulty_entry_1, ct.difficulty_entry_2, ct.difficulty_entry_3
ORDER BY b.boss_id;

-- 5) Summary: target must be <= available points; every configured row must
-- resolve to a template and at least one Heroic spawn.
SELECT
    cfg.required_forces,
    COALESCE(SUM(spawn_pool.spawn_count * spawn_pool.forces_value), 0) AS available_configured_forces,
    SUM(CASE WHEN ct.entry IS NULL THEN 1 ELSE 0 END) AS missing_force_templates,
    SUM(CASE WHEN spawn_pool.spawn_count = 0 OR spawn_pool.spawn_count IS NULL THEN 1 ELSE 0 END) AS force_entries_without_heroic_spawn,
    CASE
        WHEN COALESCE(SUM(spawn_pool.spawn_count * spawn_pool.forces_value), 0) >= cfg.required_forces
         AND SUM(CASE WHEN ct.entry IS NULL THEN 1 ELSE 0 END) = 0
         AND SUM(CASE WHEN spawn_pool.spawn_count = 0 OR spawn_pool.spawn_count IS NULL THEN 1 ELSE 0 END) = 0
        THEN 'CONFIGURED_POOL_PASSES_BASIC_GATE'
        ELSE 'DO_NOT_ENABLE_YET'
    END AS basic_gate
FROM characters1.keystone_dungeon_config cfg
LEFT JOIN characters1.keystone_creature_forces f
    ON f.map_id = cfg.map_id AND (f.difficulty_mask & 2) <> 0
LEFT JOIN creature_template ct ON ct.entry = f.creature_entry
LEFT JOIN
(
    SELECT c.map, c.id, COUNT(*) AS spawn_count
    FROM creature c
    WHERE c.map = 657 AND (c.spawnMask & 2) <> 0
    GROUP BY c.map, c.id
) spawn_pool
    ON spawn_pool.map = f.map_id AND spawn_pool.id = f.creature_entry
WHERE cfg.map_id = 657
GROUP BY cfg.required_forces;

-- 6) Boss mapping validation. Expected: exactly 3 boss slots, each with a
-- valid creature template and at least one Heroic database spawn.
SELECT
    COUNT(*) AS configured_boss_slots,
    SUM(ct.entry IS NULL) AS missing_boss_templates,
    SUM(COALESCE(spawn_count, 0) = 0) AS bosses_without_heroic_spawn
FROM characters1.keystone_boss_data b
LEFT JOIN creature_template ct ON ct.entry = b.creature_entry
LEFT JOIN
(
    SELECT map, id, COUNT(*) AS spawn_count
    FROM creature
    WHERE map = 657 AND (spawnMask & 2) <> 0
    GROUP BY map, id
) s ON s.map = b.map_id AND s.id = b.creature_entry
WHERE b.map_id = 657 AND (b.difficulty_mask & 2) <> 0;
