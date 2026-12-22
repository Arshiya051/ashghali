-- Blackwing Lair: bind the Orb of Domination to its interaction script.
-- The spell target row for Destroy Egg (19873 -> GO 177807) already exists.
UPDATE gameobject_template
SET ScriptName = 'go_orb_of_domination'
WHERE entry = 177808;

-- Verification: expect exactly one orb template binding.
SELECT entry, name, ScriptName
FROM gameobject_template
WHERE entry IN (177807, 177808);

-- Verification: the supplied snapshot currently has no Black Dragon Egg
-- spawns on map 469; the canonical encounter requires 30 eggs.
SELECT id, COUNT(*) AS spawn_count
FROM gameobject
WHERE map = 469 AND id IN (177807, 177808)
GROUP BY id;
