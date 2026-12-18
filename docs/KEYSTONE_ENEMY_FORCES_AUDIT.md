# Keystone Pilot — Enemy Forces audit

## Scope

The pilot is limited to Blackrock Caverns (map 645) and The Stonecore (map 725).
The read-only inventory is `sql/keystone/world/001_pilot_creature_inventory.sql`
and targets the user's `world` schema (not `world4`).

## Data rules

- Build the eligible list from actual creature templates and spawn records in the live World database.
- `spawn_count` is informational only. Never use spawn count as a force value.
- Store force values by `(map_id, difficulty_mask, creature_entry)`; do not store one row per spawn.
- Do not infer eligibility from creature rank alone. Review the creature name, flags, role in the dungeon route, and in-game behavior.
- Do not count temporary summons, encounter adds, pets, totems, critters, spirit-service creatures, guards, or trigger helpers.
- Do not count a creature merely because it shares an entry with an eligible creature if that particular unit is a summon or utility unit.
- Boss completion remains driven by the normalized InstanceScript encounter state. Boss force credit, if desired, must be an explicit audited row and must not replace the boss objective.
- The total required forces and per-entry values must be tuned against the actual route and validated in a staging run before either map is enabled.

## Runtime safeguards

The central kill bridge may see kills caused by players, pets, and controlled units. The Keystone controller additionally requires:
- an active RUNNING/OVERTIME run;
- the credited character to belong to the immutable five-player roster;
- a database-spawned creature with a nonzero spawn GUID;
- a non-trigger, non-totem, non-pet, non-critter, non-spirit-service, non-guard creature;
- an exact creature-entry match in the audited force configuration;
- a creature GUID that has not already received credit in this run.

The controller does not award forces for a creature that is absent from the force table. Respawn/repeated kill notifications are deduplicated per run.

## Review checklist before seeding

1. Run the inventory SQL against the live `world` database.
2. Review every row for both maps; separate hostile route trash from neutral, friendly, utility, and encounter-only units.
3. Inspect instance scripts for temporary summons that share entries with database spawns.
4. Assign a force value to each eligible creature template based on the actual amount of route progress it represents.
5. Seed `keystone_creature_forces` for the intended difficulty mask only.
6. Confirm the sum and route coverage in a staging run, including respawns, pets, summons, and repeated death callbacks.
7. Only then enable the dungeon configuration.

No force entries or required-force totals are seeded by this branch because the live World database inventory and route values have not yet been reviewed.
