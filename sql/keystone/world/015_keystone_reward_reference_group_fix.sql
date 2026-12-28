-- ============================================================================
-- PARS-WOW | Keystone reward reference processing fix
-- Target: world1 | MySQL 5.7.40 | Cataclysm 4.3.4
--
-- Fixes the outer loot rows for all reserved Keystone pools (+2 through +10).
-- In this core, reference rows with groupid != 0 are processed by LootGroup
-- and are added as ordinary item rows instead of being recursively resolved.
-- Setting the outer rows to groupid=0 lets LootTemplate::Process resolve the
-- negative reference IDs; the nested reference templates keep groupid=1 so
-- one random item is selected from each dungeon/tier pool.
--
-- Result: one guaranteed tier item, plus an independent 50% second roll.
-- No normal creature loot tables are modified.
-- ============================================================================

USE world1;

UPDATE gameobject_loot_template
SET groupid = 0
WHERE entry BETWEEN 16000000 AND 16000098
  AND item BETWEEN 16001000 AND 16001197
  AND mincountOrRef < 0;

-- Outer pool audit: every configured pool should have two independent rolls.
SELECT entry AS loot_template_id,
       COUNT(*) AS reference_rolls,
       SUM(groupid = 0) AS independent_rolls,
       SUM(groupid <> 0) AS incorrectly_grouped_rolls
FROM gameobject_loot_template
WHERE entry BETWEEN 16000000 AND 16000098
  AND item BETWEEN 16001000 AND 16001197
  AND mincountOrRef < 0
GROUP BY entry
ORDER BY entry;

-- Item-template integrity audit. Missing item templates are ignored by the
-- core loot loader, so every mapped reward item must exist in item_template.
SELECT r.keystone_level,
       COUNT(*) AS mapped_items,
       COUNT(i.entry) AS existing_item_templates,
       COUNT(*) - COUNT(i.entry) AS missing_item_templates,
       COUNT(DISTINCT r.map_id) AS dungeon_count
FROM keystone_dungeon_reward_item r
LEFT JOIN item_template i ON i.entry = r.item_entry
WHERE r.keystone_level BETWEEN 2 AND 10
GROUP BY r.keystone_level
ORDER BY r.keystone_level;

-- List missing items, if any; this result must be empty before runtime testing.
SELECT r.map_id, r.dungeon_name, r.keystone_level,
       r.original_entry, r.item_entry
FROM keystone_dungeon_reward_item r
LEFT JOIN item_template i ON i.entry = r.item_entry
WHERE r.keystone_level BETWEEN 2 AND 10
  AND i.entry IS NULL
ORDER BY r.map_id, r.keystone_level, r.item_entry;

-- Nested reference rows must remain equal-chanced group 1 entries.
SELECT entry AS reference_loot_id,
       COUNT(*) AS item_count,
       SUM(groupid = 1 AND ChanceOrQuestChance = 0) AS valid_equal_chance_items
FROM reference_loot_template
WHERE entry BETWEEN 16001000 AND 16001197
GROUP BY entry
ORDER BY entry;
