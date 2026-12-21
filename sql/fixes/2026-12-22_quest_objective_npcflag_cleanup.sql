-- Pars-WoW / world1
-- Quest audit batch 1-500: remove incorrect questgiver/gossip flags from kill objectives.
--
-- Findings:
-- * The Stranglethorn Tiger/Panther/Raptor mastery quests are started/turned in at the
--   Nesingwary quest givers (Ajeck Rouack 717, Sir S. J. Erlgadin 718, Hemet Nesingwary Jr. 715).
--   Their kill objectives must not also appear as quest givers.
-- * Quest 182 (The Troll Menace) is given and turned in to Grelin Whitebeard (786);
--   Frostmane Troll Whelps (706) are hostile/neutral kill objectives, not quest givers.
-- * Quest 218 (Ice and Fire) is given by Grelin Whitebeard (786). Grik'nir the Cold (808)
--   and Wayward Fire Elemental (37112) are objective mobs, not quest givers.
-- * Entry 37514 is not the 4.3.4 objective creature (quest 218 is corrected to entry 946
--   by the companion migration); its stale quest relation is removed.
--
-- Preserve all models, factions, spawns, movement and loot. Only invalid creature_questrelation
-- rows and NPCFlag values are changed.

START TRANSACTION;

-- Preflight: confirm real quest givers and the affected objective templates.
SELECT Id, Title, RequiredNpcOrGo1, RequiredNpcOrGoCount1,
       RequiredNpcOrGo2, RequiredNpcOrGoCount2,
       RequiredNpcOrGo3, RequiredNpcOrGoCount3
FROM quest_template
WHERE Id IN (182, 186, 187, 191, 192, 195, 196, 218);

SELECT entry, name, modelid1, modelid2, faction_A, faction_H, npcflag, gossip_menu_id
FROM creature_template
WHERE entry IN (706, 682, 684, 686, 687, 736, 808, 1085, 37112, 37514, 786, 715, 717, 718);

SELECT id, quest
FROM creature_questrelation
WHERE (id, quest) IN (
    (682, 186),
    (684, 192),
    (686, 195),
    (687, 196),
    (736, 191),
    (808, 218),
    (1085, 187),
    (37112, 218),
    (37514, 218)
);

-- Remove erroneous quest-start links from objective mobs.
DELETE FROM creature_questrelation
WHERE (id, quest) IN (
    (682, 186),
    (684, 192),
    (686, 195),
    (687, 196),
    (736, 191),
    (808, 218),
    (1085, 187),
    (37112, 218),
    (37514, 218)
);

-- These are objective mobs, not service NPCs. Remove Questgiver/Gossip flags.
UPDATE creature_template
SET npcflag = 0
WHERE entry IN (706, 682, 684, 686, 687, 736, 808, 1085, 37112, 37514);

-- Verification: real NPC givers remain linked and objective mobs no longer offer quests.
SELECT id, quest
FROM creature_questrelation
WHERE quest IN (182, 186, 187, 191, 192, 195, 196, 218)
ORDER BY quest, id;

SELECT entry, name, modelid1, modelid2, faction_A, faction_H, npcflag
FROM creature_template
WHERE entry IN (706, 682, 684, 686, 687, 736, 808, 1085, 37112, 37514);

COMMIT;
