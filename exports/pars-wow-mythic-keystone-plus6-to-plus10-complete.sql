-- Pars-WoW Mythic Keystone +6 through +10 - COMPLETE SQL INSTALLER
-- Cataclysm 4.3.4 / MySQL 5.7 / world1
--
-- Adds 1,535 item_template rows and five vendor NPCs.
-- Requires the original base vendor creature_template entry 61000.
-- This file is additive and uses INSERT IGNORE for live item/NPC/vendor rows.
-- It does not modify the +2..+5 dungeon reward chest pools.
--
-- Stat scaling is cumulative over the ORIGINAL item templates:
-- +6 7%, +7 8%, +8 10%, +9 11%, +10 13%.
-- All 307 original item templates are included in every tier.
--
-- =============================== +6 ===============================
-- Items
SOURCE exports/heroic-dungeon-keystone-plus6-items.sql;
-- Vendor NPC
SOURCE exports/pars-wow-keystone-plus6-vendor-npc.sql;

-- =============================== +7 ===============================
-- Items
SOURCE exports/heroic-dungeon-keystone-plus7-items.sql;
-- Vendor NPC
SOURCE exports/pars-wow-keystone-plus7-vendor-npc.sql;

-- =============================== +8 ===============================
-- Items
SOURCE exports/heroic-dungeon-keystone-plus8-items.sql;
-- Vendor NPC
SOURCE exports/pars-wow-keystone-plus8-vendor-npc.sql;

-- =============================== +9 ===============================
-- Items
SOURCE exports/heroic-dungeon-keystone-plus9-items.sql;
-- Vendor NPC
SOURCE exports/pars-wow-keystone-plus9-vendor-npc.sql;

-- =============================== +10 ===============================
-- Items
SOURCE exports/heroic-dungeon-keystone-plus10-items.sql;
-- Vendor NPC
SOURCE exports/pars-wow-keystone-plus10-vendor-npc.sql;
