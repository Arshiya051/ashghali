-- Bind the client-known Cataclysm 4.3.4 Keystone item to the existing item script.
-- Item 28769 is present in the supplied Item.db2 (build 15595), class=12,
-- display=40053. This is additive and never overwrites another script binding.

USE `world`;

INSERT IGNORE INTO `item_script_names` (`Id`, `ScriptName`)
VALUES (28769, 'item_keystone_pilot');

-- Must return exactly one row. If another ScriptName already owns 28769,
-- this migration deliberately leaves it untouched for manual conflict review.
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

-- This file only binds the script. It does not create character_keystone rows:
-- those rows must be issued together with a real item_instance GUID by the
-- NPC grant workflow. Possessing item 28769 alone is intentionally insufficient.
