-- Enable the Keystone pilot only when live World DB and Character DB gates pass.
-- Run AFTER world/005_pilot_readiness_audit.sql and review its result sets.
-- This migration is idempotent. It never enables only one difficulty of a map.
-- MySQL 5.7 compatible; requires access to both world and characters schemas.

USE `characters1`;

UPDATE keystone_dungeon_config cfg
INNER JOIN
(
    SELECT
        map_id,
        MIN(available_forces) AS min_available_forces,
        COUNT(*) AS difficulty_count,
        SUM(missing_template_count) AS missing_template_count,
        SUM(missing_spawn_count) AS missing_spawn_count
    FROM
    (
        SELECT
            f.map_id,
            d.diff_mask,
            SUM(CASE WHEN c.guid IS NULL THEN 0 ELSE f.forces_value END) AS available_forces,
            COUNT(DISTINCT CASE WHEN ct.entry IS NULL THEN f.creature_entry ELSE NULL END) AS missing_template_count,
            COUNT(DISTINCT CASE WHEN c.guid IS NULL THEN f.creature_entry ELSE NULL END) AS missing_spawn_count
        FROM keystone_creature_forces f
        INNER JOIN
        (
            SELECT 1 AS diff_mask
            UNION ALL SELECT 2
        ) d ON (f.difficulty_mask & d.diff_mask) <> 0
        LEFT JOIN world1.creature c
            ON c.map = f.map_id
            AND c.id = f.creature_entry
            AND (c.spawnMask & d.diff_mask) <> 0
        LEFT JOIN world1.creature_template ct
            ON ct.entry = f.creature_entry
        WHERE f.map_id IN (645, 725)
        GROUP BY f.map_id, d.diff_mask
    ) force_totals
    GROUP BY map_id
) readiness
    ON readiness.map_id = cfg.map_id
SET cfg.enabled = 1
WHERE cfg.map_id IN (645, 725)
  AND readiness.difficulty_count = 2
  AND readiness.min_available_forces >= cfg.required_forces
  AND readiness.missing_template_count = 0
  AND readiness.missing_spawn_count = 0
  AND EXISTS
  (
      SELECT 1 FROM world1.item_template i
      INNER JOIN world1.item_script_names s ON s.Id = i.entry
      WHERE i.entry = 1007000
        AND i.bonding = 1
        AND (COALESCE(i.spellid_1, 0) <> 0 OR COALESCE(i.spellid_2, 0) <> 0
          OR COALESCE(i.spellid_3, 0) <> 0 OR COALESCE(i.spellid_4, 0) <> 0
          OR COALESCE(i.spellid_5, 0) <> 0)
        AND s.ScriptName = 'item_keystone_pilot'
  )
  AND EXISTS
  (
      SELECT 1 FROM world1.creature_template
      WHERE entry = 900001
        AND ScriptName = 'npc_keystone_steward'
        AND (npcflag & 1) <> 0
  )
  AND NOT EXISTS
  (
      SELECT 1
      FROM keystone_boss_data b
      LEFT JOIN world1.creature_template ct ON ct.entry = b.creature_entry
      WHERE b.map_id = cfg.map_id
        AND ct.entry IS NULL
  );

-- Read back the final gate result. enabled=1 is required before in-game testing.
SELECT map_id, enabled, required_forces, time_limit_seconds
FROM keystone_dungeon_config
WHERE map_id IN (645, 725)
ORDER BY map_id;
