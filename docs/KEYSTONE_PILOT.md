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
- Enemy Forces target: 80% of the live spawn-weighted pool for the pilot seed (140 BRC / 223 Stonecore); the live audit must pass before enabling.
- Timer expiry: enter overtime; allow completion, but deplete the keystone.
- On-time completion: +1 level; +2 with more than 20% time remaining; +3
  with more than 40% remaining.
- Affix tiers: +4, +7, +10. Raging is the first runtime affix, active at +7 and above; other affix mechanics remain future work.
- Health/damage growth is configuration-driven. The 1.08 multiplier in the
  schema is an initial test value, not a claim of exact historical Blizzard
  tuning.

## Implementation stages

1. Add and validate the additive character-database schema.
2. Implement keystone item validation, party/instance validation, run state,
   roster locking, and durable run records.
3. Add instance timer/forces/boss world-state updates and server messages.
4. Implement health and outgoing damage scaling through centralized core paths, including cleanup at terminal states.
5. Add the first run-owned affix (Raging) and transactional rewards.
6. Ship the addon and gate activation on live item/NPC/boss/Enemy Forces audits.
7. Complete the VS2013 build and in-game staging matrix.

## Required validation before enabling a dungeon

- Exact map and heroic difficulty behavior in this fork.
- Boss state reporting for both pilot instance scripts.
- Creature entry/force values from the actual World database.
- Item template entry and script binding.
- Central damage path coverage for spells, melee, pets, and triggered damage.
- Crash/restart and duplicate completion/reward behavior.
