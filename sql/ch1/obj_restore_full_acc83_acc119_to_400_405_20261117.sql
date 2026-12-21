/*
SQLyog Ultimate v13.2.1 (64 bit)
MySQL - 5.7.40 : Database - characters1
*********************************************************************
*/

/*!40101 SET NAMES utf8 */;

/*!40101 SET SQL_MODE=''*/;

/*!40014 SET @OLD_UNIQUE_CHECKS=@@UNIQUE_CHECKS, UNIQUE_CHECKS=0 */;
/*!40014 SET @OLD_FOREIGN_KEY_CHECKS=@@FOREIGN_KEY_CHECKS, FOREIGN_KEY_CHECKS=0 */;
/*!40101 SET @OLD_SQL_MODE=@@SQL_MODE, SQL_MODE='NO_AUTO_VALUE_ON_ZERO' */;
/*!40111 SET @OLD_SQL_NOTES=@@SQL_NOTES, SQL_NOTES=0 */;
CREATE DATABASE /*!32312 IF NOT EXISTS*/`characters1` /*!40100 DEFAULT CHARACTER SET latin1 */;

USE `characters1`;

/* Procedure structure for procedure `restore_full_acc83_acc119_to_400_405_20261117` */

/*!50003 DROP PROCEDURE IF EXISTS  `restore_full_acc83_acc119_to_400_405_20261117` */;

DELIMITER $$

/*!50003 CREATE DEFINER=`root`@`localhost` PROCEDURE `restore_full_acc83_acc119_to_400_405_20261117`()
BEGIN
  DECLARE EXIT HANDLER FOR SQLEXCEPTION
  BEGIN
    ROLLBACK;
    RESIGNAL;
  END;
  START TRANSACTION;
  -- Confirm every staged source table is complete before touching permanent data.
  IF (SELECT COUNT(*) FROM `tmp_src_character_account_data`) <> 17 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_character_account_data; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_character_achievement`) <> 327 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_character_achievement; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_character_achievement_progress`) <> 3019 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_character_achievement_progress; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_character_action`) <> 329 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_character_action; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_character_arena_1v1`) <> 3 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_character_arena_1v1; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_character_arena_stats`) <> 3 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_character_arena_stats; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_character_aura`) <> 17 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_character_aura; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_character_battleground_data`) <> 6 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_character_battleground_data; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_character_cuf_profiles`) <> 6 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_character_cuf_profiles; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_character_currency`) <> 28 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_character_currency; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_character_equipmentsets`) <> 2 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_character_equipmentsets; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_character_glyphs`) <> 10 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_character_glyphs; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_character_guild_reputation`) <> 6 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_character_guild_reputation; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_character_homebind`) <> 6 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_character_homebind; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_character_inventory`) <> 429 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_character_inventory; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_character_pet`) <> 11 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_character_pet; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_character_queststatus`) <> 17 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_character_queststatus; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_character_queststatus_rewarded`) <> 202 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_character_queststatus_rewarded; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_character_queststatus_seasonal`) <> 5 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_character_queststatus_seasonal; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_character_reputation`) <> 738 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_character_reputation; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_character_skills`) <> 130 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_character_skills; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_character_social`) <> 26 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_character_social; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_character_spell`) <> 2046 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_character_spell; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_character_spell_cooldown`) <> 3 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_character_spell_cooldown; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_character_talent`) <> 199 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_character_talent; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_characters`) <> 6 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_characters; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_src_item_instance`) <> 429 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_src_item_instance; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_restore_char_map_83119`) <> 6 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_restore_char_map_83119; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_restore_item_map_83119`) <> 429 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_restore_item_map_83119; nothing was changed.';
  END IF;
  IF (SELECT COUNT(*) FROM `tmp_restore_pet_map_83119`) <> 11 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Staging data count mismatch in tmp_restore_pet_map_83119; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `tmp_src_character_inventory` i LEFT JOIN `tmp_restore_item_map_83119` m ON m.`old_guid`=i.`item` WHERE m.`old_guid` IS NULL) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='At least one inventory item is missing from the item GUID map; nothing was changed.';
  END IF;
  -- Hard safety checks: never overwrite a live character or an existing character name.
  IF EXISTS (SELECT 1 FROM `characters` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='One or more new character GUIDs 400-405 are already occupied; nothing was changed.';
  END IF;
  -- Also reject orphaned child rows already using the proposed new character GUIDs.
  IF EXISTS (SELECT 1 FROM `character_account_data` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_achievement` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_achievement_progress` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_action` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_arena_1v1` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_arena_stats` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_aura` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_banned` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_battleground_data` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_battleground_random` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_cuf_profiles` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_currency` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_currency_weekcap` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_current_artifacts` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_declinedname` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_digsites` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_equipmentsets` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_gifts` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_glyphs` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_guild_reputation` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_homebind` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_instance` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_inventory` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_queststatus` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_queststatus_daily` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_queststatus_monthly` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_queststatus_rewarded` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_queststatus_seasonal` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_queststatus_weekly` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_reputation` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_skills` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_social` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_spell` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_spell_cooldown` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_stats` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_talent` WHERE `guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing child rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_pet` WHERE `owner` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing related rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_pet_declinedname` WHERE `owner` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing related rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_void_storage` WHERE `playerGuid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing related rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `character_bug_submission` WHERE `playerId` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing related rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `item_instance` WHERE `owner_guid` IN (400,401,402,403,404,405)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing related rows already use new character GUIDs 400-405; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `characters` WHERE `name` IN ('Huntwtf','Donttouchme','Layona','Adrina','Tailang','Jungle') AND `guid` NOT IN (101,162,180,226,242,250)) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='One or more character names already exist under another GUID; nothing was changed.';
  END IF;
  IF EXISTS (SELECT 1 FROM `characters` live JOIN `tmp_src_characters` src ON live.`guid`=src.`guid` WHERE live.`name`<>src.`name` OR live.`account`<>src.`account`) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='An old GUID is now assigned to a different character/account; nothing was changed.';
  END IF;
  IF @next_restore_item_guid > 4294967295 - (SELECT COUNT(*) FROM `tmp_src_item_instance`) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='No safe unsigned item GUID range remains; nothing was changed.';
  END IF;
  IF @next_restore_pet_id > 4294967295 - (SELECT COUNT(*) FROM `tmp_src_character_pet`) THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='No safe unsigned pet ID range remains; nothing was changed.';
  END IF;
  -- Preserve references from OTHER characters to these characters, but retarget them to the new GUIDs.
  UPDATE `character_social` s JOIN `tmp_restore_char_map_83119` m ON s.`friend`=m.`old_guid`
     SET s.`friend`=m.`new_guid` WHERE s.`guid` NOT IN (101,162,180,226,242,250);
  UPDATE `character_aura` a JOIN `tmp_restore_char_map_83119` m ON a.`caster_guid`=m.`old_guid`
     SET a.`caster_guid`=m.`new_guid` WHERE a.`guid` NOT IN (101,162,180,226,242,250);
  UPDATE `item_instance` i JOIN `tmp_restore_char_map_83119` m ON i.`creatorGuid`=m.`old_guid`
     SET i.`creatorGuid`=m.`new_guid` WHERE i.`owner_guid` NOT IN (101,162,180,226,242,250);
  UPDATE `item_instance` i JOIN `tmp_restore_char_map_83119` m ON i.`giftCreatorGuid`=m.`old_guid`
     SET i.`giftCreatorGuid`=m.`new_guid` WHERE i.`owner_guid` NOT IN (101,162,180,226,242,250);
  UPDATE `character_bug_submission` b JOIN `tmp_restore_char_map_83119` m ON b.`playerId`=m.`old_guid` SET b.`playerId`=m.`new_guid`;
  -- Remove old versions of the six characters and all their character-owned rows.
  DELETE FROM `character_account_data` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_achievement` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_achievement_progress` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_action` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_arena_1v1` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_arena_stats` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_aura` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_banned` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_battleground_data` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_battleground_random` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_cuf_profiles` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_currency` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_currency_weekcap` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_current_artifacts` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_declinedname` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_digsites` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_equipmentsets` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_gifts` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_glyphs` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_guild_reputation` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_homebind` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_instance` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_inventory` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_queststatus` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_queststatus_daily` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_queststatus_monthly` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_queststatus_rewarded` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_queststatus_seasonal` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_queststatus_weekly` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_reputation` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_skills` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_social` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_spell` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_spell_cooldown` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_stats` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_talent` WHERE `guid` IN (101,162,180,226,242,250);
  DELETE FROM `character_pet` WHERE `owner` IN (101,162,180,226,242,250);
  DELETE FROM `character_pet_declinedname` WHERE `owner` IN (101,162,180,226,242,250);
  DELETE FROM `character_void_storage` WHERE `playerGuid` IN (101,162,180,226,242,250);
  DELETE FROM `character_bug_submission` WHERE `playerId` IN (101,162,180,226,242,250);
  DELETE FROM `item_instance` WHERE `owner_guid` IN (101,162,180,226,242,250);
  DELETE FROM `characters` WHERE `guid` IN (101,162,180,226,242,250);
  -- Restore character rows with new character GUIDs.
  INSERT INTO `characters` (`guid`,`account`,`name`,`race`,`class`,`gender`,`level`,`xp`,`money`,`playerBytes`,`playerBytes2`,`playerFlags`,`position_x`,`position_y`,`position_z`,`map`,`instance_id`,`instance_mode_mask`,`orientation`,`taximask`,`online`,`cinematic`,`totaltime`,`leveltime`,`logout_time`,`is_logout_resting`,`rest_bonus`,`resettalents_cost`,`resettalents_time`,`trans_x`,`trans_y`,`trans_z`,`trans_o`,`transguid`,`extra_flags`,`stable_slots`,`at_login`,`zone`,`death_expire_time`,`taxi_path`,`totalKills`,`todayKills`,`yesterdayKills`,`chosenTitle`,`watchedFaction`,`drunk`,`health`,`power1`,`power2`,`power3`,`power4`,`power5`,`latency`,`speccount`,`activespec`,`exploredZones`,`equipmentCache`,`knownTitles`,`actionBars`,`deleteInfos_Account`,`deleteInfos_Name`,`deleteDate`,`achievementPoint`,`slot`,`grantableLevels`,`currentPetSlot`,`talentTree`,`guildId`)
  SELECT m.`new_guid`,s.`account`,s.`name`,s.`race`,s.`class`,s.`gender`,s.`level`,s.`xp`,s.`money`,s.`playerBytes`,s.`playerBytes2`,s.`playerFlags`,s.`position_x`,s.`position_y`,s.`position_z`,s.`map`,s.`instance_id`,s.`instance_mode_mask`,s.`orientation`,s.`taximask`,s.`online`,s.`cinematic`,s.`totaltime`,s.`leveltime`,s.`logout_time`,s.`is_logout_resting`,s.`rest_bonus`,s.`resettalents_cost`,s.`resettalents_time`,s.`trans_x`,s.`trans_y`,s.`trans_z`,s.`trans_o`,s.`transguid`,s.`extra_flags`,s.`stable_slots`,s.`at_login`,s.`zone`,s.`death_expire_time`,s.`taxi_path`,s.`totalKills`,s.`todayKills`,s.`yesterdayKills`,s.`chosenTitle`,s.`watchedFaction`,s.`drunk`,s.`health`,s.`power1`,s.`power2`,s.`power3`,s.`power4`,s.`power5`,s.`latency`,s.`speccount`,s.`activespec`,s.`exploredZones`,s.`equipmentCache`,s.`knownTitles`,s.`actionBars`,s.`deleteInfos_Account`,s.`deleteInfos_Name`,s.`deleteDate`,s.`achievementPoint`,s.`slot`,s.`grantableLevels`,s.`currentPetSlot`,s.`talentTree`,s.`guildId` FROM `tmp_src_characters` s JOIN `tmp_restore_char_map_83119` m ON s.`guid`=m.`old_guid`;
  -- Restore all 429 backed-up item_instance rows with collision-free new item GUIDs.
  INSERT INTO `item_instance` (`guid`,`itemEntry`,`owner_guid`,`creatorGuid`,`giftCreatorGuid`,`count`,`duration`,`charges`,`flags`,`enchantments`,`randomPropertyId`,`durability`,`playedTime`,`text`)
  SELECT im.`new_guid`,s.`itemEntry`,cm.`new_guid`,COALESCE(cm_creatorGuid.`new_guid`,s.`creatorGuid`),COALESCE(cm_giftCreatorGuid.`new_guid`,s.`giftCreatorGuid`),s.`count`,s.`duration`,s.`charges`,s.`flags`,s.`enchantments`,s.`randomPropertyId`,s.`durability`,s.`playedTime`,s.`text`
  FROM `tmp_src_item_instance` s
  JOIN `tmp_restore_item_map_83119` im ON im.`old_guid`=s.`guid`
  JOIN `tmp_restore_char_map_83119` cm ON cm.`old_guid`=s.`owner_guid`
  LEFT JOIN `tmp_restore_char_map_83119` cm_creatorGuid ON cm_creatorGuid.`old_guid`=s.`creatorGuid`
  LEFT JOIN `tmp_restore_char_map_83119` cm_giftCreatorGuid ON cm_giftCreatorGuid.`old_guid`=s.`giftCreatorGuid`;
  -- Restore character_account_data: 17 backed-up rows.
  INSERT INTO `character_account_data` (`guid`,`type`,`time`,`data`)
  SELECT COALESCE(cm_guid.`new_guid`,s.`guid`),s.`type`,s.`time`,s.`data` FROM `tmp_src_character_account_data` s
  LEFT JOIN `tmp_restore_char_map_83119` cm_guid ON cm_guid.`old_guid`=s.`guid`
;
  -- Restore character_achievement: 327 backed-up rows.
  INSERT INTO `character_achievement` (`guid`,`achievement`,`date`)
  SELECT COALESCE(cm_guid.`new_guid`,s.`guid`),s.`achievement`,s.`date` FROM `tmp_src_character_achievement` s
  LEFT JOIN `tmp_restore_char_map_83119` cm_guid ON cm_guid.`old_guid`=s.`guid`
;
  -- Restore character_achievement_progress: 3019 backed-up rows.
  INSERT INTO `character_achievement_progress` (`guid`,`criteria`,`counter`,`date`)
  SELECT COALESCE(cm_guid.`new_guid`,s.`guid`),s.`criteria`,s.`counter`,s.`date` FROM `tmp_src_character_achievement_progress` s
  LEFT JOIN `tmp_restore_char_map_83119` cm_guid ON cm_guid.`old_guid`=s.`guid`
;
  -- Restore character_action: 329 backed-up rows.
  INSERT INTO `character_action` (`guid`,`spec`,`button`,`action`,`type`)
  SELECT COALESCE(cm_guid.`new_guid`,s.`guid`),s.`spec`,s.`button`,s.`action`,s.`type` FROM `tmp_src_character_action` s
  LEFT JOIN `tmp_restore_char_map_83119` cm_guid ON cm_guid.`old_guid`=s.`guid`
;
  -- Restore character_arena_1v1: 3 backed-up rows.
  INSERT INTO `character_arena_1v1` (`guid`,`rating`,`mmr`,`week_games`,`week_wins`,`season_games`,`season_wins`)
  SELECT COALESCE(cm_guid.`new_guid`,s.`guid`),s.`rating`,s.`mmr`,s.`week_games`,s.`week_wins`,s.`season_games`,s.`season_wins` FROM `tmp_src_character_arena_1v1` s
  LEFT JOIN `tmp_restore_char_map_83119` cm_guid ON cm_guid.`old_guid`=s.`guid`
;
  -- Restore character_arena_stats: 3 backed-up rows.
  INSERT INTO `character_arena_stats` (`guid`,`slot`,`matchMakerRating`)
  SELECT COALESCE(cm_guid.`new_guid`,s.`guid`),s.`slot`,s.`matchMakerRating` FROM `tmp_src_character_arena_stats` s
  LEFT JOIN `tmp_restore_char_map_83119` cm_guid ON cm_guid.`old_guid`=s.`guid`
;
  -- Restore character_aura: 17 backed-up rows.
  INSERT INTO `character_aura` (`guid`,`caster_guid`,`item_guid`,`spell`,`effect_mask`,`recalculate_mask`,`stackcount`,`amount0`,`amount1`,`amount2`,`base_amount0`,`base_amount1`,`base_amount2`,`maxduration`,`remaintime`,`remaincharges`)
  SELECT COALESCE(cm_guid.`new_guid`,s.`guid`),COALESCE(cm_caster_guid.`new_guid`,s.`caster_guid`),COALESCE(im_item_guid.`new_guid`,s.`item_guid`),s.`spell`,s.`effect_mask`,s.`recalculate_mask`,s.`stackcount`,s.`amount0`,s.`amount1`,s.`amount2`,s.`base_amount0`,s.`base_amount1`,s.`base_amount2`,s.`maxduration`,s.`remaintime`,s.`remaincharges` FROM `tmp_src_character_aura` s
  LEFT JOIN `tmp_restore_char_map_83119` cm_guid ON cm_guid.`old_guid`=s.`guid`
  LEFT JOIN `tmp_restore_char_map_83119` cm_caster_guid ON cm_caster_guid.`old_guid`=s.`caster_guid`
  LEFT JOIN `tmp_restore_item_map_83119` im_item_guid ON im_item_guid.`old_guid`=s.`item_guid`
;
  -- Restore character_battleground_data: 6 backed-up rows.
  INSERT INTO `character_battleground_data` (`guid`,`instanceId`,`team`,`joinX`,`joinY`,`joinZ`,`joinO`,`joinMapId`,`taxiStart`,`taxiEnd`,`mountSpell`)
  SELECT COALESCE(cm_guid.`new_guid`,s.`guid`),s.`instanceId`,s.`team`,s.`joinX`,s.`joinY`,s.`joinZ`,s.`joinO`,s.`joinMapId`,s.`taxiStart`,s.`taxiEnd`,s.`mountSpell` FROM `tmp_src_character_battleground_data` s
  LEFT JOIN `tmp_restore_char_map_83119` cm_guid ON cm_guid.`old_guid`=s.`guid`
;
  -- Restore character_cuf_profiles: 6 backed-up rows.
  INSERT INTO `character_cuf_profiles` (`guid`,`id`,`name`,`frameHeight`,`frameWidth`,`sortBy`,`healthText`,`boolOptions`,`unk146`,`unk147`,`unk148`,`unk150`,`unk152`,`unk154`)
  SELECT COALESCE(cm_guid.`new_guid`,s.`guid`),s.`id`,s.`name`,s.`frameHeight`,s.`frameWidth`,s.`sortBy`,s.`healthText`,s.`boolOptions`,s.`unk146`,s.`unk147`,s.`unk148`,s.`unk150`,s.`unk152`,s.`unk154` FROM `tmp_src_character_cuf_profiles` s
  LEFT JOIN `tmp_restore_char_map_83119` cm_guid ON cm_guid.`old_guid`=s.`guid`
;
  -- Restore character_currency: 28 backed-up rows.
  INSERT INTO `character_currency` (`guid`,`currency`,`week_count`,`total_count`,`season_count`)
  SELECT COALESCE(cm_guid.`new_guid`,s.`guid`),s.`currency`,s.`week_count`,s.`total_count`,s.`season_count` FROM `tmp_src_character_currency` s
  LEFT JOIN `tmp_restore_char_map_83119` cm_guid ON cm_guid.`old_guid`=s.`guid`
;
  -- Restore character_equipmentsets: 2 backed-up rows.
  INSERT INTO `character_equipmentsets` (`guid`,`setguid`,`setindex`,`name`,`iconname`,`ignore_mask`,`item0`,`item1`,`item2`,`item3`,`item4`,`item5`,`item6`,`item7`,`item8`,`item9`,`item10`,`item11`,`item12`,`item13`,`item14`,`item15`,`item16`,`item17`,`item18`)
  SELECT COALESCE(cm_guid.`new_guid`,s.`guid`),s.`setguid`,s.`setindex`,s.`name`,s.`iconname`,s.`ignore_mask`,COALESCE(im_item0.`new_guid`,s.`item0`),COALESCE(im_item1.`new_guid`,s.`item1`),COALESCE(im_item2.`new_guid`,s.`item2`),COALESCE(im_item3.`new_guid`,s.`item3`),COALESCE(im_item4.`new_guid`,s.`item4`),COALESCE(im_item5.`new_guid`,s.`item5`),COALESCE(im_item6.`new_guid`,s.`item6`),COALESCE(im_item7.`new_guid`,s.`item7`),COALESCE(im_item8.`new_guid`,s.`item8`),COALESCE(im_item9.`new_guid`,s.`item9`),COALESCE(im_item10.`new_guid`,s.`item10`),COALESCE(im_item11.`new_guid`,s.`item11`),COALESCE(im_item12.`new_guid`,s.`item12`),COALESCE(im_item13.`new_guid`,s.`item13`),COALESCE(im_item14.`new_guid`,s.`item14`),COALESCE(im_item15.`new_guid`,s.`item15`),COALESCE(im_item16.`new_guid`,s.`item16`),COALESCE(im_item17.`new_guid`,s.`item17`),COALESCE(im_item18.`new_guid`,s.`item18`) FROM `tmp_src_character_equipmentsets` s
  LEFT JOIN `tmp_restore_char_map_83119` cm_guid ON cm_guid.`old_guid`=s.`guid`
  LEFT JOIN `tmp_restore_item_map_83119` im_item0 ON im_item0.`old_guid`=s.`item0`
  LEFT JOIN `tmp_restore_item_map_83119` im_item1 ON im_item1.`old_guid`=s.`item1`
  LEFT JOIN `tmp_restore_item_map_83119` im_item2 ON im_item2.`old_guid`=s.`item2`
  LEFT JOIN `tmp_restore_item_map_83119` im_item3 ON im_item3.`old_guid`=s.`item3`
  LEFT JOIN `tmp_restore_item_map_83119` im_item4 ON im_item4.`old_guid`=s.`item4`
  LEFT JOIN `tmp_restore_item_map_83119` im_item5 ON im_item5.`old_guid`=s.`item5`
  LEFT JOIN `tmp_restore_item_map_83119` im_item6 ON im_item6.`old_guid`=s.`item6`
  LEFT JOIN `tmp_restore_item_map_83119` im_item7 ON im_item7.`old_guid`=s.`item7`
  LEFT JOIN `tmp_restore_item_map_83119` im_item8 ON im_item8.`old_guid`=s.`item8`
  LEFT JOIN `tmp_restore_item_map_83119` im_item9 ON im_item9.`old_guid`=s.`item9`
  LEFT JOIN `tmp_restore_item_map_83119` im_item10 ON im_item10.`old_guid`=s.`item10`
  LEFT JOIN `tmp_restore_item_map_83119` im_item11 ON im_item11.`old_guid`=s.`item11`
  LEFT JOIN `tmp_restore_item_map_83119` im_item12 ON im_item12.`old_guid`=s.`item12`
  LEFT JOIN `tmp_restore_item_map_83119` im_item13 ON im_item13.`old_guid`=s.`item13`
  LEFT JOIN `tmp_restore_item_map_83119` im_item14 ON im_item14.`old_guid`=s.`item14`
  LEFT JOIN `tmp_restore_item_map_83119` im_item15 ON im_item15.`old_guid`=s.`item15`
  LEFT JOIN `tmp_restore_item_map_83119` im_item16 ON im_item16.`old_guid`=s.`item16`
  LEFT JOIN `tmp_restore_item_map_83119` im_item17 ON im_item17.`old_guid`=s.`item17`
  LEFT JOIN `tmp_restore_item_map_83119` im_item18 ON im_item18.`old_guid`=s.`item18`
;
  -- Restore character_glyphs: 10 backed-up rows.
  INSERT INTO `character_glyphs` (`guid`,`spec`,`glyph1`,`glyph2`,`glyph3`,`glyph4`,`glyph5`,`glyph6`,`glyph7`,`glyph8`,`glyph9`)
  SELECT COALESCE(cm_guid.`new_guid`,s.`guid`),s.`spec`,s.`glyph1`,s.`glyph2`,s.`glyph3`,s.`glyph4`,s.`glyph5`,s.`glyph6`,s.`glyph7`,s.`glyph8`,s.`glyph9` FROM `tmp_src_character_glyphs` s
  LEFT JOIN `tmp_restore_char_map_83119` cm_guid ON cm_guid.`old_guid`=s.`guid`
;
  -- Restore character_guild_reputation: 6 backed-up rows.
  INSERT INTO `character_guild_reputation` (`guid`,`guildid`,`disband_time`,`weekly_rep`,`total_rep`)
  SELECT COALESCE(cm_guid.`new_guid`,s.`guid`),s.`guildid`,s.`disband_time`,s.`weekly_rep`,s.`total_rep` FROM `tmp_src_character_guild_reputation` s
  LEFT JOIN `tmp_restore_char_map_83119` cm_guid ON cm_guid.`old_guid`=s.`guid`
;
  -- Restore character_homebind: 6 backed-up rows.
  INSERT INTO `character_homebind` (`guid`,`mapId`,`zoneId`,`posX`,`posY`,`posZ`)
  SELECT COALESCE(cm_guid.`new_guid`,s.`guid`),s.`mapId`,s.`zoneId`,s.`posX`,s.`posY`,s.`posZ` FROM `tmp_src_character_homebind` s
  LEFT JOIN `tmp_restore_char_map_83119` cm_guid ON cm_guid.`old_guid`=s.`guid`
;
  -- Restore character_inventory: 429 backed-up rows.
  INSERT INTO `character_inventory` (`guid`,`bag`,`slot`,`item`)
  SELECT COALESCE(cm_guid.`new_guid`,s.`guid`),s.`bag`,s.`slot`,COALESCE(im_item.`new_guid`,s.`item`) FROM `tmp_src_character_inventory` s
  LEFT JOIN `tmp_restore_char_map_83119` cm_guid ON cm_guid.`old_guid`=s.`guid`
  LEFT JOIN `tmp_restore_item_map_83119` im_item ON im_item.`old_guid`=s.`item`
;
  -- Restore character_queststatus: 17 backed-up rows.
  INSERT INTO `character_queststatus` (`guid`,`quest`,`status`,`explored`,`timer`,`mobcount1`,`mobcount2`,`mobcount3`,`mobcount4`,`itemcount1`,`itemcount2`,`itemcount3`,`itemcount4`,`playercount`)
  SELECT COALESCE(cm_guid.`new_guid`,s.`guid`),s.`quest`,s.`status`,s.`explored`,s.`timer`,s.`mobcount1`,s.`mobcount2`,s.`mobcount3`,s.`mobcount4`,s.`itemcount1`,s.`itemcount2`,s.`itemcount3`,s.`itemcount4`,s.`playercount` FROM `tmp_src_character_queststatus` s
  LEFT JOIN `tmp_restore_char_map_83119` cm_guid ON cm_guid.`old_guid`=s.`guid`
;
  -- Restore character_queststatus_rewarded: 202 backed-up rows.
  INSERT INTO `character_queststatus_rewarded` (`guid`,`quest`,`active`)
  SELECT COALESCE(cm_guid.`new_guid`,s.`guid`),s.`quest`,s.`active` FROM `tmp_src_character_queststatus_rewarded` s
  LEFT JOIN `tmp_restore_char_map_83119` cm_guid ON cm_guid.`old_guid`=s.`guid`
;
  -- Restore character_queststatus_seasonal: 5 backed-up rows.
  INSERT INTO `character_queststatus_seasonal` (`guid`,`quest`,`event`)
  SELECT COALESCE(cm_guid.`new_guid`,s.`guid`),s.`quest`,s.`event` FROM `tmp_src_character_queststatus_seasonal` s
  LEFT JOIN `tmp_restore_char_map_83119` cm_guid ON cm_guid.`old_guid`=s.`guid`
;
  -- Restore character_reputation: 738 backed-up rows.
  INSERT INTO `character_reputation` (`guid`,`faction`,`standing`,`flags`)
  SELECT COALESCE(cm_guid.`new_guid`,s.`guid`),s.`faction`,s.`standing`,s.`flags` FROM `tmp_src_character_reputation` s
  LEFT JOIN `tmp_restore_char_map_83119` cm_guid ON cm_guid.`old_guid`=s.`guid`
;
  -- Restore character_skills: 130 backed-up rows.
  INSERT INTO `character_skills` (`guid`,`skill`,`value`,`max`)
  SELECT COALESCE(cm_guid.`new_guid`,s.`guid`),s.`skill`,s.`value`,s.`max` FROM `tmp_src_character_skills` s
  LEFT JOIN `tmp_restore_char_map_83119` cm_guid ON cm_guid.`old_guid`=s.`guid`
;
  -- Restore character_social: 26 backed-up rows.
  INSERT INTO `character_social` (`guid`,`friend`,`flags`,`note`)
  SELECT COALESCE(cm_guid.`new_guid`,s.`guid`),COALESCE(cm_friend.`new_guid`,s.`friend`),s.`flags`,s.`note` FROM `tmp_src_character_social` s
  LEFT JOIN `tmp_restore_char_map_83119` cm_guid ON cm_guid.`old_guid`=s.`guid`
  LEFT JOIN `tmp_restore_char_map_83119` cm_friend ON cm_friend.`old_guid`=s.`friend`
;
  -- Restore character_spell: 2046 backed-up rows.
  INSERT INTO `character_spell` (`guid`,`spell`,`active`,`disabled`)
  SELECT COALESCE(cm_guid.`new_guid`,s.`guid`),s.`spell`,s.`active`,s.`disabled` FROM `tmp_src_character_spell` s
  LEFT JOIN `tmp_restore_char_map_83119` cm_guid ON cm_guid.`old_guid`=s.`guid`
;
  -- Restore character_spell_cooldown: 3 backed-up rows.
  INSERT INTO `character_spell_cooldown` (`guid`,`spell`,`item`,`time`)
  SELECT COALESCE(cm_guid.`new_guid`,s.`guid`),s.`spell`,COALESCE(im_item.`new_guid`,s.`item`),s.`time` FROM `tmp_src_character_spell_cooldown` s
  LEFT JOIN `tmp_restore_char_map_83119` cm_guid ON cm_guid.`old_guid`=s.`guid`
  LEFT JOIN `tmp_restore_item_map_83119` im_item ON im_item.`old_guid`=s.`item`
;
  -- Restore character_talent: 199 backed-up rows.
  INSERT INTO `character_talent` (`guid`,`spell`,`spec`)
  SELECT COALESCE(cm_guid.`new_guid`,s.`guid`),s.`spell`,s.`spec` FROM `tmp_src_character_talent` s
  LEFT JOIN `tmp_restore_char_map_83119` cm_guid ON cm_guid.`old_guid`=s.`guid`
;
  -- Restore 11 pets with fresh pet IDs.
  INSERT INTO `character_pet` (`id`,`entry`,`owner`,`modelid`,`CreatedBySpell`,`PetType`,`level`,`exp`,`Reactstate`,`name`,`renamed`,`slot`,`curhealth`,`curmana`,`savetime`,`abdata`)
  SELECT pm.`new_id`,s.`entry`,cm_owner.`new_guid`,s.`modelid`,s.`CreatedBySpell`,s.`PetType`,s.`level`,s.`exp`,s.`Reactstate`,s.`name`,s.`renamed`,s.`slot`,s.`curhealth`,s.`curmana`,s.`savetime`,s.`abdata` FROM `tmp_src_character_pet` s
  JOIN `tmp_restore_pet_map_83119` pm ON pm.`old_id`=s.`id`
  JOIN `tmp_restore_char_map_83119` cm_owner ON cm_owner.`old_guid`=s.`owner`;
  COMMIT;
END */$$
DELIMITER ;

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
