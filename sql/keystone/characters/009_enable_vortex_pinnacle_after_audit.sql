-- ============================================================================
-- PARS-WOW | Conditional activation gate for The Vortex Pinnacle (Map 657)
-- Target: characters1 | Run only AFTER reviewing world/013_vortex_pinnacle_readiness_audit.sql.
-- This script never force-enables an incomplete configuration.
-- ============================================================================

USE `characters1`;

UPDATE `keystone_dungeon_config` cfg
SET cfg.`enabled` = 1
WHERE cfg.`map_id` = 657
  AND cfg.`required_forces` > 0
  -- Exactly three contiguous boss slots (0,1,2), all templates and Heroic
  -- database spawns must exist.
  AND
  (
      SELECT COUNT(DISTINCT b.boss_id)
      FROM `keystone_boss_data` b
      INNER JOIN world1.`creature_template` ct
          ON ct.entry = b.creature_entry
      INNER JOIN world1.`creature` c
          ON c.map = b.map_id
         AND c.id = b.creature_entry
         AND (c.spawnMask & 2) <> 0
      WHERE b.map_id = 657 AND (b.difficulty_mask & 2) <> 0
  ) = 3
  AND
  (
      SELECT COUNT(DISTINCT b.boss_id)
      FROM `keystone_boss_data` b
      WHERE b.map_id = 657 AND (b.difficulty_mask & 2) <> 0
        AND b.boss_id IN (0,1,2)
  ) = 3
  -- Every configured Heroic force entry must resolve to a template and at
  -- least one matching Heroic DB spawn.
  AND NOT EXISTS
  (
      SELECT 1
      FROM `keystone_creature_forces` f
      LEFT JOIN world1.`creature_template` ct
          ON ct.entry = f.creature_entry
      LEFT JOIN world1.`creature` c
          ON c.map = f.map_id
         AND c.id = f.creature_entry
         AND (c.spawnMask & 2) <> 0
      WHERE f.map_id = 657
        AND (f.difficulty_mask & 2) <> 0
        AND (ct.entry IS NULL OR c.guid IS NULL)
  )
  -- Configured spawn-weighted pool must meet the target.
  AND
  (
      SELECT COALESCE(SUM(pool.spawn_count * f.forces_value), 0)
      FROM `keystone_creature_forces` f
      INNER JOIN
      (
          SELECT map, id, COUNT(*) AS spawn_count
          FROM world1.`creature`
          WHERE map = 657 AND (spawnMask & 2) <> 0
          GROUP BY map, id
      ) pool
          ON pool.map = f.map_id AND pool.id = f.creature_entry
      WHERE f.map_id = 657 AND (f.difficulty_mask & 2) <> 0
  ) >= cfg.`required_forces`
  -- The Vortex Pinnacle key range must exist and be bound to the script.
  AND
  (
      SELECT COUNT(*)
      FROM world1.`item_template` i
      INNER JOIN world1.`item_script_names` s ON s.Id = i.entry
      WHERE i.entry BETWEEN 1007039 AND 1007057
        AND s.ScriptName = 'item_keystone_pilot'
  ) = 19;

-- Read back the activation result. enabled=1 is required for in-game testing.
SELECT map_id, enabled, required_forces, time_limit_seconds,
       min_keystone_level, max_keystone_level
FROM keystone_dungeon_config
WHERE map_id = 657;
