# Keystone Pilot — Enemy Forces audit

## Scope and source inventory

The pilot is limited to Blackrock Caverns (map 645) and The Stonecore (map 725).

The first staging seed was built from the maintainer-supplied exports:
- `4.csv`: grouped creature-template inventory and spawn counts.
- `5.csv`: spawn-mask/phase-mask breakdown.
- `123.zip` / `1.csv`: individual creature spawn GUIDs and template metadata.
- `2.csv`: confirms the two instance scripts and map IDs.

The read-only queries `sql/keystone/world/001_pilot_creature_inventory.sql` and `sql/keystone/world/005_pilot_readiness_audit.sql` refresh/check this inventory against the live `world` schema. The supplied DB schema archive does not contain the full live creature rows, so the CSV spawn export is the source for this initial pilot list.

## Staging force policy

- Force credit is stored once per creature template and difficulty mask, not once per spawn.
- Every eligible DB-spawned trash creature is worth one point.
- Optional named elite Raz the Crazed (entry 39670) is worth five points.
- The required target is 80% of the available weighted pool, rounded up. This lets a group skip some route packs without making the dungeon impossible to complete.
- The controller deduplicates by creature spawn GUID per run, so a respawn/repeated kill callback cannot grant the same spawn twice.
- Boss completion remains a separate objective and is never substituted by Enemy Forces.

### Blackrock Caverns (645)

Included entries:
`39670, 39708, 39978, 39980, 39982, 39985, 39987, 39990, 39994, 40004, 40017, 40019, 40021, 40023, 40084, 50284`.

The included route trash covers Twilight Hammer mobs, Quicksilver/Conflagration area mobs, Incendiary Sparks and Bellows Slaves. Raz the Crazed receives five points per kill.

Excluded from the initial seed: the five encounter bosses, Beauty's four pets, Corla/Obsidius encounter helpers, invisible stalkers, DND/trigger actors, Finkle Einhorn, and Fire Cyclone helper actors.

- Regular trash pool: 165 points.
- Raz the Crazed: 2 database spawns × 5 = 10 points.
- Total available: 175.
- Required target: 140 (80%).

### The Stonecore (725)

Normal and Heroic templates are seeded separately.

- Normal pool: 261 points.
- Heroic pool: 278 points.
- Heroic required target: 223 (80%, rounded up).

Included entries cover the Rift Conjurer, Bruiser, Warbringer, Magmalord, Flayer, Crystalspawn Giant, Berserker, Earthshaper, Devout Follower, Sentry, Rock Borer and Unbound Earth Rager variants.

Excluded from the initial seed: bosses, Millhouse Manastorm encounter helper, Stalactite triggers, world/generic triggers, summon enabler stalkers, shale hatchling critters, Earthwarden Yrsa and teleporters.

## Runtime safeguards

The central kill bridge may see kills caused by players, pets, and controlled units. The Keystone controller additionally requires:
- an active RUNNING/OVERTIME run;
- the credited character to belong to the immutable five-player roster;
- a database-spawned creature with a nonzero spawn GUID;
- a non-trigger, non-totem, non-pet, non-critter, non-spirit-service, non-guard creature;
- an exact creature-entry match in the audited force configuration;
- a creature GUID that has not already received credit in this run.

The controller does not award forces for a creature that is absent from the force table.

## Tuning after first staging run

These are initial weights, not a claim that the route is finally balanced. Validate that all included entries are attackable and that no excluded actor is incorrectly credited. Adjust the 80% target or per-entry weights only after measuring actual route completion time and observed spawn behavior.

The seed is in `sql/keystone/characters/002_pilot_enemy_forces_and_config.sql`. It keeps both maps disabled by default. Run `sql/keystone/world/005_pilot_readiness_audit.sql` against the live World/Character databases, then `sql/keystone/characters/006_enable_pilot_after_audit.sql`; the gate enables only maps whose item, NPC, boss templates, configured force entries and both difficulty pools pass. Raging is now implemented as the first runtime affix; the remaining affixes are still unfinished.
