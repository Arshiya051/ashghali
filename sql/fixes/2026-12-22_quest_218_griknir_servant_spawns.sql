-- Pars-WoW / world1
-- Quest audit batch 1-500: Cataclysm 4.3.4 compatibility fix for quest 218.
--
-- IMPORTANT VERSION CHECK:
-- * Quest 218 (Ice and Fire) is the Coldridge Valley starter quest.
-- * In the 4.3.4-era world data, its "Grik'nir's Servant" objective is represented by
--   Frostmane Novice entry 946. The 13 existing Frostmane Novice spawns in the Coldridge Valley
--   (plus one in the adjacent Dun Morogh area) are already valid and have the correct legacy client models (27492/27493).
-- * Entry 37514 ("Grik'nir's Servant") is a later-added entry (4.4.0 data) and is not
--   appropriate to spawn for a 4.3.4.15595 client. Its template values (level 1, faction 35,
--   npcflag 3) also identify it as a quest/NPC template rather than the hostile level-4 mobs.
-- * Therefore do NOT change any creature spawn IDs or coordinates. Change the quest objective
--   to the 4.3.4-compatible creature entry 946.
--
-- This migration only changes the objective creature ID when the expected templates and
-- original 14 spawns exist. It does not invent or alter any spawn.

-- Preflight: quest objective and the valid 4.3.4 Frostmane Novice spawns.
SELECT Id, Title, RequiredNpcOrGo1, RequiredNpcOrGoCount1,
       RequiredNpcOrGo2, RequiredNpcOrGoCount2,
       RequiredNpcOrGo3, RequiredNpcOrGoCount3
FROM quest_template
WHERE Id = 218;

SELECT entry, name, modelid1, modelid2, minlevel, maxlevel, faction_A, faction_H, npcflag
FROM creature_template
WHERE entry IN (946, 37514);

SELECT COUNT(*) AS ExistingFrostmaneNoviceSpawns
FROM creature
WHERE id = 946 AND map = 0 AND zone = 1 AND area = 132;

SELECT guid, id, map, zone, area, phaseMask, position_x, position_y, position_z, orientation
FROM creature
WHERE id = 946 AND map = 0 AND zone = 1 AND area = 132
ORDER BY guid;

-- Use the 4.3.4 Frostmane Novice entry for the "Grik'nir's Servant" objective.
-- Preserve the required count (10) and every existing creature spawn.
UPDATE quest_template
SET RequiredNpcOrGo2 = 946
WHERE Id = 218
  AND RequiredNpcOrGo2 = 37514
  AND RequiredNpcOrGoCount2 = 10
  AND EXISTS (SELECT 1 FROM creature_template WHERE entry = 946)
  AND (SELECT COUNT(*) FROM creature
       WHERE id = 946 AND map = 0 AND zone = 1 AND area = 132) = 13;

-- Verification.
SELECT Id, Title, RequiredNpcOrGo2, RequiredNpcOrGoCount2
FROM quest_template
WHERE Id = 218;

SELECT COUNT(*) AS PreservedFrostmaneNoviceSpawns
FROM creature
WHERE id = 946 AND map = 0 AND zone = 1 AND area = 132;
