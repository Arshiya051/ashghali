/*
  Pars-WoW / world1
  Quest audit batch 001: Quest IDs 1-500
  Generated: 2026-12-22

  Scope:
    - Remove objective creatures incorrectly registered as quest starters.
    - Remove the obsolete Mastok Wrilehiss turn-in mapping for Cataclysm quest 25.
    - Restore/ensure the documented quest giver and turn-in mappings.
    - Clear NPC service flags from hostile objective creatures that were incorrectly
      configured as gossip/quest-giver NPCs.

  Reviewed against:
    sql/w1/obj_quest_template.sql
    sql/w1/obj_creature_questrelation.sql
    sql/w1/obj_creature_involvedrelation.sql
    sql/w1/obj_creature_template.sql
    sql/w1/obj_creature.sql
    sql/w1/obj_quest_poi.sql
    sql/w1/obj_quest_poi_points.sql

  MySQL 5.7 compatible; statements are idempotent.
*/

START TRANSACTION;

/* Quest 186: Tiger Stalking
   682 = Stranglethorn Tiger is an objective, not the quest giver.
   717 = Ajeck Rouack is the valid giver and turn-in NPC. */
DELETE FROM creature_questrelation
WHERE id = 682 AND quest = 186;

/* Quest 187: Tiger Prowess
   1085 = Elder Stranglethorn Tiger is an objective, not the quest giver. */
DELETE FROM creature_questrelation
WHERE id = 1085 AND quest = 187;

/* Quest 191: Panther Stalking
   736 = Panther is an objective, not the quest giver. */
DELETE FROM creature_questrelation
WHERE id = 736 AND quest = 191;

/* Quest 192: Panther Prowess
   684 = Shadowmaw Panther is an objective, not the quest giver. */
DELETE FROM creature_questrelation
WHERE id = 684 AND quest = 192;

/* Quest 195: Raptor Stalking
   686 = Lashtail Raptor is an objective, not the quest giver. */
DELETE FROM creature_questrelation
WHERE id = 686 AND quest = 195;

/* Quest 196: Raptor Prowess
   687 = Jungle Stalker is an objective, not the quest giver. */
DELETE FROM creature_questrelation
WHERE id = 687 AND quest = 196;

/* Quest 218: Ice and Fire
   808, 37112 and 37514 are objective/credit creatures.
   786 = Grelin Whitebeard is the valid quest giver and turn-in NPC. */
DELETE FROM creature_questrelation
WHERE (id = 808 AND quest = 218)
   OR (id = 37112 AND quest = 218)
   OR (id = 37514 AND quest = 218);

/* Quest 25: Simmer Down Now (Cataclysm version)
   12737 = Mastok Wrilehiss belongs to the old quest version.
   34559 = Captain Tarkan is the Cataclysm giver and turn-in NPC. */
DELETE FROM creature_involvedrelation
WHERE id = 12737 AND quest = 25;

/* Ensure the verified Cataclysm quest giver mappings exist. */
INSERT IGNORE INTO creature_questrelation (id, quest) VALUES
(34559, 25),
(717, 186),
(717, 187),
(718, 191),
(718, 192),
(715, 195),
(715, 196),
(786, 218);

/* Ensure the verified turn-in mappings exist. */
INSERT IGNORE INTO creature_involvedrelation (id, quest) VALUES
(34559, 25),
(717, 186),
(717, 187),
(718, 191),
(718, 192),
(715, 195),
(715, 196),
(786, 218);

/* These are hostile kill objectives, not interactive quest NPCs.
   Remove incorrect gossip/quest-giver NPC flags (current values are 2 or 3).
   Keep this narrowly scoped to the verified objective creature entries. */
UPDATE creature_template
SET npcflag = 0
WHERE entry IN (706, 682, 1085, 736, 684, 686, 687, 808, 37112, 37514)
  AND npcflag IN (2, 3);

COMMIT;

/* -------------------------------------------------------------------------
   Verification queries
   Expected:
     - No objective-creature starter rows for the affected quest IDs.
     - Captain Tarkan (34559) is the only turn-in mapping for quest 25.
     - Correct quest giver and turn-in mappings are present.
     - NPC flags are zero for the ten hostile objective templates.
   ------------------------------------------------------------------------- */

SELECT id, quest
FROM creature_questrelation
WHERE (id, quest) IN (
  (682, 186), (1085, 187), (736, 191), (684, 192),
  (686, 195), (687, 196), (808, 218), (37112, 218), (37514, 218)
);

SELECT id, quest
FROM creature_involvedrelation
WHERE quest = 25;

SELECT id, quest
FROM creature_questrelation
WHERE (id, quest) IN (
  (34559, 25), (717, 186), (717, 187), (718, 191),
  (718, 192), (715, 195), (715, 196), (786, 218)
);

SELECT id, quest
FROM creature_involvedrelation
WHERE (id, quest) IN (
  (34559, 25), (717, 186), (717, 187), (718, 191),
  (718, 192), (715, 195), (715, 196), (786, 218)
);

SELECT entry, name, npcflag, modelid1
FROM creature_template
WHERE entry IN (706, 682, 1085, 736, 684, 686, 687, 808, 37112, 37514)
ORDER BY entry;
