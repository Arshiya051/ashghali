-- Pars-WoW Keystone hard cap: +25.
-- Target: characters1 | MySQL 5.7.40 | Safe to re-run.
-- All 11 enabled reward dungeons accept levels +2 through +25.
-- The C++ catalogue also rejects levels above 25.

USE characters1;

UPDATE keystone_dungeon_config
SET max_keystone_level = 25
WHERE map_id IN (33,36,568,643,644,645,657,670,725,755,939);

-- Verify every supported reward dungeon is capped at exactly +25.
SELECT map_id, enabled, min_keystone_level, max_keystone_level
FROM keystone_dungeon_config
WHERE map_id IN (33,36,568,643,644,645,657,670,725,755,939)
ORDER BY FIELD(map_id,33,36,568,643,644,645,657,670,725,755,939);

-- This must return zero rows: no supported reward dungeon may exceed +25.
SELECT map_id, max_keystone_level
FROM keystone_dungeon_config
WHERE map_id IN (33,36,568,643,644,645,657,670,725,755,939)
  AND max_keystone_level > 25;
