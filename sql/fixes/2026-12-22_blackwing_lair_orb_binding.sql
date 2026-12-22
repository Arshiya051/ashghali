-- Blackwing Lair: bind the Orb of Domination to its interaction script.
-- The spell target row for Destroy Egg (19873 -> GO 177807) already exists.
INSERT IGNORE INTO spell_script_names (spell_id, ScriptName)
VALUES
    (19832, 'spell_razorgore_possess'),
    (19873, 'spell_razorgore_destroy_egg');

UPDATE gameobject_template
SET ScriptName = 'go_orb_of_domination'
WHERE entry = 177808;

-- Verification: expect exactly one orb template binding and the Destroy Egg script.
SELECT entry, name, ScriptName
FROM gameobject_template
WHERE entry IN (177807, 177808);

SELECT spell_id, ScriptName
FROM spell_script_names
WHERE spell_id IN (19832, 19873)
  AND ScriptName IN ('spell_razorgore_possess', 'spell_razorgore_destroy_egg')
ORDER BY spell_id;

-- Verification: the supplied snapshot currently has no Black Dragon Egg
-- spawns on map 469; the canonical encounter requires 30 eggs.
SELECT id, COUNT(*) AS spawn_count
FROM gameobject
WHERE map = 469 AND id IN (177807, 177808)
GROUP BY id;

-- Canonical Razorgore encounter requires 30 Black Dragon Eggs.
SELECT COUNT(*) AS egg_spawns,
       CASE WHEN COUNT(*) = 30 THEN 'OK' ELSE 'MISSING_EGG_SPAWNS' END AS validation
FROM gameobject
WHERE map = 469 AND id = 177807;

-- Verify the canonical BWL door templates and whether spawn rows are present.
SELECT entry, name, type, ScriptName
FROM gameobject_template
WHERE entry IN (176965, 179115, 179116, 179117, 179364, 179365, 176966)
ORDER BY entry;

SELECT id AS gameobject_entry, COUNT(*) AS map_469_spawns
FROM gameobject
WHERE map = 469
  AND id IN (177807, 176965, 179115, 179116, 179117, 179364, 179365, 176966)
GROUP BY id
ORDER BY id;
