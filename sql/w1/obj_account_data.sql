/*
SQLyog Ultimate v13.2.1 (64 bit)
MySQL - 5.7.40 : Database - world1
*********************************************************************
*/

/*!40101 SET NAMES utf8 */;

/*!40101 SET SQL_MODE=''*/;

/*!40014 SET @OLD_UNIQUE_CHECKS=@@UNIQUE_CHECKS, UNIQUE_CHECKS=0 */;
/*!40014 SET @OLD_FOREIGN_KEY_CHECKS=@@FOREIGN_KEY_CHECKS, FOREIGN_KEY_CHECKS=0 */;
/*!40101 SET @OLD_SQL_MODE=@@SQL_MODE, SQL_MODE='NO_AUTO_VALUE_ON_ZERO' */;
/*!40111 SET @OLD_SQL_NOTES=@@SQL_NOTES, SQL_NOTES=0 */;
CREATE DATABASE /*!32312 IF NOT EXISTS*/`world1` /*!40100 DEFAULT CHARACTER SET latin1 */;

USE `world1`;

/*Table structure for table `account_data` */

DROP TABLE IF EXISTS `account_data`;

CREATE TABLE `account_data` (
  `accountId` int(10) unsigned NOT NULL DEFAULT '0' COMMENT 'Account Identifier',
  `type` tinyint(3) unsigned NOT NULL DEFAULT '0',
  `time` int(10) unsigned NOT NULL DEFAULT '0',
  `data` blob NOT NULL,
  PRIMARY KEY (`accountId`,`type`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;

/*Data for the table `account_data` */

insert  into `account_data`(`accountId`,`type`,`time`,`data`) values 
(1,0,1388497038,'SET autoQuestWatch \"0\"\r\nSET autoQuestProgress \"0\"\r\nSET flaggedTutorials \"v##6##5##]##=##L##W##X##N##Q##:##?##@##9##I##<##F##D##B##0##3##A##`##$##[##7##+##)##,##C##4##J##V##K##(##E##%##1##-##\'##.##Z##;##8##S##Y##^\"\r\nSET guildShowOffline \"0\"\r\nSET lockActionBars \"0\"\r\nSET alwaysShowActionBars \"1\"\r\nSET secureAbilityToggle \"0\"\r\nSET UnitNameOwn \"1\"\r\nSET UnitNameEnemyGuardianName \"1\"\r\nSET UnitNameEnemyTotemName \"1\"\r\nSET UnitNameFriendlyGuardianName \"1\"\r\nSET UnitNameFriendlyTotemName \"1\"\r\nSET UnitNameNonCombatCreatureName \"1\"\r\nSET cameraView \"3\"\r\nSET cameraDistanceMaxFactor \"1\"\r\nSET talentFrameShown \"1\"\r\n'),
(1,2,1388404183,'BINDINGMODE 0\r\nbind G TARGETLASTTARGET\r\nbind P INTERACTTARGET\r\nbind U INTERACTMOUSEOVER\r\nbind SHIFT-G TARGETLASTHOSTILE\r\nbind SHIFT-U NONE\r\n'),
(1,4,1388407175,'MACRO 5 \".damage 9999\" \"Ability_Creature_Cursed_03\"\r\n.damage 9999\r\nEND\r\nMACRO 3 \".die\" \"Ability_Creature_Cursed_02\"\r\n.die\r\nEND\r\nMACRO 1 \".gm fly on\" \"Ability_Creature_Disease_03\"\r\n.gm fly on\r\nEND\r\nMACRO 8 \".mod fac 35\" \"SPELL_HOLY_ASHESTOASHES\"\r\n.mod fac 35\r\nEND\r\nMACRO 2 \".mod speed 5\" \"Ability_Creature_Poison_01\"\r\n.mod speed 5\r\nEND\r\nMACRO 6 \".npc del\" \"Ability_Creature_Cursed_04\"\r\n.npc del\r\nEND\r\nMACRO 7 \".npc info\" \"Ability_Creature_Disease_05\"\r\n.npc info\r\nEND\r\nMACRO 4 \".vrev\" \"INV_MISC_QUESTIONMARK\"\r\n.mod fac 35\r\nEND\r\nMACRO 9 \".wp add\" \"Ability_Druid_NaturalPerfection\"\r\n.wp add   58778\r\nEND\r\n'),
(2,0,1388856284,'SET autoQuestWatch \"0\"\r\nSET autoQuestProgress \"0\"\r\nSET flaggedTutorials \"v##$##:##E##%##(##8##5##[##-##\'##.##Z##;##K##)##O##1##+##N##6##,##Y##7##9##I##D##0##J##V##3##A##B##?##C\"\r\nSET lockActionBars \"0\"\r\nSET alwaysShowActionBars \"1\"\r\nSET secureAbilityToggle \"0\"\r\nSET UnitNameOwn \"1\"\r\nSET UnitNameEnemyGuardianName \"1\"\r\nSET UnitNameEnemyTotemName \"1\"\r\nSET UnitNameFriendlyGuardianName \"1\"\r\nSET UnitNameFriendlyTotemName \"1\"\r\nSET UnitNameNonCombatCreatureName \"1\"\r\nSET cameraDistanceMaxFactor \"1\"\r\nSET serviceTypeFilter \"2\"\r\nSET talentFrameShown \"1\"\r\nSET timeMgrUseMilitaryTime \"1\"\r\n'),
(2,2,1388498064,'BINDINGMODE 0\r\nbind G TARGETLASTTARGET\r\nbind P INTERACTTARGET\r\nbind U INTERACTMOUSEOVER\r\nbind SHIFT-G TARGETLASTHOSTILE\r\nbind SHIFT-U NONE\r\n'),
(2,4,1388844910,'MACRO 4 \".damage 99999999\" \"ability_deathknight_summongargoyle\"\r\n.damage  3000111\r\nEND\r\nMACRO 1 \".die\" \"Ability_Creature_Cursed_02\"\r\n.die\r\nEND\r\nMACRO 3 \".gm fly on\" \"Ability_Creature_Disease_03\"\r\n.gm fly on\r\nEND\r\nMACRO 2 \".mod spee 10\" \"Ability_Creature_Disease_04\"\r\n.mod spee 11\r\nEND\r\nMACRO 7 \".npc d\" \"Ability_Creature_Cursed_04\"\r\n.npc del\r\nEND\r\nMACRO 5 \".npc info\" \"Ability_Creature_Disease_05\"\r\n.npc  info\r\nEND\r\nMACRO 6 \".wp add \" \"Ability_Druid_ImprovedMoonkinForm\"\r\n.mod fac 35\r\nEND\r\n'),
(3,0,1385112411,'SET flaggedTutorials \"v##$##:##1##9##I##D##0##J##V##[##A##B##Q\"\r\nSET lockActionBars \"0\"\r\nSET alwaysShowActionBars \"1\"\r\nSET secureAbilityToggle \"0\"\r\nSET cameraDistanceMaxFactor \"1\"\r\nSET talentFrameShown \"1\"\r\n'),
(3,2,1383939358,'BINDINGMODE 0\r\nbind G TARGETLASTTARGET\r\nbind P INTERACTTARGET\r\nbind U INTERACTMOUSEOVER\r\nbind SHIFT-G TARGETLASTHOSTILE\r\nbind SHIFT-U NONE\r\n'),
(3,4,1384768769,'MACRO 3 \".damage 999999\" \"ability_deathknight_summongargoyle\"\r\n.damage 999999\r\nEND\r\nMACRO 1 \".gm fly on\" \"Ability_Creature_Disease_03\"\r\n.gm fly on\r\nEND\r\nMACRO 2 \".mod spee 10\" \"Ability_Creature_Disease_04\"\r\n.gm fly on\r\nEND\r\n'),
(5,0,1388403987,'SET flaggedTutorials \"v##6##5##]##=##L##W##X##N##Q##:##?##@##9##I##<##F##D##B##0##3##A##`##$##[##7##+##)##,##C##4##J##V##K##(##E##%##1##-##\'##.##Z##;##8##S##Y\"\r\nSET guildShowOffline \"0\"\r\nSET lockActionBars \"0\"\r\nSET alwaysShowActionBars \"1\"\r\nSET secureAbilityToggle \"0\"\r\nSET UnitNameOwn \"1\"\r\nSET UnitNameEnemyGuardianName \"1\"\r\nSET UnitNameEnemyTotemName \"1\"\r\nSET UnitNameFriendlyGuardianName \"1\"\r\nSET UnitNameFriendlyTotemName \"1\"\r\nSET UnitNameNonCombatCreatureName \"1\"\r\nSET cameraView \"3\"\r\nSET cameraDistanceMaxFactor \"1\"\r\nSET talentFrameShown \"1\"\r\n'),
(5,2,1388403988,'BINDINGMODE 0\r\nbind G TARGETLASTTARGET\r\nbind P INTERACTTARGET\r\nbind U INTERACTMOUSEOVER\r\nbind SHIFT-G TARGETLASTHOSTILE\r\nbind SHIFT-U NONE\r\n'),
(5,4,1388403989,'MACRO 5 \".damage 9999\" \"Ability_Creature_Cursed_03\"\r\n.damage 9999\r\nEND\r\nMACRO 3 \".die\" \"Ability_Creature_Cursed_02\"\r\n.die\r\nEND\r\nMACRO 1 \".gm fly on\" \"Ability_Creature_Disease_03\"\r\n.gm fly on\r\nEND\r\nMACRO 2 \".mod speed 5\" \"Ability_Creature_Poison_01\"\r\n.mod speed 5\r\nEND\r\nMACRO 4 \".vrev\" \"INV_MISC_QUESTIONMARK\"\r\n.mod fac 35\r\nEND\r\n');

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
