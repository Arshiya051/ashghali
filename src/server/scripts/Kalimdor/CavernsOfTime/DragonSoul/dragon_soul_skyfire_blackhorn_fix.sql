-- =====================================================================
-- Dragon Soul - Skyfire portal + Warmaster Blackhorn   (WORLD database)
-- BACK UP before importing. Safe to run more than once.
--
--   57378  Portal - Travel to the deck of The Skyfire
--   56427  Warmaster Blackhorn
--   56848  Twilight Elite Slayer      56854  Twilight Elite Dreadblade
-- =====================================================================

START TRANSACTION;

-- 1) Scripts ------------------------------------------------------------
-- The portal script hides the NPC until Ultraxion is dead (BOSS_ULTRAXION = DONE).
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'travel_to_the_deck_of_the_skyfire' WHERE `entry` = 57378;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'boss_warmaster_blackhorn'          WHERE `entry` = 56427;

-- Sky Captain Swayze (Alliance) / Ka'anu Reevs (Horde): only the ones spawned inside map 967.
-- Gossip starts the encounter (or jumps to the Spine after the kill).
UPDATE `creature_template`
SET `AIName` = '', `ScriptName` = 'npc_sky_captain_swayze', `npcflag` = `npcflag` | 1
WHERE `name` IN ('Sky Captain Swayze', 'Ka''anu Reevs')
  AND `entry` IN (SELECT DISTINCT `id` FROM `creature` WHERE `map` = 967);

-- 2) Blackhorn + his add waves must be hostile to players.
--    (A friendly faction in the DB is why he "was friendly and could not be fought".)
SET @fcol := (SELECT COLUMN_NAME FROM information_schema.COLUMNS
              WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'creature_template'
                AND COLUMN_NAME IN ('faction', 'faction_A')
              ORDER BY (COLUMN_NAME = 'faction') DESC LIMIT 1);

SET @sql := IF(@fcol = 'faction_A',
    'UPDATE `creature_template` SET `faction_A` = 14, `faction_H` = 14 WHERE `entry` IN (56427, 56848, 56854)',
    IF(@fcol = 'faction',
       'UPDATE `creature_template` SET `faction` = 14 WHERE `entry` IN (56427, 56848, 56854)',
       'SELECT ''faction column not found'' AS warning'));
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

COMMIT;

-- =====================================================================
-- Verification (read-only)
-- =====================================================================
SELECT `entry`, `name`, `npcflag`, `AIName`, `ScriptName`
FROM `creature_template`
WHERE `entry` IN (57378, 56427, 56848, 56854)
   OR `ScriptName` = 'npc_sky_captain_swayze';

-- Static spawns of the portal in the raid (it stays in the DB but is invisible/closed
-- until Ultraxion dies; if there is none, the instance script summons it on the kill).
SELECT `guid`, `id`, `map`, `position_x`, `position_y`, `position_z`
FROM `creature` WHERE `id` = 57378;

-- Flying creatures near the Skyfire deck (the "dragon above the ship"): the entry that
-- is hard-coded as NPC_TWILIGHT_ASSAULT_DRAKE_ENTRY in boss_warmaster_blackhorn.cpp
-- (56855) must be among these. If it is not, change that constant to the entry you see here.
SELECT c.`id`, t.`name`, COUNT(*) AS `spawns`
FROM `creature` c JOIN `creature_template` t ON t.`entry` = c.`id`
WHERE c.`map` = 967 AND c.`position_x` BETWEEN 13300 AND 13560 AND c.`position_y` BETWEEN -12250 AND -12020
GROUP BY c.`id`, t.`name`;
