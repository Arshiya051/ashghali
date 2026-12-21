-- Pars-WoW / world1
-- Quest audit batch 1-500: repair Horde Children's Week quest 172 NPC wiring.
--
-- Findings:
-- * Quest 172 starts from Cataclysm Orphan Matron Battlewail (entry 51989).
-- * The Orcish Orphan (entry 14444) already has the correct turn-in relation for quest 172
--   and is summoned by the Orcish Orphan Whistle; it must not have a static world spawn.
-- * Cataclysm template 51989 has gossip menu 5848, but the only Children's Week event spawn
--   (guid 117132) still uses legacy entry 14451.
-- * SmartAI for the gossip option (cast spell 23125, Orcish Orphan Whistle) remains on 14451.
-- * Event 10 (Children's Week) has an end_time in 2020, so this recurring annual event is
--   expired in the current server date and its NPCs will not spawn until the end time is extended.
--
-- This migration reuses the existing event spawn and exact coordinates; no guessed spawn is added.

-- Preflight.
SELECT eventEntry, start_time, end_time, occurence, length, holiday, description
FROM game_event
WHERE eventEntry = 10;

SELECT guid, id, map, zone, area, phaseMask, position_x, position_y, position_z
FROM creature
WHERE guid = 117132;

SELECT entry, name, modelid1, npcflag, gossip_menu_id, AIName, faction_A, faction_H
FROM creature_template
WHERE entry IN (14451, 51989, 14444);

SELECT entryorguid, source_type, id, link, event_type, event_param1, event_param2,
       action_type, action_param1, target_type, comment
FROM smart_scripts
WHERE entryorguid IN (14451, 51989)
ORDER BY entryorguid, source_type, id, link;

-- Extend the recurring Children's Week event; retain its existing annual occurrence and duration.
UPDATE game_event
SET end_time = '2035-12-31 21:00:00'
WHERE eventEntry = 10
  AND description LIKE 'Children''s Week%';

-- Add the missing quest start relation to Cataclysm Orphan Matron Battlewail.
INSERT IGNORE INTO creature_questrelation (id, quest)
VALUES (51989, 172);

-- Copy the two verified SmartAI actions to the Cataclysm template; retain legacy rows.
INSERT IGNORE INTO smart_scripts
(
    entryorguid, source_type, id, link, event_type, event_phase_mask, event_chance, event_flags,
    event_param1, event_param2, event_param3, event_param4,
    action_type, action_param1, action_param2, action_param3, action_param4, action_param5, action_param6,
    target_type, target_param1, target_param2, target_param3,
    target_x, target_y, target_z, target_o, comment
)
SELECT
    51989, source_type, id, link, event_type, event_phase_mask, event_chance, event_flags,
    event_param1, event_param2, event_param3, event_param4,
    action_type, action_param1, action_param2, action_param3, action_param4, action_param5, action_param6,
    target_type, target_param1, target_param2, target_param3,
    target_x, target_y, target_z, target_o, comment
FROM smart_scripts
WHERE entryorguid = 14451
  AND source_type = 0;

-- Enable SmartAI on the Cataclysm Orphan Matron template.
UPDATE creature_template
SET AIName = 'SmartAI'
WHERE entry = 51989;

-- Reuse the existing Children's Week event spawn (guid 117132) and exact position.
UPDATE creature
SET id = 51989
WHERE guid = 117132
  AND id = 14451;

-- Verification.
SELECT eventEntry, start_time, end_time, occurence, length, holiday, description
FROM game_event
WHERE eventEntry = 10;

SELECT id, quest
FROM creature_questrelation
WHERE id = 51989 AND quest = 172;

SELECT id, quest
FROM creature_involvedrelation
WHERE id = 14444 AND quest = 172;

SELECT guid, id, map, zone, area, phaseMask, position_x, position_y, position_z
FROM creature
WHERE guid = 117132;

SELECT entry, source_type, id, link, event_type, event_param1, event_param2,
       action_type, action_param1, target_type, comment
FROM smart_scripts
WHERE entryorguid = 51989
ORDER BY source_type, id, link;
