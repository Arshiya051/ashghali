-- Pars-WoW / world1
-- Quest audit batch 1-500: repair Children's Week quest 171 NPC wiring.
--
-- Findings:
-- * Quest 171 starts from the summoned Human Orphan (entry 14305).
-- * Human Orphan template exists, is friendly, has questgiver/gossip flags and is summoned
--   by the Human Orphan Whistle; it must not have a static world spawn.
-- * Quest 171 already has its correct turn-in relation to Cataclysm Orphan Matron Nightingale
--   (entry 51988), but the only Children's Week event spawn (guid 63806) still uses legacy
--   entry 14450.
-- * Entry 51988 has the Cataclysm gossip menu 5849, but its AIName and SmartAI rows were
--   left on legacy entry 14450. The gossip option casts spell 23124 (Human Orphan Whistle).
--
-- This migration reuses the existing event spawn and coordinates; it does not invent a spawn.

-- Preflight: expected existing event spawn and current template/script wiring.
SELECT guid, id, map, zone, area, phaseMask, position_x, position_y, position_z
FROM creature
WHERE guid = 63806;

SELECT entry, name, modelid1, npcflag, gossip_menu_id, AIName, faction_A, faction_H
FROM creature_template
WHERE entry IN (14305, 14450, 51988);

SELECT entryorguid, source_type, id, link, event_type, event_param1, event_param2,
       action_type, action_param1, target_type, comment
FROM smart_scripts
WHERE entryorguid IN (14450, 51988)
ORDER BY entryorguid, source_type, id, link;

-- Add the missing start relation to the summoned Human Orphan.
INSERT IGNORE INTO creature_questrelation (id, quest)
VALUES (14305, 171);

-- Copy the two existing, verified Orphan Matron SmartAI actions to the Cataclysm template.
-- Preserve the original legacy rows for rollback/reference.
INSERT IGNORE INTO smart_scripts
(
    entryorguid, source_type, id, link, event_type, event_phase_mask, event_chance, event_flags,
    event_param1, event_param2, event_param3, event_param4,
    action_type, action_param1, action_param2, action_param3, action_param4, action_param5, action_param6,
    target_type, target_param1, target_param2, target_param3,
    target_x, target_y, target_z, target_o, comment
)
SELECT
    51988, source_type, id, link, event_type, event_phase_mask, event_chance, event_flags,
    event_param1, event_param2, event_param3, event_param4,
    action_type, action_param1, action_param2, action_param3, action_param4, action_param5, action_param6,
    target_type, target_param1, target_param2, target_param3,
    target_x, target_y, target_z, target_o, comment
FROM smart_scripts
WHERE entryorguid = 14450
  AND source_type = 0;

-- Enable SmartAI on the Cataclysm Orphan Matron template.
UPDATE creature_template
SET AIName = 'SmartAI'
WHERE entry = 51988;

-- Reuse the existing Children's Week event spawn (guid 63806) and exact position.
-- It now instantiates the Cataclysm template that owns quest 171's end relation.
UPDATE creature
SET id = 51988
WHERE guid = 63806
  AND id = 14450;

-- Verification.
SELECT id, quest
FROM creature_questrelation
WHERE id = 14305 AND quest = 171;

SELECT id, quest
FROM creature_involvedrelation
WHERE id = 51988 AND quest = 171;

SELECT guid, id, map, zone, area, phaseMask, position_x, position_y, position_z
FROM creature
WHERE guid = 63806;

SELECT entry, source_type, id, link, event_type, event_param1, event_param2,
       action_type, action_param1, target_type, comment
FROM smart_scripts
WHERE entryorguid = 51988
ORDER BY source_type, id, link;
