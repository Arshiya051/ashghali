# Keystone Cataclysm SQL import order

These scripts are migrations for the live databases. The `sql/w1` and `sql/ch1`
directories are uploaded database snapshots used for auditing; **do not import
those snapshot dumps as migrations**.

## Required order

1. Apply the core Keystone character-database migrations `001` through `010`
   in `sql/keystone/characters/` in numeric order.
2. Apply `keystone_all_cata_dungeon_items.sql` from this directory. It creates
   the 14-dungeon, +2..+20 item catalogue and inserts missing dungeon config
   rows as disabled. Existing item/config rows are preserved.
3. Apply the live-spawn objective files in this directory:
   - `keystone_shadowfang_keep_objectives.sql` (map 33)
   - `keystone_deadmines_objectives.sql` (map 36; sparse boss-state IDs)
   - `keystone_zulaman_objectives.sql` (map 568)
   - `keystone_throne_of_the_tides_objectives.sql` (map 643)
   - `keystone_halls_of_origination_objectives.sql` (map 644)
   - `keystone_grim_batol_objectives.sql` (map 670)
   - `keystone_lost_city_objectives.sql` (map 755)
   - `keystone_well_of_eternity_objectives.sql` (map 939)
4. Apply `sql/keystone/characters/011_vortex_pinnacle_live_spawn_correction.sql`
   after the core Keystone migrations and item catalogue. It removes the
   unspawned Vortex objective entry and reruns the Vortex readiness gate.
5. Run `keystone_all_cata_dungeons_readiness_audit.sql` to review the resulting
   configuration, item bindings, boss templates, and live spawn coverage.

The existing Blackrock Caverns target is recalculated by
`010_blackrock_exclude_lava_spout_and_recalculate.sql` using the current
`world1` spawn data (the uploaded snapshot gives a target of 135, rather than
the stale 140 in the older characters snapshot).

## Objective readiness

The objective seed files recalculate each dungeon's Enemy Forces target from
its live Heroic spawn inventory and only set `enabled=1` if the required
instance script, boss/objective rows, live force spawns, and all 19 item
bindings are present. If the item catalogue has not been applied first, a map
remains disabled; rerun that map's objective file after the item catalogue.

The following catalogue maps intentionally remain disabled until their own
objective audit is complete:

- Zul'Gurub (859)
- End Time (938) — requires an alternate-boss route mapping because only one
  of the Echo of Jaina/Baine/Sylvanas encounters is selected in a run.
- Hour of Twilight (940)

No SQL migration can replace a VS2013 build and in-game validation. The new
maps should be tested in a local build before enabling them on the live realm.
