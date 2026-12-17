
-- =====================================================
-- Dragon Soul - Yor'sahj the Unsleeping
-- WoWSource434_V10
-- Database: WORLD
-- =====================================================

START TRANSACTION;

UPDATE `creature_template`
SET `ScriptName` = 'boss_unsleeping'
WHERE `entry` = 55312;

UPDATE `creature_template`
SET `ScriptName` = 'npc_blood'
WHERE `entry` IN (
    55862,
    55863,
    55864,
    55865,
    55866,
    55867
);

UPDATE `creature_template`
SET `ScriptName` = 'npc_mana_void'
WHERE `entry` = 56231;

UPDATE `creature_template`
SET `ScriptName` = 'npc_forgotten_one'
WHERE `entry` = 56265;

COMMIT;

-- =====================================================
-- Verification
-- =====================================================

SELECT
    `entry`,
    `name`,
    `ScriptName`
FROM `creature_template`
WHERE `entry` IN (
    55312,
    55862,
    55863,
    55864,
    55865,
    55866,
    55867,
    56231,
    56265
)
ORDER BY `entry`;
