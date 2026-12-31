# Keystone Sanguine Affix (+11)

## Runtime rules

- Enabled from Keystone level **+11** onward.
- A pool is created only after a normal, database-spawned trash creature is successfully credited for Enemy Forces.
- Boss deaths, temporary summons, pets, totems, triggers, critters, guards, and uncredited/duplicate kills do not create pools.
- Pool radius: **1.0 yard** (approximately one character-sized footprint).
- Pool lifetime: **180 seconds**.
- Tick interval: **1 second**.
- Players in the original Keystone roster who stand in a pool take **2% of maximum health** per tick as Shadow spell damage.
- Hostile, database-spawned non-boss dungeon creatures in the same instance that stand in a pool are healed for **5% of maximum health** per tick.
- Overlapping pools do not multiply damage/healing on the same target within a single tick.
- At most **50** pools are kept active; the oldest is removed when the cap is reached.
- Pools and their visual anchors are removed when the run completes, fails, or is interrupted.

## Selected legacy-boss visual

The visual is sent as a SpellVisualKit packet on an invisible trigger at the death location. The original spell is **not cast**, so its gameplay effects are never executed.

DBC chain verified from the uploaded Cataclysm 4.3.4 files:

- **Onyxia — Eruption:** Spell **17731**
- SpellVisual ID: **5043**
- SpellVisual cast kit: **4409**
- SpellVisualKit world-effect slot: **7714**

This is preferred because it uses a world-effect slot from an old raid-boss ground eruption, rather than a player/class animation. The actual effect model filename and its authored visual scale are stored in `SpellVisualEffectName.dbc`, which was not part of the supplied archive. Therefore the exact rendered shape/scale still requires an in-client visual check; the gameplay footprint is already constrained to a 1-yard radius.

## Audited alternatives

| Spell | Source | Visual chain | Assessment |
|---|---|---|---|
| **19695 — Inferno** | Baron Geddon, Molten Core | Visual 781; kits 844/845; world effects 5636/4274 | Useful fire-ground fallback, but the encounter ability is centered on the boss and may read as an aura rather than a corpse pool. |
| **29350 — Plague Cloud** | Loatheb, Naxxramas | Visual 7712; kits 805/221/6654; base effects 620/276/291 | Poison/plague atmosphere is promising, but cloud-like presentation may obscure the floor. |
| **26053 — Noxious Poison** | Princess Huhuran, Ahn'Qiraj | Visual 7464; kits 813/221; base effects 621/276 | Poison ground-effect candidate; exact model path is not present in the supplied DBC set. |
| **26607 — Blizzard** | Twin Emperors encounter data, Ahn'Qiraj | Visual 8787; area kits include 9370 | Persistent area candidate, but a frost patch is less thematically suitable for Sanguine. |
| **26102 — Sand Blast** | Ouro, Ahn'Qiraj | Visual 7431; kits 6468/6467/6469 | Rejected: cone/breath-style effect, not a compact ground pool. |
| **22539 — Shadow Flame** | Blackwing Lair | Visual 6559; kits 4451/5851/5870 | Rejected: dragon-breath/impact presentation, not a floor pool. |

No client DBC files are modified by this implementation.
