-- Seed boss slot mappings verified against the Cataclysm 4.3.4 instance scripts.
-- Safe to run once on existing Keystone installations; INSERT IGNORE is repeatable.
-- difficulty_mask=3 means both Normal and Heroic use the same creature entry.

INSERT IGNORE INTO `keystone_boss_data`
  (`map_id`, `difficulty_mask`, `boss_id`, `creature_entry`, `display_order`)
VALUES
  (645, 3, 0, 39665, 0), -- Rom'ogg Bonecrusher
  (645, 3, 1, 39679, 1), -- Corla
  (645, 3, 2, 39698, 2), -- Karsh Steelbender
  (645, 3, 3, 39700, 3), -- Beauty
  (645, 3, 4, 39705, 4), -- Ascendant Lord Obsidius
  (725, 3, 0, 43438, 0), -- Corborus
  (725, 3, 1, 43214, 1), -- Slabhide
  (725, 3, 2, 42188, 2), -- Ozruk
  (725, 3, 3, 42333, 3); -- High Priestess Azil

-- No Enemy Forces rows or enabled dungeon configs are inserted here.
