-- Pars-WoW / world1
-- Quest audit batch: IDs 1-500
-- Cataclysm 4.3.4 compatibility: quests 287 and 319 were removed in patch 4.0.3a.
-- Do not recreate their obsolete quest givers/objective spawns in the Cataclysm world.
-- This migration only hides these two obsolete quests; it does not delete quest data.

START TRANSACTION;

-- Preflight: inspect current values before applying.
SELECT Id, Title, Flags
FROM quest_template
WHERE Id IN (287, 319);

-- QUEST_FLAGS_UNAVAILABLE = 0x4000 (16384).
-- Bitwise OR preserves every other existing quest flag.
UPDATE quest_template
SET Flags = (Flags | 16384)
WHERE Id IN (287, 319)
  AND (Flags & 16384) = 0;

-- Verify the unavailable bit is now set.
SELECT Id, Title, Flags, (Flags & 16384) AS IsUnavailable
FROM quest_template
WHERE Id IN (287, 319);

COMMIT;
