-- Keystone Pilot reward cache
-- Target database: world1
-- Creates the temporary chest template used by the core. Its loot is generated
-- from the final configured Heroic boss creature loot table at runtime.
-- Safe to re-run.

DELETE FROM gameobject_template WHERE entry = 900002;

DROP TEMPORARY TABLE IF EXISTS tmp_keystone_reward_cache;
CREATE TEMPORARY TABLE tmp_keystone_reward_cache LIKE gameobject_template;

-- Clone an existing chest template so all Cataclysm-specific columns and
-- client-facing chest fields remain valid for this core/database revision.
INSERT INTO tmp_keystone_reward_cache
SELECT * FROM gameobject_template
WHERE type = 3
ORDER BY entry
LIMIT 1;

UPDATE tmp_keystone_reward_cache
SET entry = 900002,
    name = 'Keystone Reward Cache',
    data1 = 0,
    AIName = '',
    ScriptName = '';

INSERT INTO gameobject_template
SELECT * FROM tmp_keystone_reward_cache;

DROP TEMPORARY TABLE IF EXISTS tmp_keystone_reward_cache;

-- Verify exactly one usable chest template exists.
SELECT entry, type, displayId, name, data1
FROM gameobject_template
WHERE entry = 900002;
