-- Create/update the Keystone Steward template from Earthwarden Yrsa (50048).
-- The steward is not auto-spawned; place it with: .npc add 900001
USE `world1`;

DROP TEMPORARY TABLE IF EXISTS `_keystone_steward_template`;
CREATE TEMPORARY TABLE `_keystone_steward_template` LIKE `creature_template`;

INSERT INTO `_keystone_steward_template`
SELECT * FROM `creature_template` WHERE `entry` = 50048;

UPDATE `_keystone_steward_template`
SET
    `entry` = 900001,
    `name` = 'Keystone Steward',
    `subname` = 'Challenge Mode',
    `npcflag` = 1,
    `AIName` = '',
    `ScriptName` = 'npc_keystone_steward';

INSERT INTO `creature_template`
SELECT * FROM `_keystone_steward_template`
ON DUPLICATE KEY UPDATE
    `name` = VALUES(`name`),
    `subname` = VALUES(`subname`),
    `npcflag` = VALUES(`npcflag`),
    `AIName` = VALUES(`AIName`),
    `ScriptName` = VALUES(`ScriptName`);

DROP TEMPORARY TABLE `_keystone_steward_template`;

SELECT entry, name, subname, npcflag, ScriptName,
       CASE
         WHEN entry IS NULL THEN 'MISSING_TEMPLATE'
         WHEN ScriptName = 'npc_keystone_steward' AND (npcflag & 1) <> 0 THEN 'OK'
         ELSE 'CHECK_TEMPLATE'
       END AS status
FROM creature_template
WHERE entry = 900001;
