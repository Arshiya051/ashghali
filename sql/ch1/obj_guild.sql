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

/*Table structure for table `guild` */

DROP TABLE IF EXISTS `guild`;

CREATE TABLE `guild` (
  `guildid` int(10) unsigned NOT NULL DEFAULT '0',
  `name` varchar(26) NOT NULL DEFAULT '',
  `leaderguid` int(10) unsigned NOT NULL DEFAULT '0',
  `EmblemStyle` tinyint(3) unsigned NOT NULL DEFAULT '0',
  `EmblemColor` tinyint(3) unsigned NOT NULL DEFAULT '0',
  `BorderStyle` tinyint(3) unsigned NOT NULL DEFAULT '0',
  `BorderColor` tinyint(3) unsigned NOT NULL DEFAULT '0',
  `BackgroundColor` tinyint(3) unsigned NOT NULL DEFAULT '0',
  `info` text NOT NULL,
  `motd` varchar(128) NOT NULL DEFAULT '',
  `createdate` int(10) unsigned NOT NULL DEFAULT '0',
  `BankMoney` bigint(20) unsigned NOT NULL DEFAULT '0',
  `level` int(10) unsigned DEFAULT '1',
  `todayExperience` bigint(20) unsigned DEFAULT '0',
  `RaidChallenge` int(10) NOT NULL DEFAULT '0',
  `ChallengeCount` int(32) unsigned NOT NULL DEFAULT '0',
  `RatedBGChallenge` int(10) NOT NULL DEFAULT '0',
  `DungeonChallenge` int(10) NOT NULL DEFAULT '0',
  `experience` bigint(20) unsigned DEFAULT '0',
  PRIMARY KEY (`guildid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='Guild System';

/*Data for the table `guild` */

insert  into `guild`(`guildid`,`name`,`leaderguid`,`EmblemStyle`,`EmblemColor`,`BorderStyle`,`BorderColor`,`BackgroundColor`,`info`,`motd`,`createdate`,`BankMoney`,`level`,`todayExperience`,`RaidChallenge`,`ChallengeCount`,`RatedBGChallenge`,`DungeonChallenge`,`experience`) values 
(1,'PARS WOW',19,0,0,0,0,20,'Dungen & Raid\n\nFarm & Material\n\nLevel Up & XP\n\n','Dungen 12:00Am & 6:00Pm & 10:00 Pm Raid panjshanbe 10:00Pm',1791292540,0,1,7889023,0,0,0,0,7889023),
(2,'The Glory Of DominationS',38,4,15,2,14,49,'****Welcome*****\nIP TS: parswow.tsdns.ir\nGHavanin Guild:\n1.RESPECT: Ehteram Be Hame Playerha\n2.RAID DISIPLINE:Peyravi Az Dastorha Va tozihat Leaderha, Ts Elzamist\n3.TEAMWORK:Hamkari Dar Raid,Df,Quest.Work\n4.ACTIVITY:Online Be MOghe Jahat Raidha,Adame Offline Tolani Va Bedone Hamahangi\n5.FAIR LOOT:Taghsim ItemHa Bar Asas Niaz Raid Va Oleviate Vaghei\n******Mohem****\nMasouliat Raid Leader Va loot Master Dar Raid Ha Ba Afrad Rank Balaye Guild Hast****\nRank Faghat Bar Asas Online Va Hamkari Dar Modir','Welcome To The Glory Of Dominations,,,See Guild Info,,,,,,,,, ***4Shanbe:19:30 Raid Icc Fun ***',1791541946,570752317,25,0,0,0,0,0,4417369);

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
