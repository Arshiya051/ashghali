# Keystone Pilot — Cataclysm 4.3.4

## Scope

- Item-triggered keystone activation.
- Five-player heroic dungeon runs.
- Pilot maps: Blackrock Caverns (645) and The Stonecore (725).
- Server notifications plus a dedicated client addon.
- Classic/Legion-inspired progression rules, adapted to this core.

## Safety and rollout

The SQL migration is additive and targets the character database. It does not
modify existing character, item, world, or account tables. Back up the character
database before applying it. Do not enable either dungeon until boss entries,
trash-force entries, map difficulty, and time limits have been verified against
the live World database.

The feature must remain disabled until the core hooks and database integration
are complete and tested on a staging server. Do not deploy directly to the live
realm as an untested binary.

## Run lifecycle

`IDLE -> COUNTDOWN -> RUNNING -> OVERTIME -> COMPLETED/FAILED`

A run records its roster at activation. Registered members may reconnect;
unregistered late joiners are rejected. An interrupted process restart must
mark an active run as interrupted and must never issue a completion reward or
keystone upgrade twice.

## Initial tuning defaults

- Starting keystone level: 2.
- Countdown: 10 seconds.
- Enemy Forces target: 100% (stored in basis points).
- Timer expiry: enter overtime; allow completion, but deplete the keystone.
- On-time completion: +1 level; +2 with more than 20% time remaining; +3
  with more than 40% remaining.
- Affix tiers: +4, +7, +10. Affix effects are a later implementation stage.
- Health/damage growth is configuration-driven. The 1.08 multiplier in the
  schema is an initial test value, not a claim of exact historical Blizzard
  tuning.

## Implementation stages

1. Add and validate the additive character-database schema.
2. Implement keystone item validation, party/instance validation, run state,
   roster locking, and durable run records.
3. Add instance timer/forces/boss world-state updates and server messages.
4. Implement health and outgoing damage scaling through centralized core paths.
5. Add configurable affixes and rewards.
6. Ship the addon and run the test matrix on staging.

## Required validation before enabling a dungeon

- Exact map and heroic difficulty behavior in this fork.
- Boss state reporting for both pilot instance scripts.
- Creature entry/force values from the actual World database.
- Item template entry and script binding.
- Central damage path coverage for spells, melee, pets, and triggered damage.
- Crash/restart and duplicate completion/reward behavior.

## Pilot World DB audit (supplied export)

The supplied `creature` / `creature_template` export contains 86 grouped
spawn rows: 32 for Blackrock Caverns (map 645) and 54 for The Stonecore
(map 725). The reported spawn-count sums are 220 and 849 respectively; these
are database spawn records/counts, **not** Enemy Forces percentages or kill
credits.

Difficulty handling follows the exported `spawnMask` bits:
- `1`: Normal
- `2`: Heroic
- `3`: shared by Normal and Heroic

Blackrock Caverns has five primary boss entries shared by both difficulties.
The Stonecore has four primary bosses, with distinct Heroic creature entries.
These verified boss mappings are seeded by
`sql/keystone/characters/002_pilot_boss_seed.sql`.

Enemy Forces are intentionally not seeded yet. Creature rank alone is not a
safe inclusion rule: some rank-0 entries are legitimate hostile creatures,
while some rank-1 entries are encounter helpers, triggers, or scripted actors.
Likewise, spawn counts do not represent the number of enemies a party must kill.
Force credit must be granted by runtime kill events, with duplicate-spawn,
summon, pet-owner, evade/reset, and respawn behavior handled explicitly.
Entries such as invisible/world triggers, channel targets, stalactite triggers,
encounter-only adds, hatchlings, and scripted NPCs remain subject to in-game
validation before receiving a force value.

The initial catalog therefore establishes boss identity and difficulty mapping,
not a guessed trash-force balance. Keep both pilot dungeons disabled until
Enemy Forces eligibility and values are validated in a staging realm.
