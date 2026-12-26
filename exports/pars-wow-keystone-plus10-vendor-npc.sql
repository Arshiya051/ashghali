-- Pars-WoW Mythic Keystone +10 Vendor NPC
-- New NPC entry: 61009
-- Clones existing creature_template entry 61000, preserving its appearance/configuration.
-- Adds generated items 1108000..1108306 to npc_vendor.
-- Additive / duplicate-safe: INSERT IGNORE only; no live-table DELETE, REPLACE, or UPDATE.
-- Prerequisites: import matching item SQL first; creature_template entry 61000 must exist.

SET @PARS_KEYSTONE_NPC_ENTRY := 61009;
SET @PARS_KEYSTONE_BASE_NPC := 61000;

CREATE TEMPORARY TABLE IF NOT EXISTS `tmp_pars_keystone_npc_template` LIKE `creature_template`;
DELETE FROM `tmp_pars_keystone_npc_template`;
INSERT INTO `tmp_pars_keystone_npc_template`
SELECT * FROM `creature_template`
WHERE `entry` = @PARS_KEYSTONE_BASE_NPC
LIMIT 1;

UPDATE `tmp_pars_keystone_npc_template`
SET `entry` = @PARS_KEYSTONE_NPC_ENTRY,
    `name` = 'Pars-WoW Mythic Keystone +10 Vendor',
    `subname` = 'Mythic Dungeon Equipment';

INSERT IGNORE INTO `creature_template`
SELECT * FROM `tmp_pars_keystone_npc_template`;

DROP TEMPORARY TABLE IF EXISTS `tmp_pars_keystone_npc_template`;

INSERT IGNORE INTO `npc_vendor`
(`entry`, `slot`, `item`, `maxcount`, `incrtime`, `ExtendedCost`, `type`)
SELECT @PARS_KEYSTONE_NPC_ENTRY, 0, `entry`, 0, 0, 0, 1
FROM `item_template`
WHERE `entry` BETWEEN 1108000 AND 1108306
  AND EXISTS (SELECT 1 FROM `creature_template` WHERE `entry` = @PARS_KEYSTONE_NPC_ENTRY)
ORDER BY `entry`;

SELECT `entry`, `name`, `subname` FROM `creature_template` WHERE `entry` = @PARS_KEYSTONE_NPC_ENTRY;
SELECT COUNT(*) AS keystone_plus10_vendor_items FROM `npc_vendor` WHERE `entry` = @PARS_KEYSTONE_NPC_ENTRY AND `item` BETWEEN 1108000 AND 1108306;
