-- Pars-WoW / world1
-- Quest audit batch 1 (first 500 pending entries in level 1-60 inventory)
-- Only add QUEST_FLAGS_UNAVAILABLE (0x4000); preserve all existing flag bits.
-- Explicit placeholder/test records plus quests documented as unavailable in Cataclysm.
--
-- External Cataclysm references:
-- https://www.wowhead.com/quest=9065/the-pattymac-special
-- https://www.wowhead.com/quest=24464/track-beasts
-- https://www.wowhead.com/quest=24465/mark-of-the-wild
-- https://www.wowhead.com/quest=24466/battle-shout
-- https://www.wowhead.com/quest=24481/rockbiter-weapon
-- https://www.wowhead.com/quest=24482/power-word-fortitude
-- https://www.wowhead.com/quest=14426/the-second-quest
--
-- Do not apply to a live DB until reviewed and backed up.

UPDATE quest_template
SET Flags = Flags | 16384
WHERE Id IN (796, 797, 798, 799, 800, 801, 802, 803, 839, 904, 2058, 2059, 3111, 5053, 6201, 6202, 7384, 8448, 8449, 8450, 8451, 8452, 8453, 8454, 8459, 11425, 11987, 14450, 25457, 8337, 774, 11578, 11579, 810, 5101, 8274, 12001, 814, 9065, 14426, 14427, 14451, 24464, 24465, 24466, 24481, 24482)
  AND (Flags & 16384) = 0;

-- Verification: all listed rows should have bit 0x4000 set.
SELECT Id, Level, Flags, Title
FROM quest_template
WHERE Id IN (796, 797, 798, 799, 800, 801, 802, 803, 839, 904, 2058, 2059, 3111, 5053, 6201, 6202, 7384, 8448, 8449, 8450, 8451, 8452, 8453, 8454, 8459, 11425, 11987, 14450, 25457, 8337, 774, 11578, 11579, 810, 5101, 8274, 12001, 814, 9065, 14426, 14427, 14451, 24464, 24465, 24466, 24481, 24482)
ORDER BY Level, Id;
