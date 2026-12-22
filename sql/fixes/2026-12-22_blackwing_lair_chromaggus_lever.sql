-- Chromaggus lever script cleanup for this 4.3.4 core.
-- The old DB script referenced hard-coded gameobject GUID 48738, which is an
-- unrelated object in this database, and included unsupported command 25.
-- The C++ go_chromaggus_lever script now resolves side door 179116 by entry,
-- opens it, and moves Chromaggus to the center using current instance GUIDs.
DELETE FROM gameobject_template_scripts
WHERE id = 179148;

UPDATE gameobject_template
SET ScriptName = 'go_chromaggus_lever'
WHERE entry = 179148;

-- Verification: no stale DB script rows remain; C++ handles the lever.
SELECT id, delay, command, datalong, datalong2, buddy_entry, search_radius, comments
FROM gameobject_template_scripts
WHERE id = 179148
ORDER BY delay;

SELECT entry, name, ScriptName
FROM gameobject_template
WHERE entry = 179148;
