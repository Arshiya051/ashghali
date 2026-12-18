-- Bind the client-known Cataclysm 4.3.4 Keystone item to the existing item script.
-- Item 28769 is present in the supplied Item.db2 (build 15595).
-- This is additive and never overwrites another script binding.
USE `world1`;

INSERT IGNORE INTO `item_script_names` (`Id`, `ScriptName`)
VALUES (28769, 'item_keystone_pilot');

SELECT
    s.`Id` AS item_entry,
    s.`ScriptName` AS bound_script,
    CASE
        WHEN s.`Id` IS NULL THEN 'MISSING_BINDING'
        WHEN s.`ScriptName` = 'item_keystone_pilot' THEN 'OK'
        ELSE 'CONFLICT_EXISTING_SCRIPT_NOT_OVERWRITTEN'
    END AS binding_status
FROM (SELECT 28769 AS `Id`) expected
LEFT JOIN `item_script_names` s ON s.`Id` = expected.`Id`;

-- Possessing item 28769 alone is intentionally insufficient; the NPC grant
-- workflow creates the matching character_keystone row and item GUID.
