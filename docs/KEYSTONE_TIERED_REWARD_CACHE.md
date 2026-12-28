# Pars-WoW Keystone tiered reward cache

The Keystone reward cache must use a dedicated loot pool for the dungeon map and
the key level that started the run. It must not read the final Heroic boss's
normal creature loot table.

## Reward tiers

| Keystone | Reward item level | Pool range |
|---|---:|---:|
| +2 to +5 | Existing +2..+5 generated items | 16000000-16000043 |
| +6 | 368 | First tier in 16000044-16000098 |
| +7 | 373 | First tier in 16000044-16000098 |
| +8 | 375 | First tier in 16000044-16000098 |
| +9 | 377 | First tier in 16000044-16000098 |
| +10 | 380 | First tier in 16000044-16000098 |

There are 11 supported dungeons. Each dungeon/tier pair has its own gameobject
loot template. A cache roll guarantees one item and has a 50% chance to roll a
second item from the same map/tier pool. The outer gameobject loot rows must
have groupid=0 so the core resolves their negative reference IDs. The nested
reference rows use groupid=1 to choose one random item from that tier's pool.

## Import order (world1)

1. Ensure the existing +2..+5 generated item templates are imported.
2. Import `sql/keystone/world/010_keystone_tiered_reward_cache.sql`.
3. Ensure the +6..+10 item templates are imported (the consolidated +6..+10
   item installer creates entries 1104000-1108306).
4. Import `sql/keystone/world/011_keystone_reward_cache_plus6_plus10.sql`.
5. Import `sql/keystone/world/015_keystone_reward_reference_group_fix.sql`.
6. Rebuild the core and restart worldserver.

The reward SQL uses separate INSERT statements for the two +6..+10 reference
pools, avoiding MySQL 5.7's "Can't reopen table" limitation with temporary
tables. The +6..+10 installer also writes the outer reference rows as
ungrouped rolls; migration 015 repairs already-imported +2..+10 pools.

These SQL migrations only create or rebuild reserved Keystone cache loot IDs
and the dedicated reward mapping tables. Normal Heroic boss creature loot
tables are not edited.

## Source behavior

At Keystone activation, the run controller freezes the cache loot-template ID
from the original dungeon map and original key level. If the run upgrades the
player's next key, the completed run still receives the tier it started with.
The cache is spawned only when that exact map/tier gameobject loot pool exists.
Opening entry 900002 reads from `LootTemplates_Gameobject`, never from
`LootTemplates_Creature`. The outer loot rows are ungrouped reference rolls;
their nested reference templates select a random tier item. This distinction
is required by this core's `LootTemplate::Process` implementation.

## Depletion progression

When a timed run expires and completes in overtime, or a forced interruption
depletes the run, the activating player's key loses exactly one level. The
minimum level is +2: +2 remains +2, +3 becomes +2, +4 becomes +3, and +10
becomes +9. The physical key item and `character_keystone` row are updated
together; if the owner is offline, the downgraded key is queued for the
Keystone Steward. Other party members' keys are never changed.

## Verification

After importing the SQL, run:

```sql
USE world1;

SELECT keystone_level, COUNT(*) AS item_count,
       MIN(ItemLevel) AS min_item_level, MAX(ItemLevel) AS max_item_level
FROM keystone_dungeon_reward_item r
JOIN item_template i ON i.entry = r.item_entry
WHERE keystone_level BETWEEN 6 AND 10
GROUP BY keystone_level
ORDER BY keystone_level;

SELECT COUNT(*) AS plus6_to_plus10_pools
FROM keystone_dungeon_reward_loot_map
WHERE keystone_level BETWEEN 6 AND 10;

SELECT map_id, keystone_level, loot_template_id
FROM keystone_dungeon_reward_loot_map
WHERE keystone_level BETWEEN 6 AND 10
ORDER BY map_id, keystone_level;
```

Expected pool count: 55. Expected item levels: +6=368, +7=373, +8=375,
+9=377, +10=380. Each map/tier pool should contain its dungeon's generated
items only.

## Runtime test

Complete one +10 run in a supported dungeon, open the cache, and verify every
item offered is from that dungeon's +10 pool and has ItemLevel 380. Repeat at
+6 through +9 to verify the corresponding tier. Also confirm ordinary Heroic
boss loot remains unchanged.
