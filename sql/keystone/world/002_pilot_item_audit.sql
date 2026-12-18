-- Read-only audit for the Keystone Pilot item binding.
-- Run against the live World database before choosing a custom item entry.
-- This script makes no changes.

USE `world`;

SELECT
    MAX(entry) AS current_max_item_entry,
    COUNT(*) AS item_template_count
FROM item_template;

-- Review existing misc-class items for a suitable display/template source.
-- Do not reuse an existing live item entry as the Keystone item.
SELECT
    entry,
    name,
    class,
    subclass,
    bonding,
    flags
FROM item_template
WHERE class = 15
ORDER BY entry DESC
LIMIT 100;

-- Verify whether the Keystone script is already bound to any item entry.
SELECT
    s.Id AS item_entry,
    i.name AS item_name,
    i.bonding,
    i.flags,
    CASE
        WHEN i.entry IS NULL THEN 'MISSING_ITEM_TEMPLATE'
        WHEN i.bonding <> 1 THEN 'NOT_BIND_ON_PICKUP'
        ELSE 'OK'
    END AS item_status
FROM item_script_names s
LEFT JOIN item_template i ON i.entry = s.Id
WHERE s.ScriptName = 'item_keystone_pilot'
ORDER BY s.Id;
