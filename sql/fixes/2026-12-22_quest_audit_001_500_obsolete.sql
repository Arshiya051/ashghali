-- Pars-WoW / world1
-- Quest audit batch: IDs 1-500
-- Cataclysm 4.3.4 compatibility:
--   ID 1 is an internal/test quest.
--   IDs 73,108 are <TXT> placeholders; 137 is <NYI>; 241 is <TEST>.
--   IDs 242,259,260,316,326,327,352,390,406,462,490,497 are <UNUSED> placeholders.
--   IDs 287 (Frostmane Hold) and 319 (A Favor for Evershine) were removed in 4.0.3a.
-- This migration only hides non-player/obsolete records; it does not delete quest data.

START TRANSACTION;

-- Preflight: inspect current values before applying.
SELECT Id, Title, Flags
FROM quest_template
WHERE Id IN (1, 73, 108, 137, 241, 242, 259, 260, 287, 316, 319, 326, 327, 352, 390, 406, 462, 490, 497);

-- QUEST_FLAGS_UNAVAILABLE = 0x4000 (16384).
-- Bitwise OR preserves every other existing quest flag.
UPDATE quest_template
SET Flags = (Flags | 16384)
WHERE Id IN (1, 73, 108, 137, 241, 242, 259, 260, 287, 316, 319, 326, 327, 352, 390, 406, 462, 490, 497)
  AND (Flags & 16384) = 0;

-- Verify the unavailable bit is now set.
SELECT Id, Title, Flags, (Flags & 16384) AS IsUnavailable
FROM quest_template
WHERE Id IN (1, 73, 108, 137, 241, 242, 259, 260, 287, 316, 319, 326, 327, 352, 390, 406, 462, 490, 497);

COMMIT;
