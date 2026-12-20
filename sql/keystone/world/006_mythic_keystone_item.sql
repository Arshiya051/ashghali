-- Create a dedicated, clickable Mythic Keystone for the Keystone Pilot.
-- Uses existing client-known display/model data from legacy item 28769,
-- but assigns a new server entry and a valid item-use spell trigger.
USE `world1`;

DROP TEMPORARY TABLE IF EXISTS `_mythic_keystone_item`;
CREATE TEMPORARY TABLE `_mythic_keystone_item` LIKE `item_template`;

INSERT INTO `_mythic_keystone_item`
SELECT * FROM `item_template` WHERE `entry` = 28769;

UPDATE `_mythic_keystone_item`
SET
    `entry` = 1007000,
    `name` = 'Mythic Keystone',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside a supported Heroic dungeon to begin a Mythic Keystone challenge.';

INSERT INTO `item_template`
SELECT * FROM `_mythic_keystone_item`
ON DUPLICATE KEY UPDATE
    `name` = VALUES(`name`),
    `Quality` = VALUES(`Quality`),
    `Flags` = VALUES(`Flags`),
    `FlagsExtra` = VALUES(`FlagsExtra`),
    `spellid_1` = VALUES(`spellid_1`),
    `spelltrigger_1` = VALUES(`spelltrigger_1`),
    `spellcharges_1` = VALUES(`spellcharges_1`),
    `spellcooldown_1` = VALUES(`spellcooldown_1`),
    `bonding` = VALUES(`bonding`),
    `description` = VALUES(`description`);

DROP TEMPORARY TABLE `_mythic_keystone_item`;

-- Bind the new entry to the existing OnUse handler.
INSERT INTO `item_script_names` (`Id`, `ScriptName`)
VALUES (1007000, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

SELECT
    i.`entry`, i.`name`, i.`Quality`, i.`spellid_1`,
    i.`spelltrigger_1`, i.`bonding`, s.`ScriptName`
FROM `item_template` i
LEFT JOIN `item_script_names` s ON s.`Id` = i.`entry`
WHERE i.`entry` = 1007000;
