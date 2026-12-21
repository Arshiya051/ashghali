-- Pars-WoW / world1
-- Quest audit batch 1-500: restore the 10 Grik'nir's Servants objective for quest 218.
--
-- Findings:
-- * Quest 218 requires killing 10 creatures with entry 37514 (Grik'nir's Servant).
-- * Template 37514 exists and uses visible model 27501; creature_model_info contains 27501.
-- * The 14 existing spawns in the exact Frostmane Hovel cave area (map 0, zone 1, area 132)
--   still use legacy entry 946 (Frostmane Novice), the pre-Cataclysm creature.
-- * Entry 946 has no quest references and these 14 spawn GUIDs have no creature_addon rows.
-- * Existing coordinates are retained; this does not add or guess any position.

-- Preflight: inspect the exact 14 legacy spawns before changing their entry.
SELECT guid, id, map, zone, area, phaseMask, position_x, position_y, position_z, orientation
FROM creature
WHERE guid IN (36533, 36535, 36538, 36567, 36572, 36576, 36581, 36582, 36585, 36587, 36593, 36594, 36595, 36600)
ORDER BY guid;

-- Rebind the existing cave spawns to the Cataclysm quest objective creature.
UPDATE creature
SET id = 37514
WHERE id = 946
  AND map = 0
  AND zone = 1
  AND area = 132
  AND guid IN (36533, 36535, 36538, 36567, 36572, 36576, 36581, 36582, 36585, 36587, 36593, 36594, 36595, 36600);

-- Verify all 14 GUIDs now resolve to the required objective creature.
SELECT guid, id, map, zone, area, phaseMask, position_x, position_y, position_z, orientation
FROM creature
WHERE guid IN (36533, 36535, 36538, 36567, 36572, 36576, 36581, 36582, 36585, 36587, 36593, 36594, 36595, 36600)
ORDER BY guid;

SELECT entry, name, modelid1, minlevel, maxlevel, faction_A, faction_H, npcflag, AIName
FROM creature_template
WHERE entry = 37514;

SELECT modelid, bounding_radius, combat_reach, gender
FROM creature_model_info
WHERE modelid = 27501;
