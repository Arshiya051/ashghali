-- Pars-WoW / world1
-- Quest audit batch: IDs 1-500
-- Cataclysm 4.3.4 compatibility: IDs 1, 287 and 319 are not player-available quests.
-- ID 1 is an internal/test quest; IDs 287 and 319 were removed in the Cataclysm 4.0.3a redesign.
-- Do not invent quest givers, objective spawns or scripts for these obsolete records.
-- This migration only hides the obsolete quests; it does not delete quest data.

START TRANSACTION;

-- Preflight: inspect current values before applying.
SELECT Id, Title, Flags
FROM quest_template
WHERE Id IN (1, 287, 319);

-- QUEST_FLAGS_UNAVAILABLE = 0x4000 (16384).
-- Bitwise OR preserves every other existing quest flag.
UPDATE quest_template
SET Flags = (Flags | 16384)
WHERE Id IN (1, 287, 319)
  AND (Flags & 16384) = 0;

-- Verify the unavailable bit is now set.
SELECT Id, Title, Flags, (Flags & 16384) AS IsUnavailable
FROM quest_template
WHERE Id IN (1, 287, 319);

COMMIT;
