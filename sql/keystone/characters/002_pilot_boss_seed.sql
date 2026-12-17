-- Validated pilot boss registry from the supplied World DB creature export.
-- Apply after 001_keystone_schema.sql, against the CHARACTER database.
-- difficulty_mask: 1=Normal, 2=Heroic, 3=both.
-- No Enemy Forces values are seeded here; spawn counts are not kill-credit values.

INSERT INTO `keystone_boss_data`
  (`map_id`, `difficulty_mask`, `boss_id`, `creature_entry`, `display_order`)
VALUES
  -- Blackrock Caverns: the same creature entries serve both difficulties.
  (645, 3, 1, 39665, 1), -- Rom'ogg Bonecrusher
  (645, 3, 2, 39679, 2), -- Corla, Herald of Twilight
  (645, 3, 3, 39698, 3), -- Karsh Steelbender
  (645, 3, 4, 39700, 4), -- Beauty
  (645, 3, 5, 39705, 5), -- Ascendant Lord Obsidius

  -- The Stonecore: Normal entries.
  (725, 1, 1, 43438, 1), -- Corborus
  (725, 1, 2, 43214, 2), -- Slabhide
  (725, 1, 3, 42188, 3), -- Ozruk
  (725, 1, 4, 42333, 4), -- High Priestess Azil

  -- The Stonecore: Heroic entries are separate creature templates.
  (725, 2, 1, 49642, 1), -- Corborus (H)
  (725, 2, 2, 49538, 2), -- Slabhide (H)
  (725, 2, 3, 49654, 3), -- Ozruk (H)
  (725, 2, 4, 49624, 4)  -- High Priestess Azil (H)
ON DUPLICATE KEY UPDATE
  `creature_entry` = VALUES(`creature_entry`),
  `display_order` = VALUES(`display_order`);
