# Keystone Pilot — Cataclysm 4.3.4 Affix DBC audit

## DBC inputs

The repository tracks the client DBC files through Git LFS. The relevant tables include:

- `data/dbc/Spell.dbc`
- `data/dbc/SpellEffect.dbc`
- `data/dbc/SpellDuration.dbc`
- `data/dbc/SpellRadius.dbc`
- `data/dbc/SpellRange.dbc`

A local audit must first ensure the LFS objects are present (`git lfs pull`); a Git LFS pointer is not a DBC table and must never be parsed as one.

## Required validation for every affix spell

A spell ID is not approved merely because it exists in Spell.dbc. Before adding it to an affix:

1. Confirm the ID exists in the 4.3.4 Spell.dbc.
2. Inspect every SpellEffect row belonging to that spell.
3. Record effect index, effect opcode, aura name, target A/B, base points, misc values, amplitude, trigger spell, radius, and duration as applicable.
4. Confirm the effect/target combination is supported by this Core's SpellInfo and spell execution path.
5. Check whether the spell requires a difficulty variant, linked spell, script binding, or database-side condition.
6. Confirm the spell behaves correctly on the intended unit type (player, creature, or both) in a staging run.
7. Add a runtime guard using `sSpellMgr->GetSpellInfo(spellId)`; missing SpellInfo must disable the affix configuration rather than attempt a cast.

## Affix implementation contract

The selected Keystone tiers remain +4, +7, and +10. Affix mechanics must be implemented as explicit event-driven behavior, not as a list of arbitrary spell casts:

- each affix has a documented trigger and target policy;
- proc chance and cooldowns use bounded, deterministic state;
- each run owns its affix state and timers;
- all targets must belong to the same active instance and respect the immutable roster;
- effects must be removed or safely expire when the run terminalizes;
- affixes must not affect creatures or players outside the active run;
- duplicate callbacks and creature respawns must not duplicate a one-shot affix event;
- invalid or missing spell data prevents that affix tier from activating.

## Current status

No affix spell IDs or affix rows are seeded by the pilot. This is intentional: the LFS DBC objects must be parsed and each candidate's effects and targets reviewed before implementation is enabled. The Core's `sSpellMgr->GetSpellInfo(uint32)` API is available for runtime existence checks, but that check does not replace the DBC effect audit.
