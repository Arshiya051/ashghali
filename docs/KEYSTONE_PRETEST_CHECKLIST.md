# Keystone Pilot — pre-test deployment checklist

This is the first end-to-end staging package for the two pilot dungeons. It is not a production-ready release; the next VS2013 build and in-game pass must validate the integration.

## Selected item and acquisition

- Client-known item: **28769 — The Keystone**.
- Client build: 4.3.4.15595; Item.db2 row 28769 has class 12 and display ID 40053.
- Script binding: `item_keystone_pilot`.
- NPC entry: **900001 — Keystone Steward**.
- NPC script: `npc_keystone_steward`.
- The NPC offers a +2 key for either map 645 (Blackrock Caverns) or map 725 (The Stonecore).
- A character receives only one physical key at a time. The grant code saves the item first, then registers the exact item GUID in `characters.character_keystone`.
- The NPC template is created from existing World DB template 50048. It is not auto-spawned; a GM places it with `.npc add 900001`.

## SQL import order

1. `sql/keystone/characters/001_keystone_schema.sql` — create Keystone tables and initial boss rows.
2. `sql/keystone/characters/002_pilot_enemy_forces_and_config.sql` — enable the two pilot maps, seed Heroic boss audit entries and Enemy Forces.
3. `sql/keystone/world/003_bind_existing_keystone_item.sql` — bind item 28769 to `item_keystone_pilot`.
4. `sql/keystone/world/004_keystone_steward_npc.sql` — create creature template 900001.
5. `sql/keystone/characters/keystone_integrity_audit.sql` — run as a read-only integrity check after the first grant/run.

The two Character DB scripts must be run against the **characters** database. The two World DB scripts must be run against the **world** database.

## First staging test

1. Compile with VS2013 and restart worldserver.
2. As a GM, spawn the steward with `.npc add 900001`.
3. Speak to the steward and request a +2 key for one of the two dungeons.
4. Confirm the item appears in inventory and the character row references the actual item GUID.
5. Form a party of exactly five eligible players.
6. Enter the matching **Heroic** instance and use the Keystone.
7. Verify the 10-second countdown, 30-minute timer, roster lock, boss tracking, Enemy Forces progress and player-death counter.
8. Kill a known eligible trash entry and verify one force credit. Re-kill/respawn the same database spawn if possible; it must not credit twice.
9. Complete the configured trash target and all bosses; verify one completion/reward transaction and key upgrade.
10. Restart worldserver with a run active; verify startup recovery marks it INTERRUPTED and does not issue a reward.

## Current Enemy Forces baseline

The first pass uses one force per eligible database spawn, except optional named elite Raz the Crazed (entry 39670), worth five. It includes the hostile Incendiary Sparks and Bellows Slaves; it excludes Beauty's pets and non-combat/encounter helper actors. The required threshold is 80% of the audited available pool, rounded up:

| Dungeon | Heroic force pool | Required | Target |
|---|---:|---:|---:|
| Blackrock Caverns | 175 | 140 | 80.00% |
| The Stonecore | 278 | 223 | 80.22% |

These are initial staging weights derived from the supplied spawn inventory. Tune them after observing actual route pacing and whether scripted follower/elite spawns behave as expected.

## Not yet complete

- Individual affix runtime mechanics are not implemented by the DBC audit. Candidate encounter spells must not be blindly cast. Raging, Volcanic and Necrotic need run-owned trigger, target, stack/timer and cleanup logic before tiers +4/+7/+10 can be called complete.
- The +2 core loop can be tested independently of affixes. Do not use +4/+7/+10 as an affix validation claim yet.
- Visual effects have not been verified in the client.
- VS2013 build, live SQL import, NPC grant, run completion, restart recovery and reward behavior remain to be tested on the maintainer's realm.
