-- Pars-WoW / WoWSource434
-- Fix kill credit for the six Ring of Blood quests.
-- Run against the world1 database after taking a backup.

USE `world1`;

START TRANSACTION;

-- Configure the actual summoned opponents as quest kill objectives.
-- The Blue Brothers require BOTH Murkblood Twins to die.
UPDATE `quest_template`
SET `RequiredNpcOrGo1` = 18398,
    `RequiredNpcOrGoCount1` = 1,
    `RequiredNpcOrGo2` = 0, `RequiredNpcOrGoCount2` = 0,
    `RequiredNpcOrGo3` = 0, `RequiredNpcOrGoCount3` = 0,
    `RequiredNpcOrGo4` = 0, `RequiredNpcOrGoCount4` = 0
WHERE `Id` = 9962;

UPDATE `quest_template`
SET `RequiredNpcOrGo1` = 18399,
    `RequiredNpcOrGoCount1` = 2,
    `RequiredNpcOrGo2` = 0, `RequiredNpcOrGoCount2` = 0,
    `RequiredNpcOrGo3` = 0, `RequiredNpcOrGoCount3` = 0,
    `RequiredNpcOrGo4` = 0, `RequiredNpcOrGoCount4` = 0
WHERE `Id` = 9967;

UPDATE `quest_template`
SET `RequiredNpcOrGo1` = 18400,
    `RequiredNpcOrGoCount1` = 1,
    `RequiredNpcOrGo2` = 0, `RequiredNpcOrGoCount2` = 0,
    `RequiredNpcOrGo3` = 0, `RequiredNpcOrGoCount3` = 0,
    `RequiredNpcOrGo4` = 0, `RequiredNpcOrGoCount4` = 0
WHERE `Id` = 9970;

UPDATE `quest_template`
SET `RequiredNpcOrGo1` = 18401,
    `RequiredNpcOrGoCount1` = 1,
    `RequiredNpcOrGo2` = 0, `RequiredNpcOrGoCount2` = 0,
    `RequiredNpcOrGo3` = 0, `RequiredNpcOrGoCount3` = 0,
    `RequiredNpcOrGo4` = 0, `RequiredNpcOrGoCount4` = 0
WHERE `Id` = 9972;

UPDATE `quest_template`
SET `RequiredNpcOrGo1` = 18402,
    `RequiredNpcOrGoCount1` = 1,
    `RequiredNpcOrGo2` = 0, `RequiredNpcOrGoCount2` = 0,
    `RequiredNpcOrGo3` = 0, `RequiredNpcOrGoCount3` = 0,
    `RequiredNpcOrGo4` = 0, `RequiredNpcOrGoCount4` = 0
WHERE `Id` = 9973;

UPDATE `quest_template`
SET `RequiredNpcOrGo1` = 18069,
    `RequiredNpcOrGoCount1` = 1,
    `RequiredNpcOrGo2` = 0, `RequiredNpcOrGoCount2` = 0,
    `RequiredNpcOrGo3` = 0, `RequiredNpcOrGoCount3` = 0,
    `RequiredNpcOrGo4` = 0, `RequiredNpcOrGoCount4` = 0
WHERE `Id` = 9977;

-- Replace the premature event-completion action (15) with the native
-- kill-credit action (33). Target type 0 uses the creature's loot recipient
-- and rewards eligible group members, as implemented by WoWSource434.
-- Keep each row's event, link and linked dialogue/data actions unchanged.

UPDATE `smart_scripts`
SET `action_type` = 33,
    `action_param1` = 18398,
    `action_param2` = 0, `action_param3` = 0,
    `action_param4` = 0, `action_param5` = 0, `action_param6` = 0,
    `target_type` = 0,
    `target_param1` = 0, `target_param2` = 0, `target_param3` = 0
WHERE `entryorguid` = 18398 AND `source_type` = 0
  AND `id` = 1 AND `event_type` = 6 AND `action_type` = 15;

UPDATE `smart_scripts`
SET `action_type` = 33,
    `action_param1` = 18399,
    `action_param2` = 0, `action_param3` = 0,
    `action_param4` = 0, `action_param5` = 0, `action_param6` = 0,
    `target_type` = 0,
    `target_param1` = 0, `target_param2` = 0, `target_param3` = 0
WHERE `entryorguid` = 18399 AND `source_type` = 0
  AND `id` = 4 AND `event_type` = 6 AND `action_type` = 15;

UPDATE `smart_scripts`
SET `action_type` = 33,
    `action_param1` = 18400,
    `action_param2` = 0, `action_param3` = 0,
    `action_param4` = 0, `action_param5` = 0, `action_param6` = 0,
    `target_type` = 0,
    `target_param1` = 0, `target_param2` = 0, `target_param3` = 0
WHERE `entryorguid` = 18400 AND `source_type` = 0
  AND `id` = 5 AND `event_type` = 6 AND `action_type` = 15;

UPDATE `smart_scripts`
SET `action_type` = 33,
    `action_param1` = 18401,
    `action_param2` = 0, `action_param3` = 0,
    `action_param4` = 0, `action_param5` = 0, `action_param6` = 0,
    `target_type` = 0,
    `target_param1` = 0, `target_param2` = 0, `target_param3` = 0
WHERE `entryorguid` = 18401 AND `source_type` = 0
  AND `id` = 3 AND `event_type` = 6 AND `action_type` = 15;

UPDATE `smart_scripts`
SET `action_type` = 33,
    `action_param1` = 18402,
    `action_param2` = 0, `action_param3` = 0,
    `action_param4` = 0, `action_param5` = 0, `action_param6` = 0,
    `target_type` = 0,
    `target_param1` = 0, `target_param2` = 0, `target_param3` = 0
WHERE `entryorguid` = 18402 AND `source_type` = 0
  AND `id` = 5 AND `event_type` = 6 AND `action_type` = 15;

UPDATE `smart_scripts`
SET `action_type` = 33,
    `action_param1` = 18069,
    `action_param2` = 0, `action_param3` = 0,
    `action_param4` = 0, `action_param5` = 0, `action_param6` = 0,
    `target_type` = 0,
    `target_param1` = 0, `target_param2` = 0, `target_param3` = 0
WHERE `entryorguid` = 18069 AND `source_type` = 0
  AND `id` = 14 AND `event_type` = 6 AND `action_type` = 15;

COMMIT;

-- Verification: each quest should now have its real kill objective.
SELECT `Id`, `Title`,
       `RequiredNpcOrGo1`, `RequiredNpcOrGoCount1`,
       `RequiredNpcOrGo2`, `RequiredNpcOrGoCount2`
FROM `quest_template`
WHERE `Id` IN (9962, 9967, 9970, 9972, 9973, 9977)
ORDER BY `Id`;

-- Verification: all six death handlers should use action_type 33.
SELECT `entryorguid`, `source_type`, `id`, `event_type`,
       `action_type`, `action_param1`, `target_type`, `link`
FROM `smart_scripts`
WHERE (`entryorguid`, `source_type`, `id`) IN
      ((18398,0,1), (18399,0,4), (18400,0,5),
       (18401,0,3), (18402,0,5), (18069,0,14))
ORDER BY `entryorguid`, `id`;
