-- Pars-WoW / world1: verified corrections from batch 1 follow-up audit.
-- Idempotent: only OR QUEST_FLAGS_UNAVAILABLE (0x4000); preserve all other bits.
-- Verified as unavailable / beta-only / explicit test content:
-- 9260: Scourge Invasion quest no longer available.
-- 14319: Gilneas quest did not make it out of the Cataclysm beta.
-- 24444,24445,24446,24447: Tauren class quest variants no longer available.
-- 24485: Tauren Paladin quest did not make it out of the Cataclysm beta.
-- 24460,24462: explicit Paul's Test Questgiver test quests.
-- References:
-- https://www.wowhead.com/quest=9260/investigate-the-scourge-of-stormwind
-- https://www.wowhead.com/quest=14319/further-treatment
-- https://www.wowhead.com/quest=24444/the-captured-shaman
-- https://www.wowhead.com/quest=24445/the-captured-druid
-- https://www.wowhead.com/quest=24446/the-captured-sunwalker
-- https://www.wowhead.com/quest=24447/the-captured-seer
-- https://warcraft.wiki.gg/wiki/Seal_of_Righteousness_(quest)
-- https://www.wowhead.com/quest=24460/out-of-order
-- https://www.wowhead.com/quest=24462/operation-item-get
UPDATE quest_template
SET Flags = Flags | 16384
WHERE Id IN (9260,14319,24444,24445,24446,24447,24460,24462,24485)
  AND (Flags & 16384) = 0;

-- These Welcome! quests start from their existing SourceItemId.
-- Their valid turn-in NPCs are present in creature_template and creature,
-- but the creature_involvedrelation rows were missing.
INSERT IGNORE INTO creature_involvedrelation (id, quest) VALUES
(11940,5805), -- Merissa Stilwell
(11942,5842), -- Orenthil Whisperwind
(11944,5844), -- Vorn Skyseer
(11945,5847); -- Claire Willower

-- Verification
SELECT Id, Level, Flags, Title FROM quest_template
WHERE Id IN (9260,14319,24444,24445,24446,24447,24460,24462,24485)
ORDER BY Level, Id;
SELECT id, quest FROM creature_involvedrelation
WHERE (id,quest) IN ((11940,5805),(11942,5842),(11944,5844),(11945,5847));
