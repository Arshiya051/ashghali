-- ============================================================================
-- PARS-WOW | Throne of the Tides Keystone objectives (Map 643)
-- Target: characters1; authoritative spawn/template source: world1.
-- MySQL 5.7 / SQLyog compatible. Safe to re-run.
--
-- Live Heroic inventory review:
--   79 Heroic spawn rows.
--   5 instance boss-state slots.
--   13 hostile trash entries covering 60 live spawns.
--   Remaining rows are Ozumat/tentacle helpers and event objects.
--   required_forces = CEIL(60 * 0.80) = 48.
--
-- Boss slots follow throne_of_the_tides.h:
--   0 Lady Naz'jar, 1 Commander Ulthok, 2 Erunak Stonespeaker,
--   3 Mindbender Ghur'sha, 4 Ozumat.
--   Ghur'sha is a vehicle passenger and Ozumat is summoned by the instance;
--   their creature templates exist but they have no ordinary creature spawn.
--
-- Run the all-dungeon item catalogue migration first. This file only enables
-- the map if all five boss templates, all force spawns, the instance script,
-- and all 19 item bindings pass their database checks.
-- ============================================================================

USE `characters1`;

START TRANSACTION;

INSERT IGNORE INTO `keystone_dungeon_config`
(
    map_id, enabled, time_limit_seconds, required_forces,
    health_damage_multiplier_per_level, min_keystone_level, max_keystone_level,
    two_upgrade_remaining_percent, three_upgrade_remaining_percent
)
VALUES (643, 0, 1800, 1, 1.0800, 2, 20, 40, 60);

DELETE FROM `keystone_boss_data` WHERE map_id = 643;
DELETE FROM `keystone_creature_forces` WHERE map_id = 643;

INSERT INTO `keystone_boss_data`
    (map_id, difficulty_mask, boss_id, creature_entry, display_order)
VALUES
    (643, 2, 0, 40586, 0), -- Lady Naz'jar
    (643, 2, 1, 40765, 1), -- Commander Ulthok
    (643, 2, 2, 40825, 2), -- Erunak Stonespeaker
    (643, 2, 3, 40788, 3), -- Mindbender Ghur'sha (vehicle passenger)
    (643, 2, 4, 44566, 4); -- Ozumat (summoned encounter boss)

INSERT INTO `keystone_creature_forces`
    (map_id, difficulty_mask, creature_entry, forces_value, is_boss)
VALUES
    (643, 2, 39616, 1, 0), -- Naz'jar Invader
    (643, 2, 39959, 1, 0), -- Lady Naz'jar (entrance gauntlet actor)
    (643, 2, 39960, 1, 0), -- Deep Murloc Drudge
    (643, 2, 40577, 1, 0), -- Naz'jar Sentinel
    (643, 2, 40579, 1, 0), -- Deep Murloc Hunter
    (643, 2, 40584, 1, 0), -- Naz'jar Invader
    (643, 2, 40634, 1, 0), -- Naz'jar Tempest Witch
    (643, 2, 40923, 1, 0), -- Unstable Corruption
    (643, 2, 40925, 1, 0), -- Tainted Sentry
    (643, 2, 40935, 1, 0), -- Gilgoblin Hunter
    (643, 2, 40943, 1, 0), -- Gilgoblin Aquamage
    (643, 2, 41096, 1, 0), -- Naz'jar Spiritmender
    (643, 2, 41139, 1, 0); -- Naz'jar Spiritmender

-- Spawn-weighted target from live Heroic world1 data:
-- SUM(force value for each matching spawn) = 60; target = 48.
UPDATE `keystone_dungeon_config` cfg
INNER JOIN
(
    SELECT
        f.map_id,
        CEIL(SUM(f.forces_value) * 0.80) AS required_forces
    FROM `keystone_creature_forces` f
    INNER JOIN `world1`.`creature` c
        ON c.map = f.map_id
       AND c.id = f.creature_entry
       AND (c.spawnMask & 2) <> 0
    WHERE f.map_id = 643
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
SET cfg.required_forces = GREATEST(1, pool.required_forces)
WHERE cfg.map_id = 643;

UPDATE `keystone_dungeon_config` cfg
SET cfg.enabled = 1
WHERE cfg.map_id = 643
  AND cfg.required_forces > 0
  AND EXISTS
  (
      SELECT 1
      FROM `world1`.`instance_template` it
      WHERE it.map = 643
        AND it.script = 'instance_throne_of_the_tides'
  )
  AND
  (
      SELECT COUNT(DISTINCT b.boss_id)
      FROM `keystone_boss_data` b
      INNER JOIN `world1`.`creature_template` ct
          ON ct.entry = b.creature_entry
      WHERE b.map_id = 643
        AND (b.difficulty_mask & 2) <> 0
        AND b.boss_id IN (0, 1, 2, 3, 4)
  ) = 5
  AND
  (
      SELECT COUNT(*)
      FROM `keystone_boss_data` b
      WHERE b.map_id = 643
        AND (b.difficulty_mask & 2) <> 0
  ) = 5
  AND
  (
      SELECT COUNT(DISTINCT b.boss_id)
      FROM `keystone_boss_data` b
      INNER JOIN `world1`.`creature` c
          ON c.map = b.map_id
         AND c.id = b.creature_entry
         AND (c.spawnMask & 2) <> 0
      WHERE b.map_id = 643
        AND (b.difficulty_mask & 2) <> 0
        AND b.boss_id IN (0, 1, 2)
  ) = 3
  AND NOT EXISTS
  (
      SELECT 1
      FROM `keystone_creature_forces` f
      LEFT JOIN `world1`.`creature_template` ct
          ON ct.entry = f.creature_entry
      LEFT JOIN `world1`.`creature` c
          ON c.map = f.map_id
         AND c.id = f.creature_entry
         AND (c.spawnMask & 2) <> 0
      WHERE f.map_id = 643
        AND (f.difficulty_mask & 2) <> 0
        AND (ct.entry IS NULL OR c.guid IS NULL)
  )
  AND
  (
      SELECT COALESCE(SUM(spawns.spawn_count * f.forces_value), 0)
      FROM `keystone_creature_forces` f
      INNER JOIN
      (
          SELECT map, id, COUNT(*) AS spawn_count
          FROM `world1`.`creature`
          WHERE map = 643
            AND (spawnMask & 2) <> 0
          GROUP BY map, id
      ) spawns
          ON spawns.map = f.map_id
         AND spawns.id = f.creature_entry
      WHERE f.map_id = 643
        AND (f.difficulty_mask & 2) <> 0
        AND f.is_boss = 0
  ) >= cfg.required_forces
  AND
  (
      SELECT COUNT(*)
      FROM `world1`.`item_template` i
      INNER JOIN `world1`.`item_script_names` s
          ON s.Id = i.entry
      WHERE i.entry BETWEEN 1007115 AND 1007133
        AND s.ScriptName = 'item_keystone_pilot'
  ) = 19;

COMMIT;

-- Verification 1: every configured Heroic force row must have a live spawn.
SELECT
    f.creature_entry,
    ct.name AS creature_name,
    f.forces_value,
    COUNT(c.guid) AS matching_heroic_spawns,
    CASE WHEN COUNT(c.guid) = 0 THEN 'FAIL_NO_LIVE_SPAWN' ELSE 'OK' END AS status
FROM `keystone_creature_forces` f
LEFT JOIN `world1`.`creature_template` ct
    ON ct.entry = f.creature_entry
LEFT JOIN `world1`.`creature` c
    ON c.map = f.map_id
   AND c.id = f.creature_entry
   AND (c.spawnMask & 2) <> 0
WHERE f.map_id = 643
  AND (f.difficulty_mask & 2) <> 0
GROUP BY f.creature_entry, ct.name, f.forces_value
ORDER BY f.creature_entry;

-- Verification 2: boss slots include the two summoned/passenger templates.
SELECT
    b.boss_id AS instance_encounter_id,
    b.creature_entry,
    ct.name AS boss_name,
    COUNT(c.guid) AS matching_heroic_database_spawns,
    CASE
        WHEN COUNT(c.guid) = 0 AND b.creature_entry IN (40788, 44566)
        THEN 'OK_SUMMONED_OR_VEHICLE'
        WHEN COUNT(c.guid) > 0 THEN 'OK_DATABASE_SPAWN'
        ELSE 'REVIEW_MISSING_SPAWN'
    END AS status
FROM `keystone_boss_data` b
LEFT JOIN `world1`.`creature_template` ct
    ON ct.entry = b.creature_entry
LEFT JOIN `world1`.`creature` c
    ON c.map = b.map_id
   AND c.id = b.creature_entry
   AND (c.spawnMask & 2) <> 0
WHERE b.map_id = 643
  AND (b.difficulty_mask & 2) <> 0
GROUP BY b.boss_id, b.creature_entry, ct.name
ORDER BY b.boss_id;

-- Verification 3: activation status and current live Heroic force capacity.
SELECT
    cfg.map_id,
    cfg.enabled,
    cfg.required_forces,
    COALESCE(pool.available_forces, 0) AS available_heroic_forces,
    CASE
        WHEN cfg.enabled = 1
         AND COALESCE(pool.available_forces, 0) >= cfg.required_forces
        THEN 'READY_FOR_HEROIC_TEST'
        ELSE 'REMAINS_DISABLED_REVIEW_FAILED_GATE'
    END AS readiness
FROM `keystone_dungeon_config` cfg
LEFT JOIN
(
    SELECT
        f.map_id,
        SUM(f.forces_value) AS available_forces
    FROM `keystone_creature_forces` f
    INNER JOIN `world1`.`creature` c
        ON c.map = f.map_id
       AND c.id = f.creature_entry
       AND (c.spawnMask & 2) <> 0
    WHERE f.map_id = 643
      AND (f.difficulty_mask & 2) <> 0
      AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
WHERE cfg.map_id = 643;
