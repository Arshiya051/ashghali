-- PARS-WOW | Zul'Aman high-health Enemy Forces hotfix
-- Target: characters1; live spawn source: world1.
-- Re-runnable; MySQL 5.7 / SQLyog.
-- Amani'shi Berserker 24374: 3 Heroic spawns, health modifier 15.
-- Zandalari Juggernaut 52956: 6 Heroic spawns, health modifier 14.
-- Weighted credit pool: 219; required target stays 168 (80% of the 210 base spawns).

USE `characters1`;
START TRANSACTION;

UPDATE `keystone_creature_forces`
SET `forces_value` = 2
WHERE `map_id` = 568 AND `difficulty_mask` = 2
  AND `creature_entry` IN (24374, 52956) AND `is_boss` = 0;

UPDATE `keystone_dungeon_config` cfg
INNER JOIN (
    SELECT f.map_id, CEIL(COUNT(DISTINCT c.guid) * 0.80) AS required_forces
    FROM `keystone_creature_forces` f
    INNER JOIN `world1`.`creature` c
        ON c.map = f.map_id AND c.id = f.creature_entry AND (c.spawnMask & 2) <> 0
    WHERE f.map_id = 568 AND (f.difficulty_mask & 2) <> 0 AND f.is_boss = 0
    GROUP BY f.map_id
) pool ON pool.map_id = cfg.map_id
SET cfg.required_forces = GREATEST(1, pool.required_forces)
WHERE cfg.map_id = 568;

COMMIT;

SELECT f.creature_entry, ct.name AS creature_name, f.forces_value,
       COUNT(c.guid) AS heroic_spawns, SUM(f.forces_value) AS weighted_credit
FROM `keystone_creature_forces` f
INNER JOIN `world1`.`creature_template` ct ON ct.entry = f.creature_entry
INNER JOIN `world1`.`creature` c
    ON c.map = f.map_id AND c.id = f.creature_entry AND (c.spawnMask & 2) <> 0
WHERE f.map_id = 568 AND (f.difficulty_mask & 2) <> 0
  AND f.creature_entry IN (24374, 52956)
GROUP BY f.creature_entry, ct.name, f.forces_value
ORDER BY f.creature_entry;

SELECT cfg.map_id, cfg.required_forces, SUM(f.forces_value) AS available_heroic_forces,
       CASE WHEN SUM(f.forces_value) >= cfg.required_forces
            THEN 'READY_FOR_HEROIC_TEST' ELSE 'CHECK_FORCE_POOL' END AS status
FROM `keystone_dungeon_config` cfg
INNER JOIN `keystone_creature_forces` f
    ON f.map_id = cfg.map_id AND (f.difficulty_mask & 2) <> 0 AND f.is_boss = 0
INNER JOIN `world1`.`creature` c
    ON c.map = f.map_id AND c.id = f.creature_entry AND (c.spawnMask & 2) <> 0
WHERE cfg.map_id = 568
GROUP BY cfg.map_id, cfg.required_forces;
