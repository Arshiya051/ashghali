-- Dragon Soul transport and progression fix for WoWSource434_V10
-- Run against the world database after replacing the C++ files.
-- Back up creature_template before applying.

UPDATE `creature_template`
SET `AIName` = '', `ScriptName` = 'npc_ds_transport_drake'
WHERE `entry` IN (572870, 572880, 572890);

UPDATE `creature_template` SET `ScriptName` = 'travel_to_wyrmrest_base' WHERE `entry` = 57882;
UPDATE `creature_template` SET `ScriptName` = 'travel_to_the_eye_of_eternity' WHERE `entry` = 57377;
UPDATE `creature_template` SET `ScriptName` = 'travel_to_the_deck_of_the_skyfire' WHERE `entry` = 57378;
UPDATE `creature_template` SET `ScriptName` = 'travel_to_wyrmrest_summit' WHERE `entry` = 57379;
UPDATE `creature_template` SET `ScriptName` = 'travel_to_Maelstrom' WHERE `entry` = 57443;
UPDATE `creature_template` SET `ScriptName` = 'npc_trall_vs_ultraxion' WHERE `entry` = 56667;

-- Verify transport drakes and progression portal bindings.
SELECT `entry`, `name`, `VehicleId`, `AIName`, `ScriptName`, `InhabitType`
FROM `creature_template`
WHERE `entry` IN (572870, 572880, 572890, 56667, 57377, 57378, 57379, 57882);
