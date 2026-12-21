/*
  Pars-WoW / world1
  Quest audit batch: Quest IDs 1..500
  Repair: Quest 287 - Frostmane Hold
  Defect: creature_template.entry=1123 exists, but creature has zero spawns.
  The quest requires 5 Frostmane Headhunters (entry 1123).
  Quest giver/ender relations and quest POI/points already exist.

  Coordinates are historical Frostmane Hold spawn positions from the
  StoneTavern NPC 1123 reference. They were cross-checked against the
  current 4.3.4 world1 creature spawns in map 0 / zone 1 / area 135.
  Only five cave positions are added. This migration is idempotent.
*/

-- Spawn 1
INSERT INTO creature
(id, map, zone, area, spawnMask, phaseMask, modelid, equipment_id,
 position_x, position_y, position_z, orientation, spawntimesecs, spawndist,
 currentwaypoint, curhealth, curmana, MovementType, npcflag, unit_flags, dynamicflags)
SELECT 1123, 0, 1, 135, 1, 1, 0, 0,
       -5567.64, 521.86, 381.42, 0, 90, 0,
       0, 1, 0, 0, 0, 0, 0
FROM creature_template ct
WHERE ct.entry = 1123
  AND NOT EXISTS (
      SELECT 1 FROM creature c
      WHERE c.id = 1123 AND c.map = 0
        AND ABS(c.position_x - (-5567.64)) < 1.5
        AND ABS(c.position_y - 521.86) < 1.5
  );

-- Spawn 2
INSERT INTO creature
(id, map, zone, area, spawnMask, phaseMask, modelid, equipment_id,
 position_x, position_y, position_z, orientation, spawntimesecs, spawndist,
 currentwaypoint, curhealth, curmana, MovementType, npcflag, unit_flags, dynamicflags)
SELECT 1123, 0, 1, 135, 1, 1, 0, 0,
       -5549.00, 551.00, 393.00, 0, 90, 0,
       0, 1, 0, 0, 0, 0, 0
FROM creature_template ct
WHERE ct.entry = 1123
  AND NOT EXISTS (
      SELECT 1 FROM creature c
      WHERE c.id = 1123 AND c.map = 0
        AND ABS(c.position_x - (-5549.00)) < 1.5
        AND ABS(c.position_y - 551.00) < 1.5
  );

-- Spawn 3
INSERT INTO creature
(id, map, zone, area, spawnMask, phaseMask, modelid, equipment_id,
 position_x, position_y, position_z, orientation, spawntimesecs, spawndist,
 currentwaypoint, curhealth, curmana, MovementType, npcflag, unit_flags, dynamicflags)
SELECT 1123, 0, 1, 135, 1, 1, 0, 0,
       -5547.00, 605.00, 396.00, 0, 90, 0,
       0, 1, 0, 0, 0, 0, 0
FROM creature_template ct
WHERE ct.entry = 1123
  AND NOT EXISTS (
      SELECT 1 FROM creature c
      WHERE c.id = 1123 AND c.map = 0
        AND ABS(c.position_x - (-5547.00)) < 1.5
        AND ABS(c.position_y - 605.00) < 1.5
  );

-- Spawn 4
INSERT INTO creature
(id, map, zone, area, spawnMask, phaseMask, modelid, equipment_id,
 position_x, position_y, position_z, orientation, spawntimesecs, spawndist,
 currentwaypoint, curhealth, curmana, MovementType, npcflag, unit_flags, dynamicflags)
SELECT 1123, 0, 1, 135, 1, 1, 0, 0,
       -5591.00, 519.00, 383.00, 0, 90, 0,
       0, 1, 0, 0, 0, 0, 0
FROM creature_template ct
WHERE ct.entry = 1123
  AND NOT EXISTS (
      SELECT 1 FROM creature c
      WHERE c.id = 1123 AND c.map = 0
        AND ABS(c.position_x - (-5591.00)) < 1.5
        AND ABS(c.position_y - 519.00) < 1.5
  );

-- Spawn 5
INSERT INTO creature
(id, map, zone, area, spawnMask, phaseMask, modelid, equipment_id,
 position_x, position_y, position_z, orientation, spawntimesecs, spawndist,
 currentwaypoint, curhealth, curmana, MovementType, npcflag, unit_flags, dynamicflags)
SELECT 1123, 0, 1, 135, 1, 1, 0, 0,
       -5524.00, 714.00, 392.00, 0, 90, 0,
       0, 1, 0, 0, 0, 0, 0
FROM creature_template ct
WHERE ct.entry = 1123
  AND NOT EXISTS (
      SELECT 1 FROM creature c
      WHERE c.id = 1123 AND c.map = 0
        AND ABS(c.position_x - (-5524.00)) < 1.5
        AND ABS(c.position_y - 714.00) < 1.5
  );

-- Quest 46: Bounty on Murlocs
-- Required item 780 (Torn Murloc Fin), count 8.
-- Both source creatures exist and are spawned in Elwynn:
-- entry 46 = Murloc Forager (78 spawns), entry 732 = Murloc Lurker (53 spawns).
-- Existing quest-item chances were -45 and -44. Raise only these two
-- quest-specific loot rows to 75% as requested; do not alter other item sources.
UPDATE creature_loot_template
SET ChanceOrQuestChance = -75
WHERE (entry = 46 AND item = 780)
   OR (entry = 732 AND item = 780);

-- Verification: this should return at least five rows for entry 1123.
SELECT c.guid, c.id, c.map, c.zone, c.area,
       c.position_x, c.position_y, c.position_z, c.spawntimesecs
FROM creature c
WHERE c.id = 1123 AND c.map = 0 AND c.zone = 1 AND c.area = 135
ORDER BY c.guid;

-- Verify the two targeted quest-item drop rates (both should be -75).
SELECT entry, item, ChanceOrQuestChance
FROM creature_loot_template
WHERE item = 780 AND entry IN (46, 732)
ORDER BY entry;

-- Rollback for the targeted loot tuning:
-- UPDATE creature_loot_template SET ChanceOrQuestChance = -45 WHERE entry = 46 AND item = 780;
-- UPDATE creature_loot_template SET ChanceOrQuestChance = -44 WHERE entry = 732 AND item = 780;
--
-- Rollback (only the five exact positions introduced by this migration):
-- DELETE FROM creature
-- WHERE id = 1123 AND map = 0 AND zone = 1 AND area = 135
--   AND (
--     (ABS(position_x - (-5567.64)) < 0.01 AND ABS(position_y - 521.86) < 0.01) OR
--     (ABS(position_x - (-5549.00)) < 0.01 AND ABS(position_y - 551.00) < 0.01) OR
--     (ABS(position_x - (-5547.00)) < 0.01 AND ABS(position_y - 605.00) < 0.01) OR
--     (ABS(position_x - (-5591.00)) < 0.01 AND ABS(position_y - 519.00) < 0.01) OR
--     (ABS(position_x - (-5524.00)) < 0.01 AND ABS(position_y - 714.00) < 0.01)
--   );
