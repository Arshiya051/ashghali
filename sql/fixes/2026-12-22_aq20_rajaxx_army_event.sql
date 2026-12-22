-- AQ20: enable the scripted Lieutenant General Andorov event controller.
-- The C++ AI replaces the old SmartAI spell-only setup and preserves its
-- verified combat spells (Aura of Command, Strike and Bash).
UPDATE creature_template
SET AIName = '',
    ScriptName = 'npc_general_andorov'
WHERE entry = 15471;

-- Verification
SELECT entry, name, AIName, ScriptName
FROM creature_template
WHERE entry = 15471;

-- Expected:
-- entry = 15471
-- AIName = ''
-- ScriptName = 'npc_general_andorov'
