-- Pars-WoW / WoWSource434_V10
-- Quest audit batch 001-500 (Quest IDs 1 through 500).
-- Target database: world1 / Cataclysm 4.3.4.
-- Re-runnable migration. Back up world1 before applying.

USE `world1`;

-- ---------------------------------------------------------------------------
-- 1) Mark quests removed/obsolete in the Cataclysm-era data as unavailable.
-- These are not repairable by inventing missing NPC spawns:
-- 256 WANTED: Chok'sul
-- 312 Tundra MacGrann's Stolen Stash
-- 319 A Favor for Evershine
-- 325 Armed and Ready (superseded by the Cataclysm Duskwood storyline)
-- 397 You Have Served Us Well (obsolete class quest)
-- 415 Rejold's New Brew
-- ---------------------------------------------------------------------------

UPDATE `quest_template`
SET `Flags` = `Flags` | 16384
WHERE `ID` IN (256, 312, 319, 325, 397, 415)
  AND (`Flags` & 16384) = 0;

-- ---------------------------------------------------------------------------
-- 2) Restore the missing object quest relations for the Thunder Ale chain.
-- GO 270 is "Unguarded Thunder Ale Barrel" and is present in gameobject and
-- gameobject_template. Quest 310 ends at it; quest 311 starts from it.
-- ---------------------------------------------------------------------------

INSERT IGNORE INTO `gameobject_involvedrelation` (`id`, `quest`)
VALUES (270, 310);

INSERT IGNORE INTO `gameobject_questrelation` (`id`, `quest`)
VALUES (270, 311);

-- ---------------------------------------------------------------------------
-- 3) Correct the two Children's Week Matron spawns.
--
-- The existing spawn positions are already the correct Stormwind and
-- Orgrimmar positions, but the spawns still referenced the old 14450/14451
-- templates. Cataclysm uses 51988/51989. Preserve GUID, map, phase and coords.
-- 63806  : Stormwind, Orphan Matron Nightingale
-- 117132 : Orgrimmar, Orphan Matron Battlewail
-- ---------------------------------------------------------------------------

UPDATE `creature`
SET `id` = 51988
WHERE `guid` = 63806
  AND `id` = 14450;

UPDATE `creature`
SET `id` = 51989
WHERE `guid` = 117132
  AND `id` = 14451;

-- ---------------------------------------------------------------------------
-- 4) Restore Frostmane Headhunter (entry 1123) spawns for quest 287.
--
-- The template already exists and is configured as a hostile level 8-9 mob.
-- No entry 1123 spawns existed in the supplied creature table. These 16
-- world positions are the Frostmane Hold spawn cluster from the public
-- Frostmane Headhunter location dataset. Their coordinates/elevations were
-- cross-checked against existing 4.3.4 creature spawns in area 135.
--
-- Existing max GUID in the supplied dump was below 9,600,001.
-- Static spawns are used because the 1123 template has MovementType=0.
-- ---------------------------------------------------------------------------

INSERT IGNORE INTO `creature`
(`guid`, `id`, `map`, `zone`, `area`, `spawnMask`, `phaseMask`,
 `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`,
 `orientation`, `spawntimesecs`, `spawndist`, `currentwaypoint`,
 `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`,
 `dynamicflags`)
VALUES
(9600001,1123,0,1,135,1,1,0,0,-5568,522,381,0,90,0,0,1,0,0,0,0,0),
(9600002,1123,0,1,135,1,1,0,0,-5566,514,382,0,90,0,0,1,0,0,0,0,0),
(9600003,1123,0,1,135,1,1,0,0,-5566,652,398,0,90,0,0,1,0,0,0,0,0),
(9600004,1123,0,1,135,1,1,0,0,-5549,551,393,0,90,0,0,1,0,0,0,0,0),
(9600005,1123,0,1,135,1,1,0,0,-5549,662,396,0,90,0,0,1,0,0,0,0,0),
(9600006,1123,0,1,135,1,1,0,0,-5548,641,399,0,90,0,0,1,0,0,0,0,0),
(9600007,1123,0,1,135,1,1,0,0,-5547,605,396,0,90,0,0,1,0,0,0,0,0),
(9600008,1123,0,1,135,1,1,0,0,-5550,591,395,0,90,0,0,1,0,0,0,0,0),
(9600009,1123,0,1,135,1,1,0,0,-5591,519,383,0,90,0,0,1,0,0,0,0,0),
(9600010,1123,0,1,135,1,1,0,0,-5625,625,386,0,90,0,0,1,0,0,0,0,0),
(9600011,1123,0,1,135,1,1,0,0,-5524,714,392,0,90,0,0,1,0,0,0,0,0),
(9600012,1123,0,1,135,1,1,0,0,-5577,700,382,0,90,0,0,1,0,0,0,0,0),
(9600013,1123,0,1,135,1,1,0,0,-5550,759,384,0,90,0,0,1,0,0,0,0,0),
(9600014,1123,0,1,135,1,1,0,0,-5573,762,383,0,90,0,0,1,0,0,0,0,0),
(9600015,1123,0,1,135,1,1,0,0,-5666,755,390,0,90,0,0,1,0,0,0,0,0),
(9600016,1123,0,1,135,1,1,0,0,-5670,688,388,0,90,0,0,1,0,0,0,0,0);

-- ---------------------------------------------------------------------------
-- 5) Restore quest map POIs for active quests in this batch.
--
-- objIndex=-1 is the generic POI convention used by the supplied 4.3.4 dump.
-- Quest 218's middle point is the cave area for the unresolved 37514 target;
-- it is a navigation hint, NOT a claim that the missing NPC spawn is fixed.
-- ---------------------------------------------------------------------------

INSERT IGNORE INTO `quest_poi`
(`questId`, `id`, `objIndex`, `mapid`, `WorldMapAreaId`, `FloorId`, `unk3`, `unk4`)
VALUES
(171,0,-1,0,1519,0,0,1),
(171,1,-1,0,1519,0,0,1),
(172,0,-1,1,1637,0,0,1),
(218,0,-1,0,1,0,0,1),
(218,1,-1,0,1,0,0,1),
(218,2,-1,0,1,0,0,1),
(287,0,-1,0,1,0,0,1),
(310,0,-1,0,1,0,0,1),
(311,0,-1,0,1,0,0,1);

INSERT IGNORE INTO `quest_poi_points`
(`questId`, `id`, `idx`, `x`, `y`)
VALUES
-- Quest 171: Foam Sword Rack vendor, then Orphan Matron Nightingale.
(171,0,0,-8709,598),
(171,1,0,-8621,744),

-- Quest 172: Orphan Matron Battlewail in Orgrimmar.
(172,0,0,1819,-4514),

-- Quest 218: Grik'nir, the cave area for the unresolved servant objective,
-- and the Wayward Fire Elemental.
(218,0,0,-6502,305),
(218,1,0,-6497,314),
(218,2,0,-6493,323),

-- Quest 287: Frostmane Hold Headhunter locations.
(287,0,0,-5568,522),
(287,0,1,-5566,514),
(287,0,2,-5566,652),
(287,0,3,-5549,551),
(287,0,4,-5549,662),
(287,0,5,-5548,641),
(287,0,6,-5547,605),
(287,0,7,-5550,591),
(287,0,8,-5591,519),
(287,0,9,-5625,625),
(287,0,10,-5524,714),
(287,0,11,-5577,700),
(287,0,12,-5550,759),
(287,0,13,-5573,762),
(287,0,14,-5666,755),
(287,0,15,-5670,688),

-- Quest 310: Unguarded Thunder Ale Barrel.
(310,0,0,-5607,-548),

-- Quest 311: Marleth Barleybrew.
(311,0,0,-5616,-521);

-- ---------------------------------------------------------------------------
-- 6) Verification queries.
-- ---------------------------------------------------------------------------

SELECT 'quest 287 Frostmane Headhunter spawns' AS check_name, COUNT(*) AS result
FROM `creature`
WHERE `id` = 1123
  AND `guid` BETWEEN 9600001 AND 9600016;

SELECT 'Children\'s Week Matron spawn corrections' AS check_name,
       `guid`, `id`, `map`, `position_x`, `position_y`
FROM `creature`
WHERE `guid` IN (63806,117132);

SELECT 'Thunder Ale quest relations' AS check_name, '310 end at GO 270' AS detail,
       COUNT(*) AS result
FROM `gameobject_involvedrelation`
WHERE `id` = 270 AND `quest` = 310
UNION ALL
SELECT 'Thunder Ale quest relations', '311 start at GO 270', COUNT(*)
FROM `gameobject_questrelation`
WHERE `id` = 270 AND `quest` = 311;

SELECT 'Quest POI groups restored' AS check_name, `questId`, COUNT(*) AS groups_count
FROM `quest_poi`
WHERE `questId` IN (171,172,218,287,310,311)
GROUP BY `questId`
ORDER BY `questId`;

SELECT 'Quest POI points restored' AS check_name, `questId`, COUNT(*) AS points_count
FROM `quest_poi_points`
WHERE `questId` IN (171,172,218,287,310,311)
GROUP BY `questId`
ORDER BY `questId`;

SELECT 'Quest 171 Foam Sword Rack vendor' AS check_name, COUNT(*) AS result
FROM `npc_vendor`
WHERE `entry` = 52358 AND `item` = 69057;

SELECT 'Removed/obsolete quests marked unavailable' AS check_name,
       `ID`, `Title`, `Flags`
FROM `quest_template`
WHERE `ID` IN (256,312,319,325,397,415)
ORDER BY `ID`;

-- Known unresolved targets for follow-up audit:
-- Quest 1: custom entry 20000 ("Alexander!") has no spawn and the quest text
--          references Kanrethad; requires owner-specific custom-content data.
-- Quest 218: entry 37514 ("Grik'nir's Servant") has a template but no spawn.
SELECT q.`ID`, q.`Title`, q.`RequiredNpcOrGo1`, q.`RequiredNpcOrGo2`,
       q.`RequiredNpcOrGo3`, q.`RequiredNpcOrGo4`
FROM `quest_template` AS q
WHERE q.`ID` IN (1,218);
