# Batch 1 (500 pending quests) — structural screening

Scope: the 453 rows still marked `REQUIRES_FULL_AUDIT` after the initial placeholder pass. This is a structural SQL cross-check, not a claim that every quest has been runtime-tested in a 4.3.4 client.

## Results

| Check | Result |
|---|---:|
| Quest rows structurally scanned | 453 |
| Required NPC/GO objective templates missing | 0 |
| Objective references with an existing template but no static spawn row | 42 |
| Required/source item template references missing | 0 |
| PrevQuestId references not found | 0 |
| NextQuestId references not found | 0 |
| NextQuestIdChain references not found | 0 |
| RewardXPId outside core-supported 0–9 range | 0 |
| Missing quest_poi headers | 20 |
| No conventional start evidence (relation/source item/source spell/start script) | 17 |
| No conventional end evidence (involved relation or auto-complete Method) | 24 |

## Interpretation

- **42 objective references without a static spawn are not automatically broken.** Some objectives are triggered by summons, events, phases, area triggers, or scripts. These need per-quest investigation before adding spawns.
- **17 apparent start gaps and 24 apparent turn-in gaps are candidates, not proven defects.** Some quests auto-start or use event/script/item paths.
- Four item-started `Welcome!` quests had valid, spawned turn-in NPCs but lacked `creature_involvedrelation` rows. The follow-up SQL migration adds:
  - 5805 → Merissa Stilwell (11940)
  - 5842 → Orenthil Whisperwind (11942)
  - 5844 → Vorn Skyseer (11944)
  - 5847 → Claire Willower (11945)
- No required item-template or objective-template references were missing in this scan.
- POI absence alone is not a defect where the quest has no map objective/marker requirement.

## Confirmed unavailable/test records added in this follow-up

9260, 14319, 24444, 24445, 24446, 24447, 24460, 24462, 24485.

The SQL uses `Flags = Flags | 16384`, preserving all existing quest flag bits. See `sql/fixes/2026-12-22_quest_level_01_60_batch_01_followup_audit.sql`.

## Still requiring deeper review

The next pass must inspect the 42 no-static-spawn objectives, the 17/24 relation candidates, quest-item source/drop links, POI coordinates, phase conditions, SmartAI/script/event references, and actual player visibility. Do not invent spawn coordinates or blindly add relations based only on these screening counts.
