# Pars-WoW Keystone tiered reward cache

## Behavior

The completed Keystone chest (gameobject entry **900002**) now uses a dedicated loot pool selected by the instance map and the Keystone level that started the run. It no longer borrows the last boss's heroic creature loot table.

The starting key level is frozen when the run begins. If a timed +2 run upgrades the player's next key to +3 or +4, the current reward chest still drops the +2 item tier.

Each pool gives:
- One guaranteed random item.
- A 50% chance for a second random item.
- Both rolls are drawn from the same dungeon and tier pool. The 307 source items are all equippable, so the core's duplicate-item guard prevents the second roll from repeating the first.

Normal heroic boss loot tables are not modified.

## Source coverage

There are 307 original item templates. Each is mapped to one dungeon, then matched to its generated +2, +3, +4 and +5 entry, producing **1,228 reward item mappings** and **44 loot pools**.

| Dungeon | Map ID | Items per tier |
|---|---:|---:|
| Shadowfang Keep | 33 | 30 |
| The Deadmines | 36 | 30 |
| Zul'Aman | 568 | 36 |
| Throne of the Tides | 643 | 24 |
| Halls of Origination | 644 | 39 |
| Blackrock Caverns | 645 | 30 |
| The Vortex Pinnacle | 657 | 20 |
| Grim Batol | 670 | 25 |
| The Stonecore | 725 | 25 |
| Lost City of the Tol'vir | 755 | 24 |
| Well of Eternity | 939 | 24 |
| **Total** | | **307** |

## Import

1. Run exports/pars-wow-mythic-keystone-plus2-to-plus5-complete.sql against world1. This combined file installs the 1,228 items, four vendors, reward mapping, 44 loot templates, and chest template.
2. Build and deploy the source from branch feature/keystone-tiered-dungeon-reward-chest.
3. Restart worldserver so the gameobject_loot_template and reference_loot_template rows are loaded.

If the four item tiers have already been imported, run only sql/keystone/world/010_keystone_tiered_reward_cache.sql before deploying the source changes.

## Chest appearance

The chest clones the existing Cataclysm Greater Cache of the Aspects template (display ID 11020), with scale 2.25 and the name Pars-WoW Mythic Reward Cache.

## Verification

The standalone SQL outputs:
- Per-dungeon/per-tier item counts (each count must match the table above).
- Total reward item mapping count (expected 1,228).
- Chest template entry 900002 and its display ID.

The source changes have been reviewed statically but have not yet been compiled or tested on a live server.
