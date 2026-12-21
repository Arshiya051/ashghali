-- Pars-WoW / world1
-- Quest audit batch 1-500.
--
-- Verified corrections:
-- 1) Quest 310 (Bitter Rivals) starts at Marleth Barleybrew (creature 1375).
--    Its completion is performed by clicking the existing "Unguarded Thunder Ale Barrel"
--    GameObject (entry 270). The template and a live spawn exist, but the involvedrelation
--    row was missing. Add the relation so the objective can be handed in at the barrel.
-- 2) Quests 256, 397 and 415 are obsolete/unavailable in the Cataclysm 4.0.3a+ game version.
--    Hide them using QUEST_FLAGS_UNAVAILABLE (0x4000), preserving their other flags.
--
-- No spawn coordinates or display IDs are changed.

START TRANSACTION;

-- Preflight: quest 310's real start NPC, end GameObject template and existing spawn.
SELECT Id, Title, Method, Flags, SourceItemId, RequiredNpcOrGo1, RequiredNpcOrGoCount1
FROM quest_template
WHERE Id = 310;

SELECT entry, name, type, displayId, flags, size
FROM gameobject_template
WHERE entry = 270;

SELECT guid, id, map, position_x, position_y, position_z, orientation, phaseMask
FROM gameobject
WHERE id = 270;

SELECT id, quest
FROM creature_questrelation
WHERE id = 1375 AND quest = 310;

SELECT id, quest
FROM gameobject_involvedrelation
WHERE id = 270 AND quest = 310;

-- Add the missing turn-in relation to the existing, visible, spawned barrel.
INSERT IGNORE INTO gameobject_involvedrelation (id, quest)
SELECT 270, 310
WHERE EXISTS (SELECT 1 FROM gameobject_template WHERE entry = 270)
  AND EXISTS (SELECT 1 FROM gameobject WHERE id = 270);

-- Mark only confirmed obsolete Cataclysm quests unavailable.
-- QUEST_FLAGS_UNAVAILABLE = 0x4000. Bitwise OR preserves all other quest flags.
UPDATE quest_template
SET Flags = (Flags | 16384)
WHERE Id IN (256, 397, 415)
  AND (Flags & 16384) = 0;

-- Verification.
SELECT id, quest
FROM gameobject_involvedrelation
WHERE id = 270 AND quest = 310;

SELECT Id, Title, Flags, (Flags & 16384) AS IsUnavailable
FROM quest_template
WHERE Id IN (256, 397, 415);

COMMIT;
