-- Pars-WoW / world1
-- Cataclysm 4.3.4 quest audit: obsolete Dun Morogh chain records.
--
-- Quests 317 (Stocking Jetsteam), 318 (Evershine), and 320 (Return to Bellowfiz)
-- belong to the old Stocking Jetsteam chain. Cataclysm-era references identify
-- these steps as removed; quest 319 (A Favor for Evershine) is already marked
-- unavailable by the existing quest-audit migration.
--
-- References reviewed:
-- https://www.wowhead.com/cata/quest=317/stocking-jetsteam
-- https://www.wowhead.com/cata/quest=318/evershine
-- https://www.wowhead.com/cata/quest=320/return-to-bellowfiz
--
-- Preserve quest rows and all unrelated flags/relations. Only set
-- QUEST_FLAGS_UNAVAILABLE (0x4000), making this migration safe to re-run.

START TRANSACTION;

-- Preflight: confirm the three legacy chain records and their current flags.
SELECT Id, Level, MinLevel, Title, Flags, PrevQuestId, NextQuestId, NextQuestIdChain
FROM quest_template
WHERE Id IN (317, 318, 320)
ORDER BY Id;

-- Hide the removed Cataclysm-era chain steps.
UPDATE quest_template
SET Flags = (Flags | 16384)
WHERE Id IN (317, 318, 320)
  AND (Flags & 16384) = 0;

-- Verification: IsUnavailable must equal 16384 for all three records.
SELECT Id, Title, Flags, (Flags & 16384) AS IsUnavailable
FROM quest_template
WHERE Id IN (317, 318, 320)
ORDER BY Id;

COMMIT;
