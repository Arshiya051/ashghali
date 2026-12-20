-- ============================================================================
-- PARS-WOW | Keystone objective audit for Blackrock Caverns (645) and
-- The Vortex Pinnacle (657).
-- Target: world1; READ ONLY. Does not alter configuration or enable a dungeon.
--
-- Run after the corresponding Character-side Keystone seed migrations.
-- The audit deliberately lists every Heroic database spawn, its difficulty
-- variants, and whether the runtime entry is represented in the boss/force
-- objective tables. Review UNCLASSIFIED rows; do not assume every row is trash.
-- ============================================================================
USE `world1`;

-- 1) Full Heroic spawn inventory. A spawn is marked configured if either its
-- base entry OR one of its difficulty_entry variants appears in the objective
-- table. This catches mappings that the older base-entry-only audit missed.
SELECT
    c.map AS map_id,
    c.guid AS spawn_guid,
    c.id AS base_entry,
    ct.name AS base_name,
    ct.difficulty_entry_1,
    ct.difficulty_entry_2,
    ct.difficulty_entry_3,
    CASE
        WHEN b.creature_entry IS NOT NULL THEN 'BOSS_CONFIGURED'
        WHEN f.creature_entry IS NOT NULL THEN 'FORCE_CONFIGURED'
        WHEN (ct.flags_extra & 1) <> 0 THEN 'BOSS_FLAG_REVIEW'
        WHEN ct.npcflag <> 0 THEN 'NPC_SERVICE_REVIEW'
        WHEN ct.ScriptName <> '' OR ct.AIName <> '' THEN 'SCRIPTED_REVIEW'
        ELSE 'UNCLASSIFIED_REVIEW'
    END AS objective_status,
    COALESCE(b.creature_entry, f.creature_entry) AS matched_runtime_entry
FROM creature c
INNER JOIN creature_template ct ON ct.entry = c.id
LEFT JOIN characters1.keystone_boss_data b
    ON b.map_id = c.map AND (b.difficulty_mask & 2) <> 0
    AND b.creature_entry IN
        (c.id, ct.difficulty_entry_1, ct.difficulty_entry_2, ct.difficulty_entry_3)
LEFT JOIN characters1.keystone_creature_forces f
    ON f.map_id = c.map AND (f.difficulty_mask & 2) <> 0
    AND f.creature_entry IN
        (c.id, ct.difficulty_entry_1, ct.difficulty_entry_2, ct.difficulty_entry_3)
WHERE c.map IN (645, 657)
  AND (c.spawnMask & 2) <> 0
ORDER BY c.map, objective_status, ct.name, c.id, c.guid;

-- 2) Heroic force pool per map, counting each live DB spawn once when either
-- its base entry or a difficulty variant matches a configured runtime entry.
SELECT
    cfg.map_id,
    cfg.required_forces,
    COALESCE(SUM(spawn_rows.spawn_count * f.forces_value), 0) AS configured_available_forces,
    CASE
        WHEN COALESCE(SUM(spawn_rows.spawn_count * f.forces_value), 0) >= cfg.required_forces
        THEN 'TARGET_WITHIN_CONFIGURED_POOL'
        ELSE 'TARGET_EXCEEDS_CONFIGURED_POOL'
    END AS pool_status
FROM characters1.keystone_dungeon_config cfg
LEFT JOIN characters1.keystone_creature_forces f
    ON f.map_id = cfg.map_id AND (f.difficulty_mask & 2) <> 0
LEFT JOIN
(
    SELECT
        c.map,
        c.id AS base_entry,
        ct.difficulty_entry_1,
        ct.difficulty_entry_2,
        ct.difficulty_entry_3,
        COUNT(*) AS spawn_count
    FROM creature c
    INNER JOIN creature_template ct ON ct.entry = c.id
    WHERE c.map IN (645, 657)
      AND (c.spawnMask & 2) <> 0
    GROUP BY c.map, c.id, ct.difficulty_entry_1,
             ct.difficulty_entry_2, ct.difficulty_entry_3
) spawn_rows
    ON spawn_rows.map = f.map_id
   AND f.creature_entry IN
       (spawn_rows.base_entry, spawn_rows.difficulty_entry_1,
        spawn_rows.difficulty_entry_2, spawn_rows.difficulty_entry_3)
WHERE cfg.map_id IN (645, 657)
GROUP BY cfg.map_id, cfg.required_forces
ORDER BY cfg.map_id;

-- 3) Per configured force entry: template, base/variant spawn coverage, and
-- weighted points. A zero count means the configured entry cannot be credited
-- from any Heroic DB spawn under the current runtime entry mapping.
SELECT
    f.map_id,
    f.creature_entry AS runtime_entry,
    rt.name AS runtime_name,
    f.forces_value,
    COUNT(DISTINCT CASE
        WHEN f.creature_entry IN
            (c.id, base_ct.difficulty_entry_1,
             base_ct.difficulty_entry_2, base_ct.difficulty_entry_3)
        THEN c.guid ELSE NULL END) AS matching_heroic_spawn_count,
    COUNT(DISTINCT CASE
        WHEN f.creature_entry IN
            (c.id, base_ct.difficulty_entry_1,
             base_ct.difficulty_entry_2, base_ct.difficulty_entry_3)
        THEN c.guid ELSE NULL END) * f.forces_value AS available_force_points,
    CASE
        WHEN rt.entry IS NULL THEN 'MISSING_RUNTIME_TEMPLATE'
        WHEN COUNT(DISTINCT c.guid) = 0 THEN 'NO_MATCHING_HEROIC_SPAWN'
        ELSE 'OK'
    END AS audit_status
FROM characters1.keystone_creature_forces f
LEFT JOIN creature_template rt ON rt.entry = f.creature_entry
LEFT JOIN creature c
    ON c.map = f.map_id AND (c.spawnMask & 2) <> 0
LEFT JOIN creature_template base_ct ON base_ct.entry = c.id
WHERE f.map_id IN (645, 657)
  AND (f.difficulty_mask & 2) <> 0
GROUP BY f.map_id, f.creature_entry, rt.entry, rt.name, f.forces_value
ORDER BY f.map_id, audit_status, f.creature_entry;

-- 4) Boss slots: the numeric boss_id must match the instance script encounter
-- slot (SetBossState index), while creature_entry must match the runtime boss.
-- Variant coverage is included for Heroic spawns.
SELECT
    b.map_id,
    b.boss_id AS encounter_slot,
    b.creature_entry AS configured_runtime_entry,
    rt.name AS boss_name,
    COUNT(DISTINCT CASE
        WHEN b.creature_entry IN
            (c.id, base_ct.difficulty_entry_1,
             base_ct.difficulty_entry_2, base_ct.difficulty_entry_3)
        THEN c.guid ELSE NULL END) AS matching_heroic_spawn_count,
    CASE
        WHEN rt.entry IS NULL THEN 'MISSING_BOSS_TEMPLATE'
        WHEN COUNT(DISTINCT CASE
            WHEN b.creature_entry IN
                (c.id, base_ct.difficulty_entry_1,
                 base_ct.difficulty_entry_2, base_ct.difficulty_entry_3)
            THEN c.guid ELSE NULL END) = 0 THEN 'NO_MATCHING_HEROIC_SPAWN'
        ELSE 'OK'
    END AS audit_status
FROM characters1.keystone_boss_data b
LEFT JOIN creature_template rt ON rt.entry = b.creature_entry
LEFT JOIN creature c
    ON c.map = b.map_id AND (c.spawnMask & 2) <> 0
LEFT JOIN creature_template base_ct ON base_ct.entry = c.id
WHERE b.map_id IN (645, 657)
  AND (b.difficulty_mask & 2) <> 0
GROUP BY b.map_id, b.boss_id, b.creature_entry, rt.entry, rt.name
ORDER BY b.map_id, b.boss_id;

-- 5) Boss slot continuity: expected slots are zero-based and contiguous.
SELECT
    map_id,
    COUNT(*) AS boss_slot_count,
    MIN(boss_id) AS first_slot,
    MAX(boss_id) AS last_slot,
    CASE
        WHEN MIN(boss_id) = 0 AND MAX(boss_id) = COUNT(*) - 1
        THEN 'CONTIGUOUS'
        ELSE 'INVALID_SLOT_SEQUENCE'
    END AS slot_status
FROM characters1.keystone_boss_data
WHERE map_id IN (645, 657)
  AND (difficulty_mask & 2) <> 0
GROUP BY map_id
ORDER BY map_id;

-- 6) Compact list of Heroic spawn rows not covered by either objective table.
-- These must be manually classified: genuine trash must be added to forces;
-- bosses must be mapped to the matching encounter slot; helpers/NPCs remain
-- excluded. Never bulk-add this result as Enemy Forces.
SELECT
    c.map AS map_id,
    c.id AS base_entry,
    ct.name,
    ct.difficulty_entry_1,
    ct.difficulty_entry_2,
    ct.difficulty_entry_3,
    COUNT(*) AS heroic_spawn_count,
    ct.rank,
    ct.npcflag,
    ct.flags_extra,
    ct.ScriptName,
    ct.AIName
FROM creature c
INNER JOIN creature_template ct ON ct.entry = c.id
LEFT JOIN characters1.keystone_boss_data b
    ON b.map_id = c.map AND (b.difficulty_mask & 2) <> 0
    AND b.creature_entry IN
        (c.id, ct.difficulty_entry_1, ct.difficulty_entry_2, ct.difficulty_entry_3)
LEFT JOIN characters1.keystone_creature_forces f
    ON f.map_id = c.map AND (f.difficulty_mask & 2) <> 0
    AND f.creature_entry IN
        (c.id, ct.difficulty_entry_1, ct.difficulty_entry_2, ct.difficulty_entry_3)
WHERE c.map IN (645, 657)
  AND (c.spawnMask & 2) <> 0
  AND b.creature_entry IS NULL
  AND f.creature_entry IS NULL
GROUP BY c.map, c.id, ct.name, ct.difficulty_entry_1,
         ct.difficulty_entry_2, ct.difficulty_entry_3,
         ct.rank, ct.npcflag, ct.flags_extra, ct.ScriptName, ct.AIName
ORDER BY c.map, heroic_spawn_count DESC, ct.name, c.id;
