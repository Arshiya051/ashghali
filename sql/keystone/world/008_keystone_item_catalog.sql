-- Server-side Keystone catalogue for the two-dungeon pilot.
-- No Item.db2 / Item-sparse.db2 changes are required: every row clones the
-- existing server item_template entry 28769 (the currently used Keystone look).
-- Run against world1 after backing up item_template and item_script_names.

USE `world1`;

DROP TEMPORARY TABLE IF EXISTS `tmp_keystone_catalog_item`;
CREATE TEMPORARY TABLE `tmp_keystone_catalog_item` LIKE `item_template`;
INSERT INTO `tmp_keystone_catalog_item`
SELECT * FROM `item_template` WHERE `entry` = 28769;

-- These IDs are reserved exclusively for the 38 Keystone variants.
DELETE FROM `item_script_names` WHERE `Id` BETWEEN 1007001 AND 1007038;

DROP PROCEDURE IF EXISTS `build_keystone_item_catalog`;
DELIMITER $$
CREATE PROCEDURE `build_keystone_item_catalog`()
BEGIN
    DECLARE i INT DEFAULT 0;
    DECLARE v_entry INT UNSIGNED;
    DECLARE v_map INT UNSIGNED;
    DECLARE v_level INT UNSIGNED;
    DECLARE v_name VARCHAR(255);

    WHILE i < 38 DO
        SET v_entry = 1007001 + i;
        SET v_map = IF(i < 19, 645, 725);
        SET v_level = 2 + MOD(i, 19);
        SET v_name = CONCAT(
            IF(v_map = 645, 'Blackrock Caverns', 'The Stonecore'),
            ' Keystone +', v_level, ' (Pars-WoW)'
        );

        UPDATE `tmp_keystone_catalog_item`
        SET `entry` = v_entry,
            `name` = v_name,
            `Quality` = 4,
            `Flags` = 2048,
            `FlagsExtra` = 8192,
            `stackable` = 1,
            `spellid_1` = 8599,
            `spelltrigger_1` = 0,
            `spellcharges_1` = 0,
            `spellcooldown_1` = -1,
            `bonding` = 1,
            `description` = CONCAT(
                'Right-click inside Heroic ',
                IF(v_map = 645, 'Blackrock Caverns', 'The Stonecore'),
                ' to begin a +', v_level, ' Mythic Keystone challenge.'
            );

        INSERT INTO `item_template`
        SELECT * FROM `tmp_keystone_catalog_item`
        ON DUPLICATE KEY UPDATE
            `name` = VALUES(`name`),
            `displayid` = VALUES(`displayid`),
            `Quality` = VALUES(`Quality`),
            `Flags` = VALUES(`Flags`),
            `FlagsExtra` = VALUES(`FlagsExtra`),
            `stackable` = VALUES(`stackable`),
            `spellid_1` = VALUES(`spellid_1`),
            `spelltrigger_1` = VALUES(`spelltrigger_1`),
            `spellcharges_1` = VALUES(`spellcharges_1`),
            `spellcooldown_1` = VALUES(`spellcooldown_1`),
            `bonding` = VALUES(`bonding`),
            `description` = VALUES(`description`);

        INSERT INTO `item_script_names` (`Id`, `ScriptName`)
        VALUES (v_entry, 'item_keystone_pilot')
        ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

        SET i = i + 1;
    END WHILE;
END$$
DELIMITER ;

CALL `build_keystone_item_catalog`();
DROP PROCEDURE `build_keystone_item_catalog`;
DROP TEMPORARY TABLE `tmp_keystone_catalog_item`;

-- Keep the old generic item script registered for characters who still own it.
INSERT INTO `item_script_names` (`Id`, `ScriptName`)
VALUES (1007000, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

SELECT `entry`, `name`, `displayid`, `Quality`, `spellid_1`
FROM `item_template`
WHERE `entry` BETWEEN 1007001 AND 1007038
ORDER BY `entry`;
