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
2. `sql/keystone/world/003_bind_existing_keystone_item.sql` — bind item 28769 to `item_keystone_pilot`.
3. `sql/keystone/world/004_keystone_steward_npc.sql` — create creature template 900001.
4. `sql/keystone/characters/002_pilot_enemy_forces_and_config.sql` — seed pilot config and Enemy Forces; both maps remain disabled.
5. `sql/keystone/world/005_pilot_readiness_audit.sql` — read-only audit of live item, NPC, boss templates and spawn-weighted Enemy Forces.
6. `sql/keystone/characters/006_enable_pilot_after_audit.sql` — enable only the maps whose live dependencies and both difficulty pools pass.
7. `sql/keystone/characters/keystone_integrity_audit.sql` — run as a read-only integrity check after the first grant/run.

Run Character DB scripts against **characters** and World DB scripts against **world**. The readiness audit and activation gate require read access to both schemas. Do not skip the audit or enable the maps manually if a gate fails.

## First staging test

1. Compile with VS2013 and restart worldserver.
2. As a GM, spawn the steward with `.npc add 900001`.
3. Speak to the steward and request a +2 key for one of the two dungeons.
4. Confirm the item appears in inventory and the character row references the actual item GUID.
5. Form a party of exactly five eligible players.
6. Enter the matching **Heroic** instance and use the Keystone.
7. Verify the 10-second countdown, 30-minute timer, roster lock, boss tracking, Enemy Forces progress and player-death counter.
8. On a +7 key, verify creature health/damage scaling only during RUNNING/OVERTIME, then lower an eligible trash mob to 30% health and verify Raging spell 8599. Confirm bosses, summons, pets and unconfigured entries are excluded.
9. Finish or interrupt the run and verify the Raging aura and tracked creature scaling are cleaned up.
10. Kill a known eligible trash entry and verify one force credit. Re-kill/respawn the same database spawn if possible; it must not credit twice.
11. Complete the configured trash target and all bosses; verify one completion/reward transaction and key upgrade.
12. Restart worldserver with a run active; verify startup recovery marks it INTERRUPTED and does not issue a reward.

## Current Enemy Forces baseline

The first pass uses one force per eligible database spawn, except optional named elite Raz the Crazed (entry 39670), worth five. It includes the hostile Incendiary Sparks and Bellows Slaves; it excludes Beauty's pets and non-combat/encounter helper actors. The required threshold is 80% of the audited available pool, rounded up:

| Dungeon | Heroic force pool | Required | Target |
|---|---:|---:|---:|
| Blackrock Caverns | 175 | 140 | 80.00% |
| The Stonecore | 278 | 223 | 80.22% |

These are initial staging weights derived from the supplied spawn inventory, not yet verified against the live World database. The readiness audit computes the actual live spawn-weighted pool and the activation gate refuses to enable a map if the configured entries or force target do not match. Tune after observing actual route pacing and scripted follower/elite behavior.

## Remaining validation

- Raging is the first implemented runtime affix: +7 and above, using spell 8599 on eligible trash at 30% health or below. It is source-implemented but not yet VS2013-build or in-game validated.
- Other affixes (Volcanic, Necrotic, Grievous, Entangling, Explosive, Sanguine, Spiteful, Storming and Incorporeal) are not implemented yet; the DBC audit is only a candidate review, not proof of working mechanics.
- +4 currently has no runtime affix. +10 currently activates the Raging tier-two behavior only; do not treat the full +10 affix set as complete.
- Visual effects have not been verified in the client.
- VS2013 build, live SQL import, NPC grant, run completion, restart recovery and reward behavior remain to be tested on the maintainer's realm.
