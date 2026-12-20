-- ============================================================================
-- PARS-WOW | Blackrock Caverns (Map 645) Enemy Forces live audit
-- READ ONLY. Run against world1 after the Keystone Character DB migrations.
-- This script does not change creature spawns, templates, or Keystone config.
--
-- Purpose:
--   1) Show the exact Heroic spawn inventory for BRC.
--   2) List every spawned creature entry not currently configured for forces
--      and not mapped as a boss, for manual classification.
--   3) Show the maximum available points from the currently configured pool.
--
-- Do not automatically add every unconfigured row: some are bosses, pets,
-- triggers, encounter helpers, stalkers, or neutral NPCs.
-- ============================================================================

USE `world1`;

-- 1) Complete Heroic spawn inventory, grouped by entry and spawn/phase mask.
SELECT
    c.map AS map_id,
    c.id AS creature_entry,
    ct.name AS creature_name,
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
        WHEN boss.creature_entry IS NOT NULL THEN 'BOSS'
        WHEN force_row.creature_entry IS NOT NULL THEN 'FORCE_CONFIGURED'
        WHEN (ct.flags_extra & 1) <> 0 THEN 'DUNGEON_BOSS_FLAG'
        WHEN (ct.npcflag <> 0) THEN 'NPC_SERVICE_REVIEW'
        ELSE 'UNCLASSIFIED_REVIEW'
    END AS keystone_classification
FROM creature c
INNER JOIN creature_template ct ON ct.entry = c.id
LEFT JOIN
(
    SELECT DISTINCT map_id, creature_entry
    FROM characters1.keystone_creature_forces
    WHERE map_id = 645 AND (difficulty_mask & 2) <> 0
) force_row
    ON force_row.map_id = c.map AND force_row.creature_entry = c.id
LEFT JOIN
(
    SELECT DISTINCT map_id, creature_entry
    FROM characters1.keystone_boss_data
    WHERE map_id = 645 AND (difficulty_mask & 2) <> 0
) boss
    ON boss.map_id = c.map AND boss.creature_entry = c.id
WHERE c.map = 645
  AND (c.spawnMask & 2) <> 0
GROUP BY
    c.map, c.id, ct.name, c.spawnMask, c.phaseMask,
    ct.faction_A, ct.faction_H, ct.npcflag, ct.rank, ct.type,
    ct.type_flags, ct.flags_extra, ct.ScriptName,
    force_row.creature_entry, boss.creature_entry
ORDER BY keystone_classification, ct.name, c.id, c.spawnMask, c.phaseMask;

-- 2) Focused list of all Heroic spawned entries missing from both force and
-- boss configuration. These rows explain which live mobs cannot currently
-- contribute Enemy Forces; review their role before assigning points.
SELECT
    c.id AS creature_entry,
    ct.name AS creature_name,
    COUNT(*) AS live_spawn_count,
    GROUP_CONCAT(DISTINCT c.spawnMask ORDER BY c.spawnMask) AS spawn_masks,
    GROUP_CONCAT(DISTINCT c.phaseMask ORDER BY c.phaseMask) AS phase_masks,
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
    WHERE map_id = 645 AND (difficulty_mask & 2) <> 0
) force_row
    ON force_row.map_id = c.map AND force_row.creature_entry = c.id
LEFT JOIN
(
    SELECT DISTINCT map_id, creature_entry
    FROM characters1.keystone_boss_data
    WHERE map_id = 645 AND (difficulty_mask & 2) <> 0
) boss
    ON boss.map_id = c.map AND boss.creature_entry = c.id
WHERE c.map = 645
  AND (c.spawnMask & 2) <> 0
  AND force_row.creature_entry IS NULL
  AND boss.creature_entry IS NULL
GROUP BY
    c.id, ct.name, ct.faction_A, ct.faction_H, ct.npcflag, ct.rank,
    ct.type, ct.type_flags, ct.flags_extra, ct.ScriptName
ORDER BY live_spawn_count DESC, ct.name, c.id;

-- 3) Configured Heroic force pool by entry, showing each entry's possible
-- contribution and confirming the live spawn count used by the audit.
SELECT
    f.creature_entry,
    ct.name AS creature_name,
    f.forces_value,
    COUNT(c.guid) AS matching_heroic_spawns,
    COUNT(c.guid) * f.forces_value AS maximum_force_points
FROM characters1.keystone_creature_forces f
LEFT JOIN creature_template ct ON ct.entry = f.creature_entry
LEFT JOIN creature c
    ON c.map = f.map_id
   AND c.id = f.creature_entry
   AND (c.spawnMask & 2) <> 0
WHERE f.map_id = 645
  AND (f.difficulty_mask & 2) <> 0
GROUP BY f.creature_entry, ct.name, f.forces_value
ORDER BY f.creature_entry;

-- 4) Overall Heroic pool and configured target.
SELECT
    cfg.required_forces,
    COALESCE(SUM(spawn_totals.maximum_force_points), 0) AS available_configured_forces,
    CASE WHEN COALESCE(SUM(spawn_totals.maximum_force_points), 0) >= cfg.required_forces
         THEN 'TARGET_REACHABLE_FROM_CONFIGURED_POOL'
         ELSE 'CONFIGURED_POOL_BELOW_TARGET'
    END AS pool_status
FROM characters1.keystone_dungeon_config cfg
LEFT JOIN
(
    SELECT
        f.map_id,
        SUM(entry_totals.spawn_count * f.forces_value) AS maximum_force_points
    FROM characters1.keystone_creature_forces f
    INNER JOIN
    (
        SELECT map, id, COUNT(*) AS spawn_count
        FROM creature
        WHERE map = 645 AND (spawnMask & 2) <> 0
        GROUP BY map, id
    ) entry_totals
        ON entry_totals.map = f.map_id
       AND entry_totals.id = f.creature_entry
    WHERE f.map_id = 645
      AND (f.difficulty_mask & 2) <> 0
    GROUP BY f.map_id
) spawn_totals
    ON spawn_totals.map_id = cfg.map_id
WHERE cfg.map_id = 645
GROUP BY cfg.required_forces;
