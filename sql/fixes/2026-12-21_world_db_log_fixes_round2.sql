-- Pars-WoW / WoWSource434_V10
-- Second-pass repairs for the 2026-12-21 DBErrors.log audit.
-- Run AFTER 2026-12-21_world_db_log_fixes.sql.
-- Target: MySQL 5.7 / world1.
-- Back up world1 before applying. Safe to re-run.

USE `world1`;

-- ---------------------------------------------------------------------------
-- 1) Remove AI/script names from difficulty-only creature templates.
--
-- The core explicitly uses the base template's AIName/ScriptName for a
-- difficulty entry. In this snapshot 2,137 linked difficulty-only templates
-- have non-empty AIName or ScriptName but are not directly spawned.
-- Clearing these ignored fields removes the startup warnings without
-- changing the AI of any directly spawned creature.
-- ---------------------------------------------------------------------------

UPDATE `creature_template` AS diff
JOIN (
    SELECT `difficulty_entry_1` AS `entry`
    FROM `creature_template`
    WHERE `difficulty_entry_1` <> 0
    UNION
    SELECT `difficulty_entry_2` AS `entry`
    FROM `creature_template`
    WHERE `difficulty_entry_2` <> 0
    UNION
    SELECT `difficulty_entry_3` AS `entry`
    FROM `creature_template`
    WHERE `difficulty_entry_3` <> 0
) AS linked ON linked.`entry` = diff.`entry`
LEFT JOIN `creature` AS spawn ON spawn.`id` = diff.`entry`
SET diff.`AIName` = '', diff.`ScriptName` = ''
WHERE spawn.`guid` IS NULL
  AND (diff.`AIName` <> '' OR diff.`ScriptName` <> '');

-- ---------------------------------------------------------------------------
-- 2) Remove SmartAI rows for two entries that have no creature template,
-- spawn, or difficulty-template reference in this world snapshot.
-- These rows can never be loaded by this database.
-- ---------------------------------------------------------------------------

DELETE ss
FROM `smart_scripts` AS ss
LEFT JOIN `creature_template` AS ct ON ct.`entry` = ss.`entryorguid`
LEFT JOIN `creature` AS c ON c.`id` = ss.`entryorguid`
WHERE ss.`entryorguid` IN (53891, 56162)
  AND ss.`source_type` = 0
  AND ct.`entry` IS NULL
  AND c.`guid` IS NULL;

-- ---------------------------------------------------------------------------
-- 3) Correct three broken SmartAI link targets.
-- 19255 and 5716 point to link event 1, but no event 1 exists.
-- 23196's health event should link to its existing linked event id 5.
-- ---------------------------------------------------------------------------

UPDATE `smart_scripts`
SET `link` = 0
WHERE (`entryorguid` = 19255 AND `source_type` = 0 AND `id` = 0 AND `link` = 1)
   OR (`entryorguid` = 5716 AND `source_type` = 2 AND `id` = 0 AND `link` = 1);

UPDATE `smart_scripts`
SET `link` = 5
WHERE `entryorguid` = 23196
  AND `source_type` = 0
  AND `id` = 4
  AND `link` = 1
  AND EXISTS (
      SELECT 1
      FROM `smart_scripts` AS linked
      WHERE linked.`entryorguid` = 23196
        AND linked.`source_type` = 0
        AND linked.`id` = 5
        AND linked.`event_type` = 61
  );

-- ---------------------------------------------------------------------------
-- 4) Remove invalid ConditionType=0 RAID CLOSED placeholder rows.
-- The core rejects ConditionType 0. These rows currently do not implement
-- raid lockouts or messages; removing them only removes invalid conditions.
-- A real RAID CLOSED feature requires a valid condition/core implementation.
-- ---------------------------------------------------------------------------

DELETE FROM `conditions`
WHERE `SourceTypeOrReferenceId` = 4
  AND `SourceGroup` = 0
  AND `SourceEntry` IN (6606, 6452, 6607, 6453, 6826, 6660, 6926,
                         6925, 7050, 7049, 7048, 6663, 6662)
  AND `ConditionTypeOrReference` = 0
  AND `Comment` LIKE '%RAID CLOSED%';

-- ---------------------------------------------------------------------------
-- 5) Fix spawn movement types where the template is stationary and no
-- waypoint path exists. These spawns were incorrectly set to MovementType=2.
-- The two template-level overrides (Kinelory and Molten Lord) are also reset
-- to the upstream 4.3.4 static-template behavior.
-- Panicked Citizens are deliberately excluded: migration #1 attaches their
-- existing waypoint paths and they must keep MovementType=2.
-- ---------------------------------------------------------------------------

UPDATE `creature_template`
SET `MovementType` = 0
WHERE `entry` IN (2713, 53115)
  AND `MovementType` = 2;

UPDATE `creature`
SET `MovementType` = 0
WHERE `id` IN (2713, 25324, 26841, 34867, 37216, 53115)
  AND `MovementType` = 2;

-- ---------------------------------------------------------------------------
-- 6) Persist quest flags that the core repairs or warns about at load time.
--
-- 4.3.4 level cap is 85. Quests with MinLevel below 0 or above 85 are marked
-- unavailable instead of being offered as impossible quests.
-- Daily quests receive the repeatable SpecialFlags bit that the core adds.
-- ---------------------------------------------------------------------------

UPDATE `quest_template`
SET `Flags` = `Flags` | 16384
WHERE (`MinLevel` < 0 OR `MinLevel` > 85)
  AND (`Flags` & 16384) = 0;

UPDATE `quest_template`
SET `SpecialFlags` = `SpecialFlags` | 1
WHERE (`Flags` & 4096) <> 0
  AND (`SpecialFlags` & 1) = 0;

-- Quest 13649 has no RewardItemId1 but a non-zero RewardItemCount1.
UPDATE `quest_template`
SET `RewardItemCount1` = 0
WHERE `ID` = 13649
  AND `RewardItemId1` = 0
  AND `RewardItemCount1` = 10;

-- ---------------------------------------------------------------------------
-- 7) Clear NPC flags whose required data is absent.
-- The core removes these flags at load time anyway.
-- ---------------------------------------------------------------------------

UPDATE `creature_template` AS ct
SET ct.`npcflag` = ct.`npcflag` & ~16777216
WHERE ct.`entry` IN (43337, 43338)
  AND (ct.`npcflag` & 16777216) <> 0
  AND NOT EXISTS (
      SELECT 1
      FROM `npc_spellclick_spells` AS sc
      WHERE sc.`npc_entry` = ct.`entry`
  );

-- Custom Pars-WoW Keystone Item Tester has vendor flag but no vendor items.
UPDATE `creature_template` AS ct
SET ct.`npcflag` = ct.`npcflag` & ~128
WHERE ct.`entry` = 81000
  AND (ct.`npcflag` & 128) <> 0
  AND NOT EXISTS (
      SELECT 1
      FROM `npc_vendor` AS nv
      WHERE nv.`entry` = ct.`entry`
  );

-- ---------------------------------------------------------------------------
-- 8) Remove one unusable reference-loot item row.
-- Item 56287 is absent from item_template, so the core skips it. Removing
-- this exact row does not remove a currently obtainable item.
-- ---------------------------------------------------------------------------

DELETE FROM `reference_loot_template`
WHERE `entry` = 50001
  AND `item` = 56287
  AND `mincountOrRef` = 1
  AND NOT EXISTS (
      SELECT 1 FROM `item_template` AS it WHERE it.`entry` = 56287
  );

-- ---------------------------------------------------------------------------
-- 9) Restore known-good 4.3.4 creature dialogue data.
-- Source: TrinityCore/TDB_4.3.4_NLU, commit
-- bff0679aa46b2dc0a305a88e66cafa60eb27c1ec
-- ---------------------------------------------------------------------------

DELETE FROM `creature_text`
WHERE `entry` IN (17975, 17976);

INSERT INTO `creature_text`
(`entry`, `groupid`, `id`, `text`, `type`, `language`, `probability`,
 `emote`, `duration`, `sound`, `comment`)
VALUES
(17975,0,0,'What are you doing? These specimens are very delicate!',14,0,100,0,0,11144,'High Botanist Freywinn - Aggro Say'),
(17975,1,0,'Your lifecycle is now concluded!',14,0,100,0,0,11145,'High Botanist Freywinn - Kill Plant as Bloodelf Say'),
(17975,1,1,'You will feed the worms.',14,0,100,0,0,11146,'High Botanist Freywinn - Shapeshifting Say'),
(17975,2,0,'Endorel aluminor!',14,0,100,0,0,11147,'High Botanist Freywinn - Shapeshifting Say'),
(17975,3,0,'Nature bends to my will!',14,0,100,0,0,11148,'High Botanist Freywinn - Summoning Plants Say'),
(17975,4,0,'The specimens... must be... preserved.',14,0,100,0,0,11149,'High Botanist Freywinn - Death Say'),
(17975,5,0,'...thorny vines...mumble...ouch!',12,0,100,0,0,0,'High Botanist Freywinn - OOC Random Say'),
(17975,5,1,'...mumble mumble...',12,0,100,0,0,0,'High Botanist Freywinn - OOC Random Say'),
(17975,5,2,'...mumble...Petals of Fire...mumble...',12,0,100,0,0,0,'High Botanist Freywinn - OOC Random Say'),
(17975,5,3,'...with the right mixture, perhaps...',12,0,100,0,0,0,'High Botanist Freywinn - OOC Random Say'),
(17976,0,0,'Step forward! I will see that you are properly welcomed.',14,0,100,0,0,11071,'Commander Sarannis - On Aggro Say'),
(17976,1,0,'Oh stop your whimpering.',14,0,100,0,0,11072,'Commander Sarannis - On Player Death Say'),
(17976,1,1,'Mission accomplished.',14,0,100,0,0,11073,'Commander Sarannis - On Player Death Say'),
(17976,2,0,'You are no longer dealing with some underling.',14,0,100,0,0,11076,'Commander Sarannis - On Cast Arcane Resonance Say'),
(17976,3,0,'Band''or shorel''aran!',14,0,100,0,0,11077,'Commander Sarannis - On Cast Arcane Devastation Say'),
(17976,4,0,'%s calls for reinforcements.',16,0,100,0,0,0,'Commander Sarannis - On HP@50% Summon emote'),
(17976,5,0,'Guards! Come and kill these intruders!',14,0,100,0,0,11078,'Commander Sarannis - On HP@50% Summon Say'),
(17976,6,0,'I have not yet... begun to...',14,0,100,0,0,11079,'Commander Sarannis - On Death Say');

-- Heroic variants use the same dialogue as their normal encounter templates.
INSERT INTO `creature_text`
(`entry`, `groupid`, `id`, `text`, `type`, `language`, `probability`,
 `emote`, `duration`, `sound`, `comment`)
SELECT
    49654, src.`groupid`, src.`id`, src.`text`, src.`type`, src.`language`,
    src.`probability`, src.`emote`, src.`duration`, src.`sound`, src.`comment`
FROM `creature_text` AS src
WHERE src.`entry` = 42188
  AND NOT EXISTS (
      SELECT 1 FROM `creature_text` AS dst
      WHERE dst.`entry` = 49654
        AND dst.`groupid` = src.`groupid`
        AND dst.`id` = src.`id`
  );

INSERT INTO `creature_text`
(`entry`, `groupid`, `id`, `text`, `type`, `language`, `probability`,
 `emote`, `duration`, `sound`, `comment`)
SELECT
    49624, src.`groupid`, src.`id`, src.`text`, src.`type`, src.`language`,
    src.`probability`, src.`emote`, src.`duration`, src.`sound`, src.`comment`
FROM `creature_text` AS src
WHERE src.`entry` = 42333
  AND src.`groupid` = 3
  AND NOT EXISTS (
      SELECT 1 FROM `creature_text` AS dst
      WHERE dst.`entry` = 49624
        AND dst.`groupid` = src.`groupid`
        AND dst.`id` = src.`id`
  );

-- ---------------------------------------------------------------------------
-- Verification queries. Expected: zero rows / zero counts unless noted.
-- ---------------------------------------------------------------------------

SELECT 'difficulty variants still carrying ignored AI fields' AS check_name,
       COUNT(*) AS remaining
FROM `creature_template` AS diff
JOIN (
    SELECT `difficulty_entry_1` AS `entry` FROM `creature_template` WHERE `difficulty_entry_1` <> 0
    UNION
    SELECT `difficulty_entry_2` AS `entry` FROM `creature_template` WHERE `difficulty_entry_2` <> 0
    UNION
    SELECT `difficulty_entry_3` AS `entry` FROM `creature_template` WHERE `difficulty_entry_3` <> 0
) AS linked ON linked.`entry` = diff.`entry`
LEFT JOIN `creature` AS spawn ON spawn.`id` = diff.`entry`
WHERE spawn.`guid` IS NULL
  AND (diff.`AIName` <> '' OR diff.`ScriptName` <> '');

SELECT 'orphan SmartAI rows' AS check_name, COUNT(*) AS remaining
FROM `smart_scripts` AS ss
LEFT JOIN `creature_template` AS ct ON ct.`entry` = ss.`entryorguid`
LEFT JOIN `creature` AS c ON c.`id` = ss.`entryorguid`
WHERE ss.`entryorguid` IN (53891, 56162)
  AND ss.`source_type` = 0
  AND ct.`entry` IS NULL
  AND c.`guid` IS NULL;

SELECT 'invalid RAID CLOSED conditions' AS check_name, COUNT(*) AS remaining
FROM `conditions`
WHERE `SourceTypeOrReferenceId` = 4
  AND `SourceGroup` = 0
  AND `SourceEntry` IN (6606,6452,6607,6453,6826,6660,6926,6925,7050,7049,7048,6663,6662)
  AND `ConditionTypeOrReference` = 0
  AND `Comment` LIKE '%RAID CLOSED%';

SELECT 'impossible-level quests not marked unavailable' AS check_name, COUNT(*) AS remaining
FROM `quest_template`
WHERE (`MinLevel` < 0 OR `MinLevel` > 85)
  AND (`Flags` & 16384) = 0;

SELECT 'daily quests missing repeatable SpecialFlag' AS check_name, COUNT(*) AS remaining
FROM `quest_template`
WHERE (`Flags` & 4096) <> 0
  AND (`SpecialFlags` & 1) = 0;

SELECT 'invalid NPC spellclick flag' AS check_name, `entry`, `npcflag`
FROM `creature_template`
WHERE `entry` IN (43337,43338)
  AND (`npcflag` & 16777216) <> 0;

SELECT 'invalid vendor flag' AS check_name, `entry`, `npcflag`
FROM `creature_template`
WHERE `entry` = 81000
  AND (`npcflag` & 128) <> 0;

SELECT 'missing reference-loot item 56287' AS check_name, COUNT(*) AS remaining
FROM `reference_loot_template`
WHERE `entry` = 50001 AND `item` = 56287;

SELECT 'remaining pathless spawns in repaired groups' AS check_name,
       `guid`, `id`, `MovementType`
FROM `creature`
WHERE `id` IN (2713,25324,26841,34867,37216,53115)
  AND `MovementType` = 2;

SELECT 'missing Freywinn/Sarannis dialogue groups' AS check_name,
       `entry`, `groupid`
FROM `creature_text`
WHERE (`entry` = 17975 AND `groupid` NOT IN (0,1,2,3,4,5))
   OR (`entry` = 17976 AND `groupid` NOT IN (0,1,2,3,4,5,6));
