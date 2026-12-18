# Keystone Pilot — Cataclysm 4.3.4 Affix DBC audit

## Uploaded data inspected

The maintainer supplied `data.zip` containing exactly:

- `Spell.dbc` — WDBC, 73,281 records, 48 fields, 192-byte records.
- `SpellEffect.dbc` — WDBC, 97,927 records, 27 fields, 108-byte records.

Both files were parsed using this repository's own 4.3.4 layouts:

- `SpellEntryfmt = niiiiiiiiiiiiiiifiiiissxxiixxifiiiiiiixiiiiiiiix`
- `SpellEffectEntryfmt = nifiiiffiiiiiifiifiiiiiiiix`

The corresponding `SpellEntry` and `SpellEffectEntry` structures in `DBCStructure.h` were used to interpret fields. Aura names were cross-checked against `Spells/Auras/SpellAuraDefines.h`, and effect IDs against `Miscellaneous/SharedDefines.h`.

## Confirmed candidate records

These records exist in the uploaded 4.3.4 DBCs. They are candidates for mechanic building blocks, not approved for direct production casts. Many are encounter/player abilities with fixed base points or special target selectors.

| Proposed mechanic | Spell IDs | DBC evidence | Assessment |
|---|---:|---|---|
| Volcanic ground hazard | 40117, 40118, 42055, 42052 | 40117 chains to 40118 and 42055; 42055 periodically triggers 42052; 42052 is a school-damage effect with radius index 18 and area target selectors. | Best current building-block candidate. Must inspect SpellDuration and SpellRadius before use; the chain may be encounter-specific. |
| Raging / enrage | 8599, 52461 | 8599 and 52461 apply aura 79 (damage done modifier) and aura 138 (melee haste modifier); 52461 additionally applies mechanic immunity aura 77. | 8599 is the safer candidate for a controlled enrage buff. Do not reuse 52461's immunity effect without a separate reason. |
| Necrotic healing reduction | 60626, 55593 | 60626 contains aura 118 (healing percent modifier) with signed base points -10 and a second aura 14; 55593 contains aura 118 with signed base points -100 and area targets. | Confirms a valid healing-reduction aura exists. 60626 is a strike with extra effect; 55593 is a large encounter aura. Implement a controlled custom application rather than blindly casting either complete spell. |
| Grievous-style damage over time | 31956, 58517, 59262, 80051 | These include aura 3 (periodic damage); amplitudes/base points vary. 80051 also has direct damage and aura 31. | Useful evidence for periodic-damage effects, but the original damage values and trigger conditions are encounter-specific. Grievous threshold/stack logic must be custom. |
| Entangling / root | 339, 11922, 40363 | Aura 26 (root); some variants also add periodic damage or a triggered spell. | 339 is the simplest root-only record. Confirm duration and player-target compatibility before use. |
| Explosive / burst visuals and damage | 43418, 70433, 79339, 65605, 65624 | 43418 includes effect 98 (knockback); 70433 is direct school damage; 79339 is periodic damage; 65605 periodically triggers 65624, which is direct school damage. | No exact Mythic+ Explosive orb spell is identified. These are unrelated encounter/cosmetic building blocks and must not be copied as-is. |
| Sanguine-like visuals/summons | 50993, 50998, 51204, 51205, 51208, 51212 | Sanguine Spirit aura and summon/despawn chain exists; 50993 periodically triggers 51013; summon records reference 50996. | Encounter-specific spirit mechanics, not evidence of a ready-made Sanguine healing pool. |
| Spiteful summon/visual | 16334, 69136, 69658 | 16334 summons creature entry 10388; 69136/69658 are dummy aura visual records. | Not approved: requires creature-template, summon-property and AI review; not a ready-made Spiteful affix. |
| Storming | 53047 | Auras 79 and 61 are applied to area targets. | Name match is not sufficient; the spell is an existing encounter ability and its actual behavior must be investigated. |
| Incorporeal | 54657 | Aura 49 (dodge modifier) only. | Not a suitable Incorporeal affix implementation. |

## Important negative findings

- No spell named Quaking, Bolstering, or Inspiring was found in the uploaded Spell.dbc.
- No exact Mythic+ Explosive orb or Sanguine healing-pool implementation was identified from these two tables.
- A matching spell name is not proof of matching gameplay. SpellEffect target selectors, triggered spells, aura semantics, base points and owning encounter all matter.
- DBC existence does not prove that the Core can safely execute the spell in the desired context.

## Required DBCs for the next audit pass

The current archive does not contain the referenced supporting tables, so duration and radius values cannot yet be resolved:

- `SpellDuration.dbc`
- `SpellRadius.dbc`
- `SpellCastTimes.dbc`
- `SpellRange.dbc`
- `SpellVisual.dbc`

At minimum, SpellDuration and SpellRadius are required before approving any periodic or area-targeted candidate. SpellVisual is needed before choosing presentation spells for custom hazards.

## Implementation contract

The selected Keystone tiers remain +4, +7, and +10. Affix mechanics must be implemented as explicit event-driven behavior, not as a list of arbitrary spell casts:

1. Each affix has a documented trigger, target policy, and cleanup policy.
2. Proc chance, stacks, and cooldowns use bounded run-owned state.
3. All targets must belong to the same active instance and respect the immutable roster.
4. Effects must be removed or safely expire when the run terminalizes.
5. Affixes must not affect creatures or players outside the active run.
6. Duplicate callbacks and creature respawns must not duplicate one-shot events.
7. Every spell is checked through `sSpellMgr->GetSpellInfo(spellId)`; missing SpellInfo disables that affix configuration.
8. Before enabling a spell, inspect its full effect chain, target selectors, duration, radius, and whether it is encounter-bound.

## Current status

The two uploaded DBCs have now been parsed and cross-referenced against this Core's structure definitions. The confirmed records above are an evidence-backed shortlist only. No affix spell IDs or affix rows are seeded or activated by this branch yet. The supporting DBCs and a staging behavior test are still required before implementation is enabled.
