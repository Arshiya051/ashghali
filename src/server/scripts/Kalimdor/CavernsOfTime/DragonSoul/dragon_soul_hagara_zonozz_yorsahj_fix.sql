-- =====================================================================
-- Dragon Soul - Hagara / Zon'ozz / Yor'sahj  (WoWSource434_V10)
-- Database: WORLD.   BACK UP the world DB before importing.
-- Safe to run more than once. It only touches ScriptName/AIName of the
-- entries below and the instance script of map 967. No spawns, loot or
-- spell data are deleted.
-- =====================================================================

START TRANSACTION;

-- Instance script must resolve, otherwise every GetDragonSoulAI<>() boss
-- (Yor'sahj, Hagara, ...) silently falls back to the default AI.
UPDATE `instance_template` SET `script` = 'instance_dragon_soul' WHERE `map` = 967;

-- ---------------------------------------------------------------------
-- Hagara the Stormbinder
-- ---------------------------------------------------------------------
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'boss_hagara'                   WHERE `entry` = 55689;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_ice_wave'                  WHERE `entry` = 56104;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_crystal_conductor'         WHERE `entry` = 56165;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_bound_lightning_elemental' WHERE `entry` = 56700;

-- ---------------------------------------------------------------------
-- Warlord Zon'ozz (boss + Gorath adds + Void Diffusion sphere)
-- ---------------------------------------------------------------------
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'boss_warlord'            WHERE `entry` = 55308;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_sphere'              WHERE `entry` = 55334;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_eye_of_gorath'       WHERE `entry` = 55416;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_eye_of_gorath_s'     WHERE `entry` = 57875;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_scourge_of_gorath'   WHERE `entry` = 55417;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_scourge_of_gorath_s' WHERE `entry` = 57877;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_claw_of_gorath'      WHERE `entry` = 55418;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_claw_of_gorath_s'    WHERE `entry` = 57890;

-- ---------------------------------------------------------------------
-- Yor'sahj the Unsleeping (boss + 6 globules + Mana Void + Forgotten One)
-- ---------------------------------------------------------------------
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'boss_unsleeping'  WHERE `entry` = 55312;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_blood'        WHERE `entry` IN (55862, 55863, 55864, 55865, 55866, 55867);
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_mana_void'    WHERE `entry` = 56231;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_forgotten_one' WHERE `entry` = 56265;

COMMIT;

-- =====================================================================
-- Verification (read-only)
-- =====================================================================
SELECT `map`, `script` FROM `instance_template` WHERE `map` = 967;

SELECT `entry`, `name`, `AIName`, `ScriptName`
FROM `creature_template`
WHERE `entry` IN (55689, 56104, 56165, 56700, 55308, 55334, 55416, 57875, 55417, 57877,
                  55418, 57890, 55312, 55862, 55863, 55864, 55865, 55866, 55867, 56231, 56265)
ORDER BY `entry`;

-- Diagnostic: bosses talk through creature_text. A missing group only logs
-- an error, it does not crash, but the boss stays silent.
SELECT `entry`, `groupid`, COUNT(*) AS `lines`
FROM `creature_text`
WHERE `entry` IN (55308, 55312)
GROUP BY `entry`, `groupid`
ORDER BY `entry`, `groupid`;

-- Diagnostic: two scripts bound to the same transport NPCs. If
-- world_transport_fix.sql was imported, 572870/572880/572890 now point to
-- 'npc_ds_transport_drake', which does NOT exist in the supplied
-- dragon_soul_teleport_and_transport.cpp (direct-teleport version).
-- Expected with the supplied C++: npc_nethestrasz / npc_eiendormi / npc_valeera_tele.
SELECT `entry`, `name`, `VehicleId`, `AIName`, `ScriptName`
FROM `creature_template`
WHERE `entry` IN (572870, 572880, 572890);
