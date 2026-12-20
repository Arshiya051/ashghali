-- Server-side Keystone catalogue for the two-dungeon pilot.
-- No Item.db2 / Item-sparse.db2 changes are required: every row clones the
-- existing server item_template entry 28769 (the current Keystone appearance).
-- Run against world1 after backing up item_template and item_script_names.
-- The reserved entries are 1007001-1007038: 19 levels for each of two dungeons.

USE `world1`;

-- Must return exactly 1; entry 28769 is the known client-visible Keystone model.
SELECT COUNT(*) AS source_keystone_template_rows
FROM `item_template`
WHERE `entry` = 28769;

DROP TEMPORARY TABLE IF EXISTS `tmp_keystone_catalog_item`;
CREATE TEMPORARY TABLE `tmp_keystone_catalog_item` LIKE `item_template`;
INSERT INTO `tmp_keystone_catalog_item`
SELECT * FROM `item_template` WHERE `entry` = 28769;

-- Blackrock Caverns Keystone +2 (Pars-WoW) (map 645, item 1007001)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007001,
    `name` = 'Blackrock Caverns Keystone +2 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic Blackrock Caverns to begin a +2 Mythic Keystone challenge.';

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
VALUES (1007001, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- Blackrock Caverns Keystone +3 (Pars-WoW) (map 645, item 1007002)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007002,
    `name` = 'Blackrock Caverns Keystone +3 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic Blackrock Caverns to begin a +3 Mythic Keystone challenge.';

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
VALUES (1007002, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- Blackrock Caverns Keystone +4 (Pars-WoW) (map 645, item 1007003)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007003,
    `name` = 'Blackrock Caverns Keystone +4 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic Blackrock Caverns to begin a +4 Mythic Keystone challenge.';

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
VALUES (1007003, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- Blackrock Caverns Keystone +5 (Pars-WoW) (map 645, item 1007004)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007004,
    `name` = 'Blackrock Caverns Keystone +5 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic Blackrock Caverns to begin a +5 Mythic Keystone challenge.';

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
VALUES (1007004, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- Blackrock Caverns Keystone +6 (Pars-WoW) (map 645, item 1007005)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007005,
    `name` = 'Blackrock Caverns Keystone +6 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic Blackrock Caverns to begin a +6 Mythic Keystone challenge.';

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
VALUES (1007005, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- Blackrock Caverns Keystone +7 (Pars-WoW) (map 645, item 1007006)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007006,
    `name` = 'Blackrock Caverns Keystone +7 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic Blackrock Caverns to begin a +7 Mythic Keystone challenge.';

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
VALUES (1007006, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- Blackrock Caverns Keystone +8 (Pars-WoW) (map 645, item 1007007)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007007,
    `name` = 'Blackrock Caverns Keystone +8 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic Blackrock Caverns to begin a +8 Mythic Keystone challenge.';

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
VALUES (1007007, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- Blackrock Caverns Keystone +9 (Pars-WoW) (map 645, item 1007008)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007008,
    `name` = 'Blackrock Caverns Keystone +9 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic Blackrock Caverns to begin a +9 Mythic Keystone challenge.';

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
VALUES (1007008, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- Blackrock Caverns Keystone +10 (Pars-WoW) (map 645, item 1007009)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007009,
    `name` = 'Blackrock Caverns Keystone +10 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic Blackrock Caverns to begin a +10 Mythic Keystone challenge.';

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
VALUES (1007009, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- Blackrock Caverns Keystone +11 (Pars-WoW) (map 645, item 1007010)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007010,
    `name` = 'Blackrock Caverns Keystone +11 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic Blackrock Caverns to begin a +11 Mythic Keystone challenge.';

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
VALUES (1007010, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- Blackrock Caverns Keystone +12 (Pars-WoW) (map 645, item 1007011)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007011,
    `name` = 'Blackrock Caverns Keystone +12 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic Blackrock Caverns to begin a +12 Mythic Keystone challenge.';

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
VALUES (1007011, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- Blackrock Caverns Keystone +13 (Pars-WoW) (map 645, item 1007012)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007012,
    `name` = 'Blackrock Caverns Keystone +13 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic Blackrock Caverns to begin a +13 Mythic Keystone challenge.';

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
VALUES (1007012, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- Blackrock Caverns Keystone +14 (Pars-WoW) (map 645, item 1007013)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007013,
    `name` = 'Blackrock Caverns Keystone +14 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic Blackrock Caverns to begin a +14 Mythic Keystone challenge.';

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
VALUES (1007013, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- Blackrock Caverns Keystone +15 (Pars-WoW) (map 645, item 1007014)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007014,
    `name` = 'Blackrock Caverns Keystone +15 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic Blackrock Caverns to begin a +15 Mythic Keystone challenge.';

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
VALUES (1007014, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- Blackrock Caverns Keystone +16 (Pars-WoW) (map 645, item 1007015)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007015,
    `name` = 'Blackrock Caverns Keystone +16 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic Blackrock Caverns to begin a +16 Mythic Keystone challenge.';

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
VALUES (1007015, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- Blackrock Caverns Keystone +17 (Pars-WoW) (map 645, item 1007016)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007016,
    `name` = 'Blackrock Caverns Keystone +17 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic Blackrock Caverns to begin a +17 Mythic Keystone challenge.';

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
VALUES (1007016, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- Blackrock Caverns Keystone +18 (Pars-WoW) (map 645, item 1007017)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007017,
    `name` = 'Blackrock Caverns Keystone +18 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic Blackrock Caverns to begin a +18 Mythic Keystone challenge.';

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
VALUES (1007017, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- Blackrock Caverns Keystone +19 (Pars-WoW) (map 645, item 1007018)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007018,
    `name` = 'Blackrock Caverns Keystone +19 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic Blackrock Caverns to begin a +19 Mythic Keystone challenge.';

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
VALUES (1007018, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- Blackrock Caverns Keystone +20 (Pars-WoW) (map 645, item 1007019)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007019,
    `name` = 'Blackrock Caverns Keystone +20 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic Blackrock Caverns to begin a +20 Mythic Keystone challenge.';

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
VALUES (1007019, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Stonecore Keystone +2 (Pars-WoW) (map 725, item 1007020)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007020,
    `name` = 'The Stonecore Keystone +2 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Stonecore to begin a +2 Mythic Keystone challenge.';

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
VALUES (1007020, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Stonecore Keystone +3 (Pars-WoW) (map 725, item 1007021)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007021,
    `name` = 'The Stonecore Keystone +3 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Stonecore to begin a +3 Mythic Keystone challenge.';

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
VALUES (1007021, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Stonecore Keystone +4 (Pars-WoW) (map 725, item 1007022)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007022,
    `name` = 'The Stonecore Keystone +4 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Stonecore to begin a +4 Mythic Keystone challenge.';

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
VALUES (1007022, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Stonecore Keystone +5 (Pars-WoW) (map 725, item 1007023)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007023,
    `name` = 'The Stonecore Keystone +5 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Stonecore to begin a +5 Mythic Keystone challenge.';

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
VALUES (1007023, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Stonecore Keystone +6 (Pars-WoW) (map 725, item 1007024)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007024,
    `name` = 'The Stonecore Keystone +6 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Stonecore to begin a +6 Mythic Keystone challenge.';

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
VALUES (1007024, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Stonecore Keystone +7 (Pars-WoW) (map 725, item 1007025)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007025,
    `name` = 'The Stonecore Keystone +7 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Stonecore to begin a +7 Mythic Keystone challenge.';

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
VALUES (1007025, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Stonecore Keystone +8 (Pars-WoW) (map 725, item 1007026)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007026,
    `name` = 'The Stonecore Keystone +8 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Stonecore to begin a +8 Mythic Keystone challenge.';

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
VALUES (1007026, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Stonecore Keystone +9 (Pars-WoW) (map 725, item 1007027)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007027,
    `name` = 'The Stonecore Keystone +9 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Stonecore to begin a +9 Mythic Keystone challenge.';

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
VALUES (1007027, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Stonecore Keystone +10 (Pars-WoW) (map 725, item 1007028)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007028,
    `name` = 'The Stonecore Keystone +10 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Stonecore to begin a +10 Mythic Keystone challenge.';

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
VALUES (1007028, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Stonecore Keystone +11 (Pars-WoW) (map 725, item 1007029)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007029,
    `name` = 'The Stonecore Keystone +11 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Stonecore to begin a +11 Mythic Keystone challenge.';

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
VALUES (1007029, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Stonecore Keystone +12 (Pars-WoW) (map 725, item 1007030)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007030,
    `name` = 'The Stonecore Keystone +12 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Stonecore to begin a +12 Mythic Keystone challenge.';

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
VALUES (1007030, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Stonecore Keystone +13 (Pars-WoW) (map 725, item 1007031)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007031,
    `name` = 'The Stonecore Keystone +13 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Stonecore to begin a +13 Mythic Keystone challenge.';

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
VALUES (1007031, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Stonecore Keystone +14 (Pars-WoW) (map 725, item 1007032)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007032,
    `name` = 'The Stonecore Keystone +14 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Stonecore to begin a +14 Mythic Keystone challenge.';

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
VALUES (1007032, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Stonecore Keystone +15 (Pars-WoW) (map 725, item 1007033)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007033,
    `name` = 'The Stonecore Keystone +15 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Stonecore to begin a +15 Mythic Keystone challenge.';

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
VALUES (1007033, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Stonecore Keystone +16 (Pars-WoW) (map 725, item 1007034)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007034,
    `name` = 'The Stonecore Keystone +16 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Stonecore to begin a +16 Mythic Keystone challenge.';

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
VALUES (1007034, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Stonecore Keystone +17 (Pars-WoW) (map 725, item 1007035)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007035,
    `name` = 'The Stonecore Keystone +17 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Stonecore to begin a +17 Mythic Keystone challenge.';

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
VALUES (1007035, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Stonecore Keystone +18 (Pars-WoW) (map 725, item 1007036)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007036,
    `name` = 'The Stonecore Keystone +18 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Stonecore to begin a +18 Mythic Keystone challenge.';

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
VALUES (1007036, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Stonecore Keystone +19 (Pars-WoW) (map 725, item 1007037)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007037,
    `name` = 'The Stonecore Keystone +19 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Stonecore to begin a +19 Mythic Keystone challenge.';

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
VALUES (1007037, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Stonecore Keystone +20 (Pars-WoW) (map 725, item 1007038)
UPDATE `tmp_keystone_catalog_item`
SET `entry` = 1007038,
    `name` = 'The Stonecore Keystone +20 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Stonecore to begin a +20 Mythic Keystone challenge.';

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
VALUES (1007038, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- Keep the old generic item script registered for characters who still own it.
INSERT INTO `item_script_names` (`Id`, `ScriptName`)
VALUES (1007000, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

DROP TEMPORARY TABLE `tmp_keystone_catalog_item`;

SELECT `entry`, `name`, `displayid`, `Quality`, `spellid_1`
FROM `item_template`
WHERE `entry` BETWEEN 1007001 AND 1007038
ORDER BY `entry`;

-- Expected verification: 38 item templates and 38 matching item-script bindings.
SELECT
    COUNT(*) AS catalog_items,
    SUM(`name` LIKE '%(Pars-WoW)') AS pars_wow_named_items
FROM `item_template`
WHERE `entry` BETWEEN 1007001 AND 1007038;

SELECT COUNT(*) AS bound_keystone_items
FROM `item_script_names`
WHERE `Id` BETWEEN 1007001 AND 1007038
  AND `ScriptName` = 'item_keystone_pilot';
