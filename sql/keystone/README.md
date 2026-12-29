# Keystone Pilot SQL

This folder prepares the Cataclysm 4.3.4 Keystone system for Blackrock Caverns (645), The Stonecore (725), and The Vortex Pinnacle (657). Back up both databases before applying migrations.

## Fresh installation order

1. Run `characters/001_keystone_schema.sql` against the **characters1** database. It creates the Keystone tables and initial boss slots; it does not enable a dungeon.
2. Run `world/006_mythic_keystone_item.sql` against **world1**. It creates the clickable item 1007000 (`Mythic Keystone`) and binds it to `item_keystone_pilot`.
3. Run `world/007_keystone_reward_cache.sql` against **world1**. It creates gameobject template 900002 by cloning a valid chest template. The core fills it from a configured Heroic boss creature loot table and limits the cache to one or two items.
4. Run `world/008_keystone_item_catalog.sql` against **world1**. It clones the existing server-side Keystone appearance into 38 entries for Blackrock Caverns and The Stonecore. No Item.db2 / Item-sparse.db2 patch is required; every entry is bound to the existing item script.
5. Run `world/004_keystone_steward_npc.sql` against **world1**. It creates template 900001 from template 50048; it does not spawn the NPC. A GM can place it with `.npc add 900001`.
6. Run `characters/002_pilot_enemy_forces_and_config.sql` against **characters1**. It seeds the Blackrock Caverns and Stonecore configs and audited Enemy Forces lists; both maps remain disabled pending the live audit.
7. Run `characters/007_keystone_catalog_level_cap.sql` against **characters1**. It caps the two original pilot maps at +20 and creates the pending-reward queue used when the Keystone owner is offline or has a full inventory.
8. Run `world/005_pilot_readiness_audit.sql` against **world1**. It is read-only and checks item usability/binding, Steward script, boss templates, per-entry spawn matches, and the actual spawn-weighted Enemy Forces pool by difficulty.
9. Review every audit result. Then run `characters/006_enable_pilot_after_audit.sql` against **characters1**. This conditional gate enables a map only if its force pools, creature templates/spawns, item, script, Steward, and boss templates pass validation.
10. Confirm the Blackrock Caverns and Stonecore rows in `characters1.keystone_dungeon_config` show `enabled = 1` and `max_keystone_level = 20`. If either map remains disabled, fix the reported mismatch; do not force-enable it manually.
11. Run `characters/keystone_integrity_audit.sql` after the first grant/run.

## Add The Vortex Pinnacle (Map 657)

For an existing Keystone installation, deploy the source branch first, then:

1. Run `world/012_vortex_pinnacle_keystone_items.sql` on **world1**. It adds only the 19 Vortex Pinnacle activation keys (+2 through +20), reusing the existing Keystone appearance. These are not dungeon gear items.
2. Run `characters/008_vortex_pinnacle_keystone.sql` on **characters1**. It seeds the three boss slots and the 11 trash entries named in `the_vortex_pinnacle.h`, calculates the 80% Heroic Enemy Forces target from live spawn rows, sets the level cap to +20, and leaves map 657 disabled.
3. Run `world/013_vortex_pinnacle_readiness_audit.sql` on **world1**. Review all Heroic spawns, difficulty-entry variants, configured forces, boss templates, and pool totals. If the live database uses different Heroic variant entries, add those runtime entries to the Character force/boss mappings before enabling.
4. Only after the audit is clean, run `characters/009_enable_vortex_pinnacle_after_audit.sql` on **characters1**. This conditional gate enables map 657 only if all three bosses, all configured force templates/spawns, the target pool, and all 19 key item/script bindings pass.
5. Restart worldserver after importing the World item templates and script bindings. The Keystone Steward will then offer an initial Vortex Pinnacle +2 key to characters that do not already have a saved key.

The run controller is shared by all three maps. Boss completion is read from the Vortex Pinnacle instance script's existing three encounter slots; the final boss loot table is used as the reward-cache source. The Vortex Pinnacle is not enabled by the seed migration alone.

The item and NPC scripts are registered in the source. Legacy item 1007000 remains supported for migration. New keys use entries 1007001–1007019 for Blackrock Caverns, 1007020–1007038 for The Stonecore, and 1007039–1007057 for The Vortex Pinnacle, with one entry per level (+2..+20). Every entry reuses the same model/display fields cloned from item 28769 and carries a dungeon/level-specific server name ending in (Pars-WoW). The item script decodes the entry and validates it against the saved physical item GUID and character record. The Steward issues initial +2 keys, displays the current personal key, restores deleted keys, reforges depleted keys without resetting their level, and lets the owner claim a pending reward after returning online or freeing an inventory slot. Only the player who activates a Keystone receives progression: that player's key is upgraded or depleted, with a persistent claim queue if the owner is offline or has no free inventory slot. The other four players' keys are never changed by the run.

## Upgrade from an earlier Keystone schema

For an already-running pilot installation, after pulling the updated source, run `world/008_keystone_item_catalog.sql` on **world1** and `characters/007_keystone_catalog_level_cap.sql` on **characters1**. The World migration is repeatable and creates the 38 original server-side entries while retaining the legacy 1007000 item for migration. For Vortex Pinnacle, also run `world/012_vortex_pinnacle_keystone_items.sql` and the Character-side Vortex migrations described above. Restart worldserver after importing SQL so ObjectMgr reloads the item templates and item-script bindings.

If the original schema has already been installed and lacks newer safety columns/tables, back up **characters1** first. The legacy schema upgrades below now check `information_schema` before each column/index change, so they can be re-run safely after a partial earlier execution:

1. `characters/002_keystone_runtime_safety.sql`
2. `characters/003_keystone_item_run_lock.sql`
3. `characters/004_keystone_active_instance_guard.sql`
4. `characters/005_keystone_pilot_bosses.sql`

These legacy upgrade files are distinct from `characters/002_pilot_enemy_forces_and_config.sql`. Do not rerun `characters/001_keystone_schema.sql` as an upgrade and do not drop/recreate existing Keystone tables. After pulling this branch, a partially upgraded legacy database may run 002 then 003, followed by 004 and 005. The World-side item/NPC files target `world1`; the read-only audit targets `world1` and reads Character tables through explicit `characters1` references.

## Shared Keystone lockout and objective audit update

The shared run controller removes only temporary player/group Heroic binds for the current dungeon after a Keystone successfully starts. Existing permanent lockouts are never deleted. The existing InstanceScript save suppression and InstanceMap permanent-bind suppression remain active for the lifetime of the Keystone controller, including a depleted/failed run. This applies to Blackrock Caverns, The Stonecore, The Vortex Pinnacle, and future maps using the shared controller.

For a fresh objective review of the two current test dungeons, run `world/014_blackrock_vortex_objective_audit.sql` against **world1** after the relevant Character-side seed migrations. It is read-only and reports:
- Every Heroic database spawn, including its difficulty_entry variants and current boss/force classification.
- The configured Heroic Enemy Forces pool with base/variant matching.
- Each configured force entry and its live spawn coverage.
- Boss encounter slots, runtime boss entry coverage, and zero-based slot continuity.
- Heroic spawns not represented in either objective table for manual classification.

Do not bulk-add all unclassified rows: some are boss helpers, scripted actors, NPCs, or triggers. Genuine trash entries must be added to `keystone_creature_forces`; boss rows must use the exact encounter slot used by the instance script's `SetBossState` calls. The target percentage is meaningful only after the actual live pool and all runtime difficulty variants are reconciled. A clean SQL pool count alone does not replace an in-game kill-credit test.

## Blackrock Caverns boss credit and Lava Spout exclusion

Blackrock Caverns has a legacy encounter callback mismatch: its boss AIs call `InstanceScript::SetData` with creature entry IDs (39665, 39679, 39698, 39700, 39705), while the instance script originally handled only the separate `DATA_*_EVENT` values (0..4). The instance script now accepts both forms and routes them to encounter slots 0..4. Karsh Steelbender (39698) also now reports NOT_STARTED, IN_PROGRESS, and DONE; its original AI did not report encounter completion at all. These changes are required for the addon boss counter to advance from 0/5.

Entry 39842 is `NPC_LAVA_SPOUT_TRIGGER`, an invisible Karsh encounter effect. It is rejected by the shared Enemy Forces credit and Raging eligibility checks, and the cleanup migration removes any stale row from `keystone_creature_forces`.

After pulling this change, run `characters/010_blackrock_exclude_lava_spout_and_recalculate.sql` against **characters1**. It reads Heroic spawn rows from **world1**, removes entry 39842, and recalculates Blackrock's target as `CEIL(80% × live configured Heroic force pool)`. It prints the remaining pool, target, trigger exclusion check, and any configured entries with no Heroic spawn. If the pool remains 175, the correct 80% target remains 140; otherwise the SQL updates the target from your actual live database.

## Live Enemy Forces verification

The pilot seed was prepared from the spawn exports supplied during development. That does not prove that the live World database still has the same spawns.

- `world/001_pilot_creature_inventory.sql` is a broader read-only inventory for maps 645 and 725.
- `world/005_pilot_readiness_audit.sql` checks the exact seeded entries and calculates available forces as the sum of each live spawn's configured per-entry value.
- The configured thresholds are 140 for Blackrock Caverns and 223 for The Stonecore.
- Spawn count is never copied directly as an entry's force value. The runtime credits a configured value once per eligible database spawn GUID per run.

## Runtime recovery and reward safety

Startup recovery runs from `World.cpp` before instances are created. It marks stale COUNTDOWN/RUNNING/OVERTIME runs INTERRUPTED, releases physical key reservations, and clears active-instance guards. INTERRUPTED and FAILED runs do not receive completion rewards. Completion, key upgrade/depletion, best-run rows and active-instance release are handled through the repository's transactional completion path.

## Automated validation

The workflow `.github/workflows/keystone-sql.yml` validates the base Character DB schema and legacy upgrade chain on a disposable MySQL 5.7 service. It does not connect to the maintainer's live databases, validate the World DB seed against actual spawns, compile the C++ core, or test the client. The live audit/gate and VS2013 staging pass remain mandatory.


## Deployment database names

This repository's current Keystone SQL targets the live server schema names `characters1` and `world1`. Run the character migrations with `characters1` selected and the World audit with `world1` selected. Cross-database references in the audit/gate explicitly use these schema names.


## Add Keystone +11 through +15 equipment and rewards

For an existing installation with the +2..+10 equipment and reward cache already imported:

1. Build and deploy the source change that extends the reward lookup through +15.
2. Confirm the +10 item templates (entries 1108000-1108306), the +2 reward mappings, and the +6..+10 reward migration are present in `world1`.
3. Import `world/016_keystone_plus11_plus15_items_and_rewards.sql` into `world1`.
4. Restart `worldserver`.
5. Spawn the new equipment vendors with `.npc add 61010` through `.npc add 61014`.

The migration creates 307 items per tier. Item levels are +11=383, +12=386, +13=389, +14=392, and +15=395. Stats are recalculated from each original dungeon item at +15%, +17%, +19%, +21%, and +23% respectively (a two-percentage-point increase per tier over the original item). Original display IDs, item types, sockets, effects, and weapon delay are preserved.

Vendor entries: 61010 (+11), 61011 (+12), 61012 (+13), 61013 (+14), and 61014 (+15). The chest pools use gameobject loot IDs 16000099-16000153 and reference IDs 16001198-16001307. Each map/tier pool guarantees one random item and independently rolls a 50% second item. Normal Heroic boss loot tables are not modified.

The SQL ends with audits for item counts, map coverage, vendor stock, loot-pool rows, and reference grouping. Review those results before testing the chests in-game. The SQL has not been executed against the live database, and the source has not yet been compiled with VS2013.


## Extend Keystone +16 through +25 (final level cap)

For an existing installation with the +2..+15 reward system and the +2..+20 physical Keystone catalogue already installed:

1. Pull the branch `feature/keystone-plus16-plus25-cap` and compile/deploy the updated source. The item catalogue preserves every existing +2..+20 item entry and appends +21..+25 in entries 1007267-1007336.
2. Run `world/019_keystone_plus16_plus25_items_rewards.sql` against **world1**. It adds 307 equipment items per tier, vendors 61015-61024, +21..+25 physical keys for all 14 catalog dungeons, and 110 new reward-chest pools for the 11 supported reward dungeons.
3. Run `characters/009_keystone_level_25_cap.sql` against **characters1**. It sets the maximum Keystone level to exactly 25 for all 11 supported reward dungeons.
4. Restart `worldserver` so item templates, script bindings, and the updated C++ catalogue are loaded.
5. Spawn the equipment vendors with `.npc add 61015` through `.npc add 61024`. These NPC templates are cloned from the existing vendor template 61000; the migration does not place them automatically.
6. Review every verification result set emitted by the World migration. Each gear tier should have 307 items at its exact ItemLevel; each vendor should stock 307 items; there should be 110 map/tier mappings; and the outer-loot mismatch query should return no rows.
7. Test a +16 and +25 completion in-game, including opening the reward chest and checking the item level of every reward. Confirm that a successful +25 run cannot upgrade the key above +25.

| Keystone | ItemLevel | Stat bonus vs original item |
|---:|---:|---:|
| +16 | 400 | +25% |
| +17 | 405 | +27% |
| +18 | 410 | +29% |
| +19 | 415 | +31% |
| +20 | 420 | +33% |
| +21 | 425 | +34% |
| +22 | 430 | +36% |
| +23 | 435 | +37% |
| +24 | 440 | +42% |
| +25 | 450 | +47% |

Stat bonuses are calculated from each original source item, not compounded from rounded prior-tier values. The existing display IDs, item types, sockets, effects, and weapon delay are inherited from the +15 templates. The +16..+25 chest pools use gameobject loot IDs 16000154-16000263 and reference IDs 16001308-16001527. Each pool guarantees one random item and independently rolls a 50% second item. Existing +2..+15 chest pools are not rebuilt.


## Active Keystone Heroic re-entry safety and Steward controls

This follow-up branch is based on `feature/keystone-plus16-plus25-cap` and is intended to be tested together with the +16..+25 work.

### No Heroic lockout from a Keystone run

- The active instance map already bypasses normal instance binding and entry-count creation on reconnect. The follow-up also guards the lower-level `Player::BindToInstance` and `Group::BindToInstance` paths: while a Keystone run is active, new binds are transient in-memory routes only and are not written to `character_instance` or `group_instance`.
- Pre-existing permanent binds are not converted, overwritten, or deleted.
- Roster reconnects clear the normal instance-entry counter for that challenge instance.
- Completion, depletion, failure, and interruption continue to release temporary player/group routes and delete temporary instance rows. Existing Keystone run history and rewards remain persistent.
- The current group-leave rule remains unchanged: the run is depleted when at least three of the original five roster members are absent/disconnected. One or two members leaving does not by itself deplete the run. Dead players still count as present while inside.

### Keystone Steward daily dungeon reroll

Run `characters/010_keystone_steward_reroll_pricing_and_downgrade.sql` against `characters1`.

Per character, the daily counter resets on `CURDATE()`. The price for the next random dungeon change is:

| Change today | Price |
|---:|---:|
| First | Free |
| Second | 1,000 gold |
| Third | 5,000 gold |
| Fourth and later | 10,000 gold each |

The NPC checks the player's balance before changing the key, charges only after the new dungeon/key is verified, and increments the daily counter only after a successful change.

### Manual one-level downgrade

The Steward adds a separate option to lower the registered Keystone by exactly one level. It is unavailable during an active run and at the minimum +2 level. The physical item and `character_keystone` record are updated together; a failed verification restores the previous item entry. A manual downgrade clears the depleted flag so the newly lowered key can be used.

### Combined test sequence

1. Deploy and compile the complete branch (including PR #47's +16..+25 changes).
2. Run `world/019_keystone_plus16_plus25_items_rewards.sql` on `world1`.
3. Run `characters/009_keystone_level_25_cap.sql` and `characters/010_keystone_steward_reroll_pricing_and_downgrade.sql` on `characters1`.
4. Test a Keystone run with one player leaving and rejoining; repeat with two leaving; then test three or more leaving and confirm the run depletes without creating a Heroic lockout.
5. Test full group exit, owner exit, and completion/depletion; verify all five players can re-enter a fresh Heroic dungeon after the run is terminal.
6. At the Steward, test first/second/third/fourth rerolls (0/1,000/5,000/10,000 gold) and verify the counter resets the next calendar day.
7. Test downgrades +25→+24→+23 and confirm +2 cannot be lowered further.

No source compilation or live MySQL execution is claimed by this change; these are the required local validation steps.
