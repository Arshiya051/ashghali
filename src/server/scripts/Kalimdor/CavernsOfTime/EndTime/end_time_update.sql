-- End Time (Caverns of Time) - fix Murozond Time of Sand
-- WoWSource434 V10 / Deathcore 4.3.4

-- The Hourglass of Time (gameobject_template entry 209249) had no script
-- name in the database, so clicking it during the Murozond fight never
-- reached the C++ GameObject script `go_murozond_hourglass` and the
-- "Time of Sand" (Rewind Time) system was inert.
--
-- This binds the GO template to the script. The script name
-- 'go_murozond_hourglass' is registered by AddSC_boss_murozond().

UPDATE `gameobject_template`
SET `ScriptName` = 'go_murozond_hourglass'
WHERE `entry` = 209249;

-- Verification query: the hourglass must show the script name now.
SELECT `entry`, `name`, `IconId`, `ScriptName`
FROM `gameobject_template`
WHERE `entry` = 209249;
