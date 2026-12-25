-- Pars-WoW Keystone +2 Vendor NPC
-- New NPC entry: 61001
-- Clones the existing Pars-WoW vendor template 61000, changing only entry/name/subname.
-- Adds vendor rows for new items 1100000..1100306.
-- Additive / duplicate-safe: INSERT IGNORE only; no DELETE, REPLACE, or UPDATE on live tables.
-- Prerequisite: item SQL must be imported first, and creature_template entry 61000 must exist.

SET @PARS_KEYSTONE_NPC_ENTRY := 61001;
SET @PARS_KEYSTONE_BASE_NPC := 61000;

-- Clone the known-good 61000 creature template to 61001 without changing its appearance or flags.
CREATE TEMPORARY TABLE IF NOT EXISTS `tmp_pars_keystone_npc_template` LIKE `creature_template`;
DELETE FROM `tmp_pars_keystone_npc_template`;
INSERT INTO `tmp_pars_keystone_npc_template`
SELECT * FROM `creature_template`
WHERE `entry` = @PARS_KEYSTONE_BASE_NPC
LIMIT 1;

UPDATE `tmp_pars_keystone_npc_template`
SET `entry` = @PARS_KEYSTONE_NPC_ENTRY,
    `name` = 'Pars-WoW Keystone +2 Vendor',
    `subname` = 'Heroic Dungeon Equipment';

-- If 61001 already exists, it is left untouched.
INSERT IGNORE INTO `creature_template`
SELECT * FROM `tmp_pars_keystone_npc_template`;

DROP TEMPORARY TABLE IF EXISTS `tmp_pars_keystone_npc_template`;

-- Add all 307 new items to the new NPC vendor inventory.
-- Existing vendor rows are not changed; duplicates are skipped.
INSERT IGNORE INTO `npc_vendor`
(`entry`, `slot`, `item`, `maxcount`, `incrtime`, `ExtendedCost`, `type`)
SELECT
    @PARS_KEYSTONE_NPC_ENTRY,
    0,
    `entry`,
    0,
    0,
    0,
    1
FROM `item_template`
WHERE `entry` BETWEEN 1100000 AND 1100306
  AND EXISTS (
      SELECT 1 FROM `creature_template`
      WHERE `entry` = @PARS_KEYSTONE_NPC_ENTRY
  )
ORDER BY `entry`;

-- Verification:
SELECT `entry`, `name`, `subname`
FROM `creature_template`
WHERE `entry` = @PARS_KEYSTONE_NPC_ENTRY;

SELECT COUNT(*) AS keystone_plus2_vendor_items
FROM `npc_vendor`
WHERE `entry` = @PARS_KEYSTONE_NPC_ENTRY
  AND `item` BETWEEN 1100000 AND 1100306;
