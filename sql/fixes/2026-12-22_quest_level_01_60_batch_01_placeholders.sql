-- Pars-WoW / world1
-- Quest audit batch 1 (level 1-60 inventory, first 500 pending entries)
-- Explicit placeholder, unused, deprecated, NYI, test, or copied test records.
-- Preserve every existing quest flag; only add QUEST_FLAGS_UNAVAILABLE (0x4000).
-- Review basis: quest titles in the 4.3.4 source dump and batch-1 inventory.
-- This migration does not alter live data until manually applied.

UPDATE quest_template
SET Flags = Flags | 16384
WHERE Id IN (796, 797, 798, 799, 800, 801, 802, 803, 839, 904, 2058, 2059, 3111, 5053, 6201, 6202, 7384, 8448, 8449, 8450, 8451, 8452, 8453, 8454, 8459, 11425, 11987, 14450, 25457, 8337, 774, 11578, 11579, 810, 5101, 8274, 12001, 814)
  AND (Flags & 16384) = 0;

-- Verification: this query should return every ID above with unavailable bit set.
SELECT Id, Level, Flags, Title
FROM quest_template
WHERE Id IN (796, 797, 798, 799, 800, 801, 802, 803, 839, 904, 2058, 2059, 3111, 5053, 6201, 6202, 7384, 8448, 8449, 8450, 8451, 8452, 8453, 8454, 8459, 11425, 11987, 14450, 25457, 8337, 774, 11578, 11579, 810, 5101, 8274, 12001, 814)
ORDER BY Level, Id;
