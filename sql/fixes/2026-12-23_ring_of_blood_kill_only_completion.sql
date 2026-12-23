-- Pars-WoW / WoWSource434
-- Ring of Blood: make boss kills the ONLY quest-completion objective.
-- This supersedes the earlier event-completion workaround.
-- Run on world1 after backing up quest_template and smart_scripts.

USE `world1`;

START TRANSACTION;

-- Each quest has exactly one kill objective. The Blue Brothers require both
-- Murkblood Twin summons (entry 18399), so the count remains 2.
UPDATE `quest_template`
SET
  `RequiredNpcOrGo1` = CASE `Id`
    WHEN 9962 THEN 18398
    WHEN 9967 THEN 18399
    WHEN 9970 THEN 18400
    WHEN 9972 THEN 18401
    WHEN 9973 THEN 18402
    WHEN 9977 THEN 18069
  END,
  `RequiredNpcOrGoCount1` = CASE WHEN `Id` = 9967 THEN 2 ELSE 1 END,
  `RequiredNpcOrGo2` = 0, `RequiredNpcOrGo3` = 0, `RequiredNpcOrGo4` = 0,
  `RequiredNpcOrGoCount2` = 0, `RequiredNpcOrGoCount3` = 0, `RequiredNpcOrGoCount4` = 0,

  -- Remove item, spell, source-item, currency and player-kill objectives.
  `RequiredSourceItemId1` = 0, `RequiredSourceItemId2` = 0,
  `RequiredSourceItemId3` = 0, `RequiredSourceItemId4` = 0,
  `RequiredSourceItemCount1` = 0, `RequiredSourceItemCount2` = 0,
  `RequiredSourceItemCount3` = 0, `RequiredSourceItemCount4` = 0,
  `RequiredItemId1` = 0, `RequiredItemId2` = 0,
  `RequiredItemId3` = 0, `RequiredItemId4` = 0,
  `RequiredItemId5` = 0, `RequiredItemId6` = 0,
  `RequiredItemCount1` = 0, `RequiredItemCount2` = 0,
  `RequiredItemCount3` = 0, `RequiredItemCount4` = 0,
  `RequiredItemCount5` = 0, `RequiredItemCount6` = 0,
  `RequiredSpell` = 0,
  `RequiredSpellCast1` = 0, `RequiredSpellCast2` = 0,
  `RequiredSpellCast3` = 0, `RequiredSpellCast4` = 0,
  `RequiredCurrencyId1` = 0, `RequiredCurrencyId2` = 0,
  `RequiredCurrencyId3` = 0, `RequiredCurrencyId4` = 0,
  `RequiredCurrencyCount1` = 0, `RequiredCurrencyCount2` = 0,
  `RequiredCurrencyCount3` = 0, `RequiredCurrencyCount4` = 0,
  `RequiredPlayerKills` = 0,

  -- 0x02 = QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT.
  -- Clear only that flag; retain all other special flags.
  `SpecialFlags` = (`SpecialFlags` & 253)
WHERE `Id` IN (9962, 9967, 9970, 9972, 9973, 9977);

-- Keep the native kill-credit action on each boss death.
-- This is the action that increments the quest's kill objective.
UPDATE `smart_scripts`
SET `action_type` = 33,
    `action_param1` = `entryorguid`,
    `action_param2` = 0, `action_param3` = 0,
    `action_param4` = 0, `action_param5` = 0, `action_param6` = 0,
    `target_type` = 0,
    `target_param1` = 0, `target_param2` = 0, `target_param3` = 0
WHERE `source_type` = 0 AND `event_type` = 6
  AND (
    (`entryorguid` = 18398 AND `id` = 1) OR
    (`entryorguid` = 18399 AND `id` = 4) OR
    (`entryorguid` = 18400 AND `id` = 5) OR
    (`entryorguid` = 18401 AND `id` = 3) OR
    (`entryorguid` = 18402 AND `id` = 5) OR
    (`entryorguid` = 18069 AND `id` = 14)
  );

-- Remove the extra area/event completion rows from the previous workaround.
-- The quests no longer require the Explored flag.
DELETE FROM `smart_scripts`
WHERE `source_type` = 0 AND `id` = 20
  AND `entryorguid` IN (18398, 18399, 18400, 18401, 18402, 18069);

-- Remove the instruction to speak to Wodin from the objective/completion text.
-- Wodin remains the reward turn-in NPC; visiting him is not a completion
-- objective and is only needed to collect the quest reward.
UPDATE `quest_template`
SET
  `Objectives` = CASE `Id`
    WHEN 9962 THEN 'Defeat Brokentoe.'
    WHEN 9967 THEN 'Defeat both Murkblood Twins.'
    WHEN 9970 THEN 'Defeat Rokdar the Sundered Lord.'
    WHEN 9972 THEN 'Defeat Skra\'gath.'
    WHEN 9973 THEN 'Defeat the Warmaul Champion.'
    WHEN 9977 THEN 'Defeat Mogor, Hero of the Warmaul.'
  END,
  `CompletedText` = CASE `Id`
    WHEN 9962 THEN 'Brokentoe has been defeated.'
    WHEN 9967 THEN 'Both Murkblood Twins have been defeated.'
    WHEN 9970 THEN 'Rokdar the Sundered Lord has been defeated.'
    WHEN 9972 THEN 'Skra\'gath has been defeated.'
    WHEN 9973 THEN 'The Warmaul Champion has been defeated.'
    WHEN 9977 THEN 'Mogor, Hero of the Warmaul, has been defeated.'
  END
WHERE `Id` IN (9962, 9967, 9970, 9972, 9973, 9977);

COMMIT;

-- Verification 1: SpecialFlags must no longer contain bit 0x02.
SELECT `Id`, `Title`, `Method`, `SpecialFlags`,
       `RequiredNpcOrGo1`, `RequiredNpcOrGoCount1`,
       `RequiredNpcOrGo2`, `RequiredNpcOrGoCount2`,
       `RequiredNpcOrGo3`, `RequiredNpcOrGoCount3`,
       `RequiredNpcOrGo4`, `RequiredNpcOrGoCount4`,
       `RequiredItemId1`, `RequiredSpellCast1`
FROM `quest_template`
WHERE `Id` IN (9962, 9967, 9970, 9972, 9973, 9977)
ORDER BY `Id`;

-- Verification 2: all six death actions must be kill-credit action 33.
SELECT `entryorguid`, `id`, `event_type`, `action_type`,
       `action_param1`, `target_type`, `comment`
FROM `smart_scripts`
WHERE `source_type` = 0 AND `event_type` = 6
  AND (
    (`entryorguid` = 18398 AND `id` = 1) OR
    (`entryorguid` = 18399 AND `id` = 4) OR
    (`entryorguid` = 18400 AND `id` = 5) OR
    (`entryorguid` = 18401 AND `id` = 3) OR
    (`entryorguid` = 18402 AND `id` = 5) OR
    (`entryorguid` = 18069 AND `id` = 14)
  )
ORDER BY `entryorguid`;

-- Verification 3: must return zero rows (no extra id=20 event handlers).
SELECT `entryorguid`, `id`, `action_type`, `action_param1`
FROM `smart_scripts`
WHERE `source_type` = 0 AND `id` = 20
  AND `entryorguid` IN (18398, 18399, 18400, 18401, 18402, 18069);
