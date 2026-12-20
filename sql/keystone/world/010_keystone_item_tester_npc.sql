-- ============================================================================
-- PARS-WOW | Keystone +2 Item Tester NPC
-- Target: world1 | MySQL 5.7 / SQLyog
--
-- NPC entry: 9001001
-- ScriptName: npc_keystone_item_tester
--
-- The creature template is cloned from a standard humanoid NPC (28951) so
-- display/model and movement defaults are inherited from the local DB.
-- The script itself is registered by AddSC_keystone_steward().
--
-- After importing, spawn the NPC in-game with:
--   .npc add 9001001
--
-- The NPC reads keystone_dungeon_item_catalog and item_template, displays
-- +2 items grouped by dungeon, 10 items per page, and grants the selected item.
-- It does not alter any loot tables.
-- ============================================================================

USE `world1`;

SET @kw_tester_entry := 9001001;
SET @kw_tester_source_entry := 28951;

-- Build a full-column clone using this server's actual creature_template schema.
-- Only entry, name, subname and ScriptName are replaced.
SET SESSION group_concat_max_len = 1048576;

SELECT GROUP_CONCAT(
    CONCAT('`', COLUMN_NAME, '`')
    ORDER BY ORDINAL_POSITION SEPARATOR ','
)
INTO @kw_tester_columns
FROM INFORMATION_SCHEMA.COLUMNS
WHERE TABLE_SCHEMA = DATABASE()
  AND TABLE_NAME = 'creature_template';

SELECT GROUP_CONCAT(
    CASE
        WHEN COLUMN_NAME = 'entry' THEN '@kw_tester_entry'
        WHEN COLUMN_NAME = 'name' THEN QUOTE('Pars-WoW Keystone Item Tester')
        WHEN COLUMN_NAME = 'subname' THEN QUOTE('Keystone +2 Item Preview')
        WHEN COLUMN_NAME = 'ScriptName' THEN QUOTE('npc_keystone_item_tester')
        ELSE CONCAT('src.`', COLUMN_NAME, '`')
    END
    ORDER BY ORDINAL_POSITION SEPARATOR ','
)
INTO @kw_tester_selects
FROM INFORMATION_SCHEMA.COLUMNS
WHERE TABLE_SCHEMA = DATABASE()
  AND TABLE_NAME = 'creature_template';

SET @kw_tester_sql := CONCAT(
    'INSERT INTO `creature_template` (', @kw_tester_columns, ') ',
    'SELECT ', @kw_tester_selects, ' ',
    'FROM `creature_template` src ',
    'WHERE src.`entry` = ', @kw_tester_source_entry, ' ',
    'AND NOT EXISTS (SELECT 1 FROM `creature_template` old ',
    'WHERE old.`entry` = ', @kw_tester_entry, ')'
);

PREPARE kw_tester_stmt FROM @kw_tester_sql;
EXECUTE kw_tester_stmt;
DEALLOCATE PREPARE kw_tester_stmt;

-- Ensure the tester can open its gossip menu.
UPDATE `creature_template`
SET `name` = 'Pars-WoW Keystone Item Tester',
    `subname` = 'Keystone +2 Item Preview',
    `ScriptName` = 'npc_keystone_item_tester',
    `npcflag` = (`npcflag` | 1)
WHERE `entry` = @kw_tester_entry
  AND `ScriptName` = 'npc_keystone_item_tester';

-- Verification: this must return exactly one row with the expected ScriptName.
SELECT `entry`, `name`, `subname`, `npcflag`, `ScriptName`,
       `modelid1`, `modelid2`, `modelid3`, `modelid4`
FROM `creature_template`
WHERE `entry` = @kw_tester_entry;

-- If the verification query returns zero rows, check whether source creature
-- 28951 exists in creature_template before proceeding.
SELECT `entry`, `name`
FROM `creature_template`
WHERE `entry` = @kw_tester_source_entry;

-- END
