-- Create the Keystone Steward template from the known Cataclysm NPC
-- Earthwarden Yrsa (entry 50048) found in the supplied Stonecore spawn export.
-- The steward is not auto-spawned; a GM can place it with: .npc add 900001
-- This avoids guessing a production-world location or creating a duplicate spawn.

USE `world`;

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

SELECT
    entry,
    name,
    subname,
    npcflag,
    ScriptName,
    CASE
        WHEN entry IS NULL THEN 'MISSING_TEMPLATE'
        WHEN ScriptName = 'npc_keystone_steward' AND npcflag <> 0 THEN 'OK'
        ELSE 'CHECK_TEMPLATE'
    END AS status
FROM creature_template
WHERE entry = 900001;
