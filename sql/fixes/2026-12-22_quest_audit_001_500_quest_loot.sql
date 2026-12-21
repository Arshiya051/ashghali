-- Pars-WoW / world1
-- Quest audit batch: IDs 1-500
-- Raise low quest-item drop chances to 75% for the explicit creature/item pairs below.
-- In this core, negative ChanceOrQuestChance values denote quest-item drop chances.
-- Preserve the negative sign so the core continues to treat these as quest drops.
-- Two unrelated Young Night Web Spider drops are removed: these Kobold quest items
-- belong to Elwynn Forest Kobolds, not spiders in Tirisfal Glades.

START TRANSACTION;

-- Preflight: current quest-item drop rates for the affected rows.
SELECT entry, item, ChanceOrQuestChance, groupid
FROM creature_loot_template
WHERE (entry, item) IN (
    (46, 780),
    (46, 735),
    (285, 1256),
    (327, 772),
    (327, 773),
    (327, 981),
    (473, 1019),
    (474, 1019),
    (475, 772),
    (475, 773),
    (476, 772),
    (476, 773),
    (515, 735),
    (583, 1019),
    (732, 780),
    (735, 735),
    (735, 1256),
    (880, 1019),
    (881, 1019),
    (1128, 6952),
    (1995, 3411),
    (1996, 3411),
    (1998, 3412),
    (1999, 3412),
    (2000, 3412),
    (2033, 3409),
    (2042, 3409),
    (2043, 3409),
    (6846, 1019),
    (6866, 1019),
    (6927, 1019),
    (14430, 3409),
    (1397, 2676),
    (116, 1019),
    (40, 772),
    (40, 773),
    (30847, 43314),
    (30873, 43314),
    (1125, 60496),
    (113, 60401),
    (1271, 2667),
    (13159, 1019),
    (14123, 8623),
    (330, 60401),
    (41216, 2676),
    (524, 60401)
    ,(1504, 772)
    ,(1504, 773)
)
ORDER BY item, entry;

-- Set low negative quest-item drop chances to 75%.
UPDATE creature_loot_template
SET ChanceOrQuestChance = -75
WHERE (entry, item) IN (
    (46, 780),
    (46, 735),
    (285, 1256),
    (327, 772),
    (327, 773),
    (327, 981),
    (473, 1019),
    (474, 1019),
    (475, 772),
    (475, 773),
    (476, 772),
    (476, 773),
    (515, 735),
    (583, 1019),
    (732, 780),
    (735, 735),
    (735, 1256),
    (880, 1019),
    (881, 1019),
    (1128, 6952),
    (1995, 3411),
    (1996, 3411),
    (1998, 3412),
    (1999, 3412),
    (2000, 3412),
    (2033, 3409),
    (2042, 3409),
    (2043, 3409),
    (6846, 1019),
    (6866, 1019),
    (6927, 1019),
    (14430, 3409),
    (1397, 2676),
    (116, 1019),
    (40, 772),
    (40, 773),
    (30847, 43314),
    (30873, 43314),
    (1125, 60496),
    (113, 60401),
    (1271, 2667),
    (13159, 1019),
    (14123, 8623),
    (330, 60401),
    (41216, 2676),
    (524, 60401)
)
AND ChanceOrQuestChance < 0
AND ABS(ChanceOrQuestChance) < 70;

-- Remove invalid drops of Kobold quest items from Young Night Web Spiders.
DELETE FROM creature_loot_template
WHERE (entry, item) IN ((1504, 772), (1504, 773))
  AND groupid = 0
  AND ChanceOrQuestChance < 0;

-- Verify the intended drops are now at least 75% and invalid sources are gone.
SELECT entry, item, ChanceOrQuestChance, groupid
FROM creature_loot_template
WHERE (entry, item) IN (
    (46, 780),
    (46, 735),
    (285, 1256),
    (327, 772),
    (327, 773),
    (327, 981),
    (473, 1019),
    (474, 1019),
    (475, 772),
    (475, 773),
    (476, 772),
    (476, 773),
    (515, 735),
    (583, 1019),
    (732, 780),
    (735, 735),
    (735, 1256),
    (880, 1019),
    (881, 1019),
    (1128, 6952),
    (1995, 3411),
    (1996, 3411),
    (1998, 3412),
    (1999, 3412),
    (2000, 3412),
    (2033, 3409),
    (2042, 3409),
    (2043, 3409),
    (6846, 1019),
    (6866, 1019),
    (6927, 1019),
    (14430, 3409),
    (1397, 2676),
    (116, 1019),
    (40, 772),
    (40, 773),
    (30847, 43314),
    (30873, 43314),
    (1125, 60496),
    (113, 60401),
    (1271, 2667),
    (13159, 1019),
    (14123, 8623),
    (330, 60401),
    (41216, 2676),
    (524, 60401)
)
ORDER BY item, entry;

SELECT entry, item, ChanceOrQuestChance
FROM creature_loot_template
WHERE (entry, item) IN ((1504, 772), (1504, 773));

COMMIT;
