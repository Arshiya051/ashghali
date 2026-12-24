# Keystone Pilot — Cataclysm 4.3.4 Affix DBC audit

## Uploaded data inspected

The maintainer supplied two archives. The first, `data.zip`, contains:

- `Spell.dbc` — WDBC, 73,281 records, 48 fields, 192-byte records.
- `SpellEffect.dbc` — WDBC, 97,927 records, 27 fields, 108-byte records.

The follow-up `data1.zip` contains all five supporting tables:

- `SpellCastTimes.dbc` — 84 records, 4 fields, 16-byte records.
- `SpellDuration.dbc` — 155 records, 4 fields, 16-byte records.
- `SpellRadius.dbc` — 93 records, 4 fields, 16-byte records.
- `SpellRange.dbc` — 85 records, 8 fields, 32-byte records.
- `SpellVisual.dbc` — 16,662 records, 33 fields, 132-byte records.

All seven files are WDBC and were parsed against this repository's 4.3.4 layouts. The spell layouts used were:

- `SpellEntryfmt = niiiiiiiiiiiiiiifiiiissxxiixxifiiiiiiixiiiiiiiix`
- `SpellEffectEntryfmt = nifiiiffiiiiiifiifiiiiiiiix`
- `SpellCastTimefmt = nixx`
- `SpellDurationfmt = niii`
- `SpellRadiusfmt = nfff`
- `SpellRangefmt = nffffixx`
- `SpellVisualfmt = ixxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxi`

The corresponding structures in `DBCStructure.h` were used to interpret fields. Aura names and effect IDs were cross-checked against the source enums. Every non-zero visual ID listed below exists in the uploaded `SpellVisual.dbc`; this confirms a DBC reference, not that the visual was rendered or is appropriate for a custom affix.

## Confirmed candidate records

These records exist in the uploaded 4.3.4 DBCs. They are mechanic building blocks, not approved for direct production casts. Duration, radius, cast-time and range references below are the values resolved from the uploaded tables.

| Proposed mechanic | Spell IDs | Supporting DBC evidence | Assessment |
|---|---:|---|---|
| Volcanic ground hazard | 40117, 40118, 42055, 42052 | 40117 has a 1,000 ms cast and triggers 40118 plus 42055. 42055 lasts 18,000 ms and periodically triggers 42052 every 1,000 ms. 42052 uses radius index 18 = 15 yd and has area target selectors. Visual IDs 9466 and 33 are present for 40118 and 42052. | Best chain to study for a custom Volcanic implementation, but it is encounter-authored. Do not copy the full chain without controlling target selection, placement and cleanup. |
| Raging / enrage | 8599, 52461 | 8599 lasts 120,000 ms and applies aura 79 at +10 and aura 138 at +30. 52461 lasts 8,000 ms and applies the same two auras plus aura 77 (mechanic immunity). | 8599 is the safer source reference. The +10/+30 values and 120 s duration are not necessarily the desired affix tuning; implement controlled values and duration. Avoid aura 77 from 52461. |
| Necrotic healing reduction | 60626, 55593 | 60626 lasts 15,000 ms, has a 5 yd hostile range, and contains aura 118 at -10 plus a separate aura 14 effect. 55593 lasts 17,000 ms, applies aura 118 at -100, and uses radius index 28 = 50,000 yd with area targets. | Confirms the healing-percent aura. Neither complete spell is suitable for blind reuse: 60626 is a strike with an extra effect; 55593 is effectively an encounter-wide aura. Use custom, roster-scoped aura application and controlled magnitude. |
| Grievous-style damage over time | 31956, 58517, 59262, 80051 | 31956 and 58517 have indefinite duration (-1) and periodic damage with 2,000/3,000 ms amplitude. 59262 also has indefinite duration and 3,000 ms periodic damage. 80051 lasts 60,000 ms, ticks every 1,000 ms, and includes additional direct-damage/aura effects. | Confirms periodic-damage building blocks, not Mythic+ Grievous behavior. Implement health threshold, stack rules, damage scaling and removal logic independently. Do not reuse the large fixed base points as-is. |
| Entangling / root | 339, 11922, 40363 | 339 applies root aura 26 for 30,000 ms with a 1,700 ms cast. 11922 lasts 6,000 ms and combines root with periodic damage. 40363 lasts 27,000 ms and includes periodic damage plus triggered spell 30023. | 339 is the cleanest root-only record, but its cast time and 30 s duration are unsuitable defaults for a short affix hazard. Prefer a custom timed root application after verifying player-target rules. |
| Explosive / burst visuals and damage | 43418, 70433, 79339, 65605, 65624 | 43418 lasts 3,500 ms and has a radius-index-13 (10 yd) knockback effect. 70433 is direct area damage with radius index 29 (6 yd). 79339 is an 8,000 ms periodic-damage effect. 65605 lasts 4,000 ms and triggers 65624; 65624 is direct area damage with radius index 13 (10 yd). | No exact Mythic+ Explosive orb spell is identified. These are unrelated encounter/cosmetic abilities; 43418 also carries knockback. Build the orb, countdown and explosion as custom run-owned behavior. |
| Sanguine-like visuals/summons | 50993, 50998, 51204, 51205, 51208, 51212 | 50993 lasts 20,000 ms and periodically triggers 51013. 50998 and 51204 summon through spell 50996; 51208 periodically triggers 50998. 51212 is a despawn/cleanup record. | Encounter-specific spirit lifecycle, not a ready-made Sanguine healing pool. A Sanguine pool needs custom ground-area detection, healing, hostile-creature interaction and cleanup. |
| Spiteful summon/visual | 16334, 69136, 69658 | 16334 has a 60,000 ms duration and summons creature entry 10388. 69136/69658 are visual/dummy aura records. | Not approved: requires creature-template, summon-property, faction, target-selection and AI review. It is not a ready-made Spiteful affix. |
| Storming | 53047 | 10,000 ms duration; applies auras 79 and 61 to area targets using radius index 13 = 10 yd. | Name/effect match is insufficient. The existing ability is not a validated moving-vortex mechanic. Implement custom movement and collision if this affix is selected. |
| Incorporeal | 54657 | 2,000 ms duration; aura 49 (dodge modifier) only. | Not a suitable Incorporeal affix implementation. |

## Important negative findings

- No spell named Quaking, Bolstering, or Inspiring was found in the uploaded `Spell.dbc`.
- No exact Mythic+ Explosive orb or Sanguine healing-pool implementation was identified from these tables.
- A non-zero SpellVisual reference existing in the DBC does not prove its client-side appearance, suitability, or correct use in a custom instance.
- SpellRange index 1 resolves to zero-valued range fields for several self/implicit-target spells; it must not be interpreted as a meaningful zero-yard player range.
- A matching spell name is not proof of matching gameplay. SpellEffect target selectors, triggered spells, aura semantics, base points, duration, radius, cast time and owning encounter all matter.
- DBC existence does not prove that the Core can safely execute the spell in the desired context.

## Implementation direction after the supporting-table audit

The DBC review does not justify directly casting any of the candidate encounter spells as complete affixes. Safer implementation direction:

1. **Raging:** apply a bounded custom damage/attack-speed modifier to eligible dungeon creatures; no encounter immunity effects.
2. **Necrotic:** maintain a run-owned healing-reduction value/stack on eligible players, with explicit expiry and reset.
3. **Grievous:** implement the health threshold and periodic damage using run-owned aura/timer state; remove it at the designed recovery threshold.
4. **Volcanic / Explosive / Sanguine / Storming:** create custom hazards or area objects with explicit instance ownership, target filtering, update cadence and despawn cleanup. Reuse only independently verified visual assets, not full encounter spell chains.
5. **Entangling / Spiteful / Incorporeal:** defer activation until movement, creature AI, target policy and cleanup are implemented and tested.

No affix should be activated solely because a candidate SpellInfo exists. Each implementation must validate the spell at runtime and fail closed if required data is missing.

## Implementation contract

The selected Keystone tiers remain +4, +7, and +10. Affix mechanics must be explicit event-driven behavior, not a list of arbitrary spell casts:

1. Each affix has a documented trigger, target policy, and cleanup policy.
2. Proc chance, stacks, and cooldowns use bounded run-owned state.
3. All targets must belong to the same active instance and respect the immutable roster.
4. Effects must be removed or safely expire when the run terminalizes.
5. Affixes must not affect creatures or players outside the active run.
6. Duplicate callbacks and creature respawns must not duplicate one-shot events.
7. Every spell is checked through `sSpellMgr->GetSpellInfo(spellId)`; missing SpellInfo disables that affix configuration.
8. Before enabling a spell, inspect its full effect chain, target selectors, duration, radius, cast time, range, visual reference and whether it is encounter-bound.

## Current status

All seven uploaded DBC tables have been parsed against the Core's 4.3.4 layouts. Duration, radius, cast-time, range and visual references are now resolved for the candidate shortlist. This is still a data audit, not a client visual test or a live server behavior test. At the time of this initial audit, no affix runtime had been implemented. The Raging follow-up below adds the first runtime affix; the remaining mechanics still require implementation and staging validation.


## Follow-up source implementation — Raging

The Raging pilot now has an independent **+6 minimum Keystone level** (the general affix tier schedule remains unchanged):

- A configured, database-spawned trash creature becomes Raging when a hit would take it to 30% health or lower; a one-second in-instance scan is the fallback.
- While the Raging aura is active, the creature deals **2x outgoing damage across damage types** through the central `Unit::DealDamage` hook.
- The 4.3.4 Spell 8599 aura is retained as the visible Enrage buff and provides +30% melee attack speed. Its built-in physical-only damage component is zeroed so the DBC value or any level scaling cannot stack on top of the explicit x2 damage rule.
- The affected-creature GUID set gates the damage multiplier, preventing unrelated NPCs with the same aura from receiving the Keystone bonus.
- Bosses, summons, pets, totems, triggers, critters, spirit-service NPCs and guards are excluded.
- The controller removes the aura and clears the GUID set when the run completes, fails or is interrupted. Missing SpellInfo fails closed.

This is the Pars-WoW pilot tuning for the requested +6 test; it intentionally does not add crowd-control immunity. It has not been built with VS2013 or verified in-game yet. The remaining affixes are not implied to be implemented.
