-- Read-only audit for Throne of the Tides Ozumat attackability.
-- Target database: world1. This file intentionally performs no UPDATE.
USE `world1`;

SELECT
    ct.entry,
    ct.name,
    ct.difficulty_entry_1,
    ct.faction_A,
    ct.faction_H,
    ct.unit_flags,
    HEX(ct.unit_flags) AS unit_flags_hex,
    ct.unit_flags2,
    HEX(ct.unit_flags2) AS unit_flags2_hex,
    ct.ScriptName
FROM `creature_template` ct
WHERE ct.entry IN (44566, 57547)
ORDER BY ct.entry;

SELECT
    c.entry,
    c.name,
    c.auras
FROM `creature_template_addon` c
WHERE c.entry IN (44566, 57547);

SELECT
    spell_trigger,
    spell_effect,
    type,
    req_aura,
    `comment`
FROM `spell_linked_spell`
WHERE spell_trigger IN (76133, -76133)
   OR spell_effect IN (76133, 76155)
ORDER BY spell_trigger, spell_effect;
