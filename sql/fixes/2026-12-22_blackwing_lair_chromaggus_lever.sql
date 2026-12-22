-- Chromaggus lever script cleanup for this 4.3.4 core.
-- SCRIPT_COMMAND 25 is not defined in ObjectMgr.h for this source version.
-- The lever still opens the side door and moves Chromaggus using supported
-- commands 11 and 3; Chromaggus AI does not consume the removed data flag.
DELETE FROM gameobject_template_scripts
WHERE id = 179148 AND command = 25;

-- Verification: only supported command IDs should remain for the lever.
SELECT id, delay, command, datalong, datalong2, buddy_entry, search_radius, comments
FROM gameobject_template_scripts
WHERE id = 179148
ORDER BY delay;
