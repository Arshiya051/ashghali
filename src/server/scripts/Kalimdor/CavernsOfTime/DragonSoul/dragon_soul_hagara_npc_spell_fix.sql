-- =====================================================================
-- Dragon Soul - Hagara the Stormbinder + Yor'sahj globules : NPC / spell fix
-- Database: WORLD.  BACK UP before importing. Safe to run more than once.
-- Works with both creature_template layouts (faction / faction_A+faction_H).
--
-- NPC entries (from dragon_soul.h):
--   55689 Hagara the Stormbinder      56104 Ice Wave
--   56136 Frozen Binding Crystal      48916 Icicle
--   56165 Crystal Conductor           56700 Bound Lightning Elemental
-- =====================================================================

START TRANSACTION;

-- 1) Scripts ----------------------------------------------------------
UPDATE `creature_template` SET `AIName`='', `ScriptName`='boss_hagara'                   WHERE `entry`=55689;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_ice_wave'                  WHERE `entry`=56104;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_frozen_binding_crystal'    WHERE `entry`=56136;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_hagara_icicle'             WHERE `entry`=48916;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_crystal_conductor'         WHERE `entry`=56165;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_bound_lightning_elemental' WHERE `entry`=56700;

-- 2) Flags: carriers (wave / icicle / conductor) = not attackable + not selectable
--           crystals + elementals                = fully attackable
--    (2 = NON_ATTACKABLE, 33554432 = NOT_SELECTABLE)
UPDATE `creature_template` SET `unit_flags`=33554434, `MovementType`=0 WHERE `entry` IN (56104, 48916, 56165);
UPDATE `creature_template` SET `unit_flags`=0,        `MovementType`=0 WHERE `entry` IN (56136, 56700);

-- 3) Faction 14 (hostile to players) - column name differs between cores
SET @fcol := (SELECT COLUMN_NAME FROM information_schema.COLUMNS
              WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'creature_template'
                AND COLUMN_NAME IN ('faction', 'faction_A')
              ORDER BY (COLUMN_NAME = 'faction') DESC LIMIT 1);

SET @sql := IF(@fcol = 'faction_A',
    'UPDATE `creature_template` SET `faction_A`=14, `faction_H`=14 WHERE `entry` IN (56104,56136,48916,56165,56700)',
    IF(@fcol = 'faction',
       'UPDATE `creature_template` SET `faction`=14 WHERE `entry` IN (56104,56136,48916,56165,56700)',
       'SELECT ''faction column not found'' AS warning'));
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

-- 4) Yor'sahj globules: Fusing Vapors (103968) must NOT be a permanent aura on the
--    globule (it heals everything in range, boss included). The script does the
--    real mechanic (once per globule, <50% hp, heals OTHER globules by 5%).
UPDATE `creature_template_addon`
SET `auras` = TRIM(REPLACE(`auras`, '103968', ''))
WHERE `entry` IN (55862, 55863, 55864, 55865, 55866, 55867) AND `auras` LIKE '%103968%';

COMMIT;

-- =====================================================================
-- Verification / diagnostics (read-only)
-- =====================================================================
SELECT `entry`, `name`, `unit_flags`, `MovementType`, `AIName`, `ScriptName`
FROM `creature_template`
WHERE `entry` IN (55689, 56104, 56136, 48916, 56165, 56700)
ORDER BY `entry`;

-- Anything else that still applies Fusing Vapors to the globules?
SELECT 'creature_template_addon' AS src, `entry`, `auras` FROM `creature_template_addon`
WHERE `entry` IN (55862,55863,55864,55865,55866,55867) AND `auras` LIKE '%103968%';
SELECT 'spell_linked_spell' AS src, `spell_trigger`, `spell_effect`, `comment` FROM `spell_linked_spell`
WHERE `spell_trigger` IN (103968, 105256, 105409, 105465, 105369, 105311, 105312)
   OR `spell_effect`  IN (103968, 105256, 105409, 105465, 105369, 105311, 105312);

-- Custom spell overrides on the Hagara spells (a broken override is a common reason a
-- DBC spell "exists but does not work"). Run only if the table exists in your DB:
-- SELECT `Id`, `Effect1`, `EffectApplyAuraName1`, `ImplicitTargetA1`, `Attributes`
-- FROM `spell_dbc` WHERE `Id` IN (105256,105409,105465,105369,105311,105312,105265,109315,108934,104448,105289,107850,105313);

-- Spell target conditions on those spells (SourceTypeOrReferenceId 13 = implicit target)
SELECT `SourceTypeOrReferenceId`, `SourceEntry`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`
FROM `conditions`
WHERE `SourceTypeOrReferenceId` IN (13, 17)
  AND `SourceEntry` IN (105256,105409,105465,105369,105311,105312,105265,109315,108934);
