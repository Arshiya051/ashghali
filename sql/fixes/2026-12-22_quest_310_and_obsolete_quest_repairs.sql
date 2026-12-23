-- Pars-WoW / world1
-- Quest audit batch 1-500.
--
-- Verified corrections:
-- 1) Quest 310 (Bitter Rivals) starts at Marleth Barleybrew (creature 1375).
--    Quest 310 completes at the existing "Unguarded Thunder Ale Barrel" GO (entry 270).
-- 2) Quest 311 (Return to Marleth) starts from that same GO (entry 270) and ends at
--    Marleth Barleybrew (creature 1375). The GO start relation for 311 was missing.
-- 3) Quest 403 (Guarded Thunderbrew Barrel) is an obsolete hidden helper quest removed
--    in Cataclysm; it should not be offered/recorded as an active quest.
-- 4) Quests 236, 256, 397, 403, 415, 312 and 325 are obsolete/unavailable legacy records
--    in the Cataclysm 4.3.4 catalog. Quest 236 is superseded by active updated record 13197,
--    which already has the correct Siege Master Stouthandle start/end relations. Quest 312
--    references Tundra MacGrann, removed in Cataclysm; quest 325 belongs to the old Morbent
--    Fel chain and references legacy Sven Yorgen entry 311, whose Cataclysm replacement is
--    entry 43861 in a different quest chain. Hide these records using QUEST_FLAGS_UNAVAILABLE.
--
-- No spawn coordinates or display IDs are changed.

START TRANSACTION;

-- Preflight: quest 310/311 chain, GO template/spawn and current relations.
SELECT Id, Title, Method, Flags, PrevQuestId, NextQuestId, NextQuestIdChain,
       SourceItemId, RequiredNpcOrGo1, RequiredNpcOrGoCount1
FROM quest_template
WHERE Id IN (308, 310, 311, 403);

SELECT entry, name, type, displayId, flags, size
FROM gameobject_template
WHERE entry = 270;

SELECT guid, id, map, position_x, position_y, position_z, orientation, phaseMask
FROM gameobject
WHERE id = 270;

SELECT id, quest
FROM creature_questrelation
WHERE id = 1375 AND quest IN (310, 311);

SELECT id, quest
FROM creature_involvedrelation
WHERE id = 1375 AND quest IN (310, 311);

SELECT id, quest
FROM gameobject_questrelation
WHERE id = 270 AND quest IN (310, 311);

SELECT id, quest
FROM gameobject_involvedrelation
WHERE id = 270 AND quest IN (310, 311);

-- Add the missing turn-in relation for quest 310 and start relation for follow-up quest 311.
INSERT IGNORE INTO gameobject_involvedrelation (id, quest)
SELECT 270, 310
WHERE EXISTS (SELECT 1 FROM gameobject_template WHERE entry = 270)
  AND EXISTS (SELECT 1 FROM gameobject WHERE id = 270);

INSERT IGNORE INTO gameobject_questrelation (id, quest)
SELECT 270, 311
WHERE EXISTS (SELECT 1 FROM gameobject_template WHERE entry = 270)
  AND EXISTS (SELECT 1 FROM gameobject WHERE id = 270);

-- Mark only confirmed obsolete Cataclysm quests unavailable.
-- QUEST_FLAGS_UNAVAILABLE = 0x4000. Bitwise OR preserves all other quest flags.
UPDATE quest_template
SET Flags = (Flags | 16384)
WHERE Id IN (236, 256, 308, 312, 325, 397, 403, 415)
  AND (Flags & 16384) = 0;

-- Verification.
SELECT id, quest
FROM gameobject_involvedrelation
WHERE id = 270 AND quest = 310;

SELECT id, quest
FROM gameobject_questrelation
WHERE id = 270 AND quest = 311;

SELECT Id, Title, Flags, (Flags & 16384) AS IsUnavailable
FROM quest_template
WHERE Id IN (236, 256, 312, 325, 397, 403, 415);

COMMIT;
