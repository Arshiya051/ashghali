# Keystone Pilot — Item DB2 audit (Cataclysm 4.3.4.15595)

## Uploaded files inspected

The uploaded `item.zip` contains five WDB2 tables, all stamped with client build **15595**:

| File | Records | Fields | Record size | String block |
|---|---:|---:|---:|---:|
| `Item.db2` | 64,775 | 8 | 32 | 1 |
| `ItemCurrencyCost.db2` | 14,246 | 2 | 8 | 1 |
| `ItemExtendedCost.db2` | 1,805 | 31 | 124 | 1 |
| `Item-sparse.db2` | 54,086 | 133 | 532 | 1,586,137 |
| `KeyChain.db2` | 4 | 33 | 36 | 1 |

All five headers identify WDB2 build 15595. This matches the Cataclysm 4.3.4.15595 client targeted by this repository.

## Existing Keystone item candidate

The uploaded `Item.db2` contains this exact row:

| Field | Value |
|---|---:|
| Item ID | **28769** |
| Class | 12 (Quest) |
| Subclass | 0 |
| Display ID | **40053** |
| Inventory type | 0 |
| Sheath | 0 |

The `Item-sparse.db2` string block contains the localized item name **The Keystone**. This gives the pilot a real client-known item entry and display instead of inventing an item ID that the 4.3.4 client cannot resolve.

External historical item references also identify entry 28769 as “The Keystone”; the uploaded DB2 row is the authoritative client-build check for this repository.

## Integration decision

- Candidate server binding: item entry **28769**.
- Existing script name: `item_keystone_pilot`.
- Bind only through `world.item_script_names`; do not overwrite unrelated item templates or invent a new DB2 row.
- The item is a Quest-class item in the client data. The live readiness audit checks the matching World DB template for bind-on-pickup and at least one client use spell, because the item script intercepts the item-use request. Before production distribution, test right-click activation and inventory behavior on the actual 4.3.4 client. If the readiness gate fails this check, do not enable the pilot with entry 28769.
- The server-side per-character `character_keystone` record remains mandatory. Possessing item 28769 alone must not authorize a run.
- A grant flow must create the physical item first, then register its actual item GUID and selected map in `character_keystone`. If either step fails, roll back/remove the item; never leave an unregistered key in inventory.

## Important boundaries

The Item DB2 files do not contain the live World database's creature spawn inventory for maps 645 and 725. They therefore cannot establish eligible trash entries, force weights, or the percentage target. Those values must be derived from the actual `world.creature` and `world.creature_template` rows, then checked against the instance scripts and tested in-game.

Likewise, Item DB2 does not provide NPC spawn coordinates or a live NPC template. The NPC grant script and its World DB spawn are separate server-side deliverables.

No dungeon is enabled by this audit. The pilot seed keeps maps disabled until the live readiness audit and activation gate pass. No NPC world spawn is created automatically.
