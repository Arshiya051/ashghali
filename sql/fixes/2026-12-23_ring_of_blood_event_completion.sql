-- Pars-WoW / WoWSource434
-- Follow-up for Ring of Blood: objective shows 1/1 but quest remains incomplete.
--
-- Root cause:
-- These quests have QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT (SpecialFlags bit 2).
-- The kill-credit action updates the 1/1 objective, but CanCompleteQuest also
-- requires the quest's Explored flag. The original SmartAI action 15
-- (CALL_AREAEXPLOREDOREVENTHAPPENS) was overwritten by the first fix.
--
-- Keep the kill-credit action (33) already installed by
-- 2026-12-23_ring_of_blood_kill_credit.sql, and add the missing area/event
-- completion action (15) on the same Just Died event.
-- Target 16 = SMART_TARGET_INVOKER_PARTY, matching the original DB rows.

USE `world1`;

START TRANSACTION;

INSERT INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,
 `event_param1`,`event_param2`,`event_param3`,`event_param4`,
 `action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,
 `target_type`,`target_param1`,`target_param2`,`target_param3`,
 `target_x`,`target_y`,`target_z`,`target_o`,`comment`)
VALUES
(18398,0,20,0,6,0,100,1,0,0,0,0,15,9962,0,0,0,0,0,16,0,0,0,0,0,0,0,'Brokentoe - On Just Died - Complete quest event 9962'),
(18399,0,20,0,6,0,100,1,0,0,0,0,15,9967,0,0,0,0,0,16,0,0,0,0,0,0,0,'Murkblood Twin - On Just Died - Complete quest event 9967'),
(18400,0,20,0,6,0,100,1,0,0,0,0,15,9970,0,0,0,0,0,16,0,0,0,0,0,0,0,'Rokdar - On Just Died - Complete quest event 9970'),
(18401,0,20,0,6,0,100,1,0,0,0,0,15,9972,0,0,0,0,0,16,0,0,0,0,0,0,0,'Skra\'gath - On Just Died - Complete quest event 9972'),
(18402,0,20,0,6,0,100,1,0,0,0,0,15,9973,0,0,0,0,0,16,0,0,0,0,0,0,0,'Warmaul Champion - On Just Died - Complete quest event 9973'),
(18069,0,20,0,6,0,100,1,0,0,0,0,15,9977,0,0,0,0,0,16,0,0,0,0,0,0,0,'Mogor - On Just Died - Complete quest event 9977')
ON DUPLICATE KEY UPDATE
 `event_type`=VALUES(`event_type`),
 `event_phase_mask`=VALUES(`event_phase_mask`),
 `event_chance`=VALUES(`event_chance`),
 `event_flags`=VALUES(`event_flags`),
 `event_param1`=VALUES(`event_param1`),
 `event_param2`=VALUES(`event_param2`),
 `event_param3`=VALUES(`event_param3`),
 `event_param4`=VALUES(`event_param4`),
 `action_type`=VALUES(`action_type`),
 `action_param1`=VALUES(`action_param1`),
 `action_param2`=VALUES(`action_param2`),
 `action_param3`=VALUES(`action_param3`),
 `action_param4`=VALUES(`action_param4`),
 `action_param5`=VALUES(`action_param5`),
 `action_param6`=VALUES(`action_param6`),
 `target_type`=VALUES(`target_type`),
 `target_param1`=VALUES(`target_param1`),
 `target_param2`=VALUES(`target_param2`),
 `target_param3`=VALUES(`target_param3`),
 `target_x`=VALUES(`target_x`),
 `target_y`=VALUES(`target_y`),
 `target_z`=VALUES(`target_z`),
 `target_o`=VALUES(`target_o`),
 `comment`=VALUES(`comment`);

COMMIT;

-- Verification: expect six rows, action_type=15, event_type=6, target_type=16.
SELECT `entryorguid`,`source_type`,`id`,`event_type`,
       `action_type`,`action_param1`,`target_type`,`comment`
FROM `smart_scripts`
WHERE `source_type`=0 AND `id`=20
  AND `entryorguid` IN (18398,18399,18400,18401,18402,18069)
ORDER BY `entryorguid`;
