-- ============================================================================
-- PARS-WOW | The Vortex Pinnacle Keystone key items
-- Map 657 | Cataclysm 4.3.4 | MySQL 5.7 / SQLyog
--
-- Adds only Keystone activation items (+2 through +20), NOT dungeon gear.
-- Clones the already-used Keystone model from item_template entry 28769.
-- New reserved entries: 1007039-1007057.
-- No Item.db2 / Item-sparse.db2 patch is required.
-- Run against world1 after the source branch has been compiled/deployed.
-- ============================================================================

USE `world1`;

SELECT COUNT(*) AS source_keystone_template_rows
FROM `item_template`
WHERE `entry` = 28769;

DROP TEMPORARY TABLE IF EXISTS `tmp_vortex_keystone_item`;
CREATE TEMPORARY TABLE `tmp_vortex_keystone_item` LIKE `item_template`;
INSERT INTO `tmp_vortex_keystone_item`
SELECT * FROM `item_template` WHERE `entry` = 28769;

-- The Vortex Pinnacle Keystone +2 (Pars-WoW), item 1007039
UPDATE `tmp_vortex_keystone_item`
SET `entry` = 1007039,
    `name` = 'The Vortex Pinnacle Keystone +2 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Vortex Pinnacle to begin a +2 Mythic Keystone challenge.';

INSERT INTO `item_template`
SELECT * FROM `tmp_vortex_keystone_item`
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
VALUES (1007039, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Vortex Pinnacle Keystone +3 (Pars-WoW), item 1007040
UPDATE `tmp_vortex_keystone_item`
SET `entry` = 1007040,
    `name` = 'The Vortex Pinnacle Keystone +3 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Vortex Pinnacle to begin a +3 Mythic Keystone challenge.';

INSERT INTO `item_template`
SELECT * FROM `tmp_vortex_keystone_item`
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
VALUES (1007040, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Vortex Pinnacle Keystone +4 (Pars-WoW), item 1007041
UPDATE `tmp_vortex_keystone_item`
SET `entry` = 1007041,
    `name` = 'The Vortex Pinnacle Keystone +4 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Vortex Pinnacle to begin a +4 Mythic Keystone challenge.';

INSERT INTO `item_template`
SELECT * FROM `tmp_vortex_keystone_item`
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
VALUES (1007041, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Vortex Pinnacle Keystone +5 (Pars-WoW), item 1007042
UPDATE `tmp_vortex_keystone_item`
SET `entry` = 1007042,
    `name` = 'The Vortex Pinnacle Keystone +5 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Vortex Pinnacle to begin a +5 Mythic Keystone challenge.';

INSERT INTO `item_template`
SELECT * FROM `tmp_vortex_keystone_item`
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
VALUES (1007042, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Vortex Pinnacle Keystone +6 (Pars-WoW), item 1007043
UPDATE `tmp_vortex_keystone_item`
SET `entry` = 1007043,
    `name` = 'The Vortex Pinnacle Keystone +6 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Vortex Pinnacle to begin a +6 Mythic Keystone challenge.';

INSERT INTO `item_template`
SELECT * FROM `tmp_vortex_keystone_item`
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
VALUES (1007043, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Vortex Pinnacle Keystone +7 (Pars-WoW), item 1007044
UPDATE `tmp_vortex_keystone_item`
SET `entry` = 1007044,
    `name` = 'The Vortex Pinnacle Keystone +7 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Vortex Pinnacle to begin a +7 Mythic Keystone challenge.';

INSERT INTO `item_template`
SELECT * FROM `tmp_vortex_keystone_item`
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
VALUES (1007044, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Vortex Pinnacle Keystone +8 (Pars-WoW), item 1007045
UPDATE `tmp_vortex_keystone_item`
SET `entry` = 1007045,
    `name` = 'The Vortex Pinnacle Keystone +8 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Vortex Pinnacle to begin a +8 Mythic Keystone challenge.';

INSERT INTO `item_template`
SELECT * FROM `tmp_vortex_keystone_item`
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
VALUES (1007045, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Vortex Pinnacle Keystone +9 (Pars-WoW), item 1007046
UPDATE `tmp_vortex_keystone_item`
SET `entry` = 1007046,
    `name` = 'The Vortex Pinnacle Keystone +9 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Vortex Pinnacle to begin a +9 Mythic Keystone challenge.';

INSERT INTO `item_template`
SELECT * FROM `tmp_vortex_keystone_item`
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
VALUES (1007046, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Vortex Pinnacle Keystone +10 (Pars-WoW), item 1007047
UPDATE `tmp_vortex_keystone_item`
SET `entry` = 1007047,
    `name` = 'The Vortex Pinnacle Keystone +10 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Vortex Pinnacle to begin a +10 Mythic Keystone challenge.';

INSERT INTO `item_template`
SELECT * FROM `tmp_vortex_keystone_item`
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
VALUES (1007047, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Vortex Pinnacle Keystone +11 (Pars-WoW), item 1007048
UPDATE `tmp_vortex_keystone_item`
SET `entry` = 1007048,
    `name` = 'The Vortex Pinnacle Keystone +11 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Vortex Pinnacle to begin a +11 Mythic Keystone challenge.';

INSERT INTO `item_template`
SELECT * FROM `tmp_vortex_keystone_item`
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
VALUES (1007048, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Vortex Pinnacle Keystone +12 (Pars-WoW), item 1007049
UPDATE `tmp_vortex_keystone_item`
SET `entry` = 1007049,
    `name` = 'The Vortex Pinnacle Keystone +12 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Vortex Pinnacle to begin a +12 Mythic Keystone challenge.';

INSERT INTO `item_template`
SELECT * FROM `tmp_vortex_keystone_item`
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
VALUES (1007049, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Vortex Pinnacle Keystone +13 (Pars-WoW), item 1007050
UPDATE `tmp_vortex_keystone_item`
SET `entry` = 1007050,
    `name` = 'The Vortex Pinnacle Keystone +13 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Vortex Pinnacle to begin a +13 Mythic Keystone challenge.';

INSERT INTO `item_template`
SELECT * FROM `tmp_vortex_keystone_item`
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
VALUES (1007050, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Vortex Pinnacle Keystone +14 (Pars-WoW), item 1007051
UPDATE `tmp_vortex_keystone_item`
SET `entry` = 1007051,
    `name` = 'The Vortex Pinnacle Keystone +14 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Vortex Pinnacle to begin a +14 Mythic Keystone challenge.';

INSERT INTO `item_template`
SELECT * FROM `tmp_vortex_keystone_item`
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
VALUES (1007051, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Vortex Pinnacle Keystone +15 (Pars-WoW), item 1007052
UPDATE `tmp_vortex_keystone_item`
SET `entry` = 1007052,
    `name` = 'The Vortex Pinnacle Keystone +15 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Vortex Pinnacle to begin a +15 Mythic Keystone challenge.';

INSERT INTO `item_template`
SELECT * FROM `tmp_vortex_keystone_item`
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
VALUES (1007052, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Vortex Pinnacle Keystone +16 (Pars-WoW), item 1007053
UPDATE `tmp_vortex_keystone_item`
SET `entry` = 1007053,
    `name` = 'The Vortex Pinnacle Keystone +16 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Vortex Pinnacle to begin a +16 Mythic Keystone challenge.';

INSERT INTO `item_template`
SELECT * FROM `tmp_vortex_keystone_item`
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
VALUES (1007053, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Vortex Pinnacle Keystone +17 (Pars-WoW), item 1007054
UPDATE `tmp_vortex_keystone_item`
SET `entry` = 1007054,
    `name` = 'The Vortex Pinnacle Keystone +17 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Vortex Pinnacle to begin a +17 Mythic Keystone challenge.';

INSERT INTO `item_template`
SELECT * FROM `tmp_vortex_keystone_item`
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
VALUES (1007054, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Vortex Pinnacle Keystone +18 (Pars-WoW), item 1007055
UPDATE `tmp_vortex_keystone_item`
SET `entry` = 1007055,
    `name` = 'The Vortex Pinnacle Keystone +18 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Vortex Pinnacle to begin a +18 Mythic Keystone challenge.';

INSERT INTO `item_template`
SELECT * FROM `tmp_vortex_keystone_item`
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
VALUES (1007055, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Vortex Pinnacle Keystone +19 (Pars-WoW), item 1007056
UPDATE `tmp_vortex_keystone_item`
SET `entry` = 1007056,
    `name` = 'The Vortex Pinnacle Keystone +19 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Vortex Pinnacle to begin a +19 Mythic Keystone challenge.';

INSERT INTO `item_template`
SELECT * FROM `tmp_vortex_keystone_item`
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
VALUES (1007056, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- The Vortex Pinnacle Keystone +20 (Pars-WoW), item 1007057
UPDATE `tmp_vortex_keystone_item`
SET `entry` = 1007057,
    `name` = 'The Vortex Pinnacle Keystone +20 (Pars-WoW)',
    `Quality` = 4,
    `Flags` = 2048,
    `FlagsExtra` = 8192,
    `stackable` = 1,
    `spellid_1` = 8599,
    `spelltrigger_1` = 0,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `bonding` = 1,
    `description` = 'Right-click inside Heroic The Vortex Pinnacle to begin a +20 Mythic Keystone challenge.';

INSERT INTO `item_template`
SELECT * FROM `tmp_vortex_keystone_item`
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
VALUES (1007057, 'item_keystone_pilot')
ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

DROP TEMPORARY TABLE IF EXISTS `tmp_vortex_keystone_item`;

SELECT entry, name, displayid, spellid_1
FROM item_template
WHERE entry BETWEEN 1007039 AND 1007057
ORDER BY entry;

SELECT Id, ScriptName
FROM item_script_names
WHERE Id BETWEEN 1007039 AND 1007057
ORDER BY Id;
