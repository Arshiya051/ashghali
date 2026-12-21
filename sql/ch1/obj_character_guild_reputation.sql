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

/*Table structure for table `character_guild_reputation` */

DROP TABLE IF EXISTS `character_guild_reputation`;

CREATE TABLE `character_guild_reputation` (
  `guid` int(10) unsigned NOT NULL,
  `guildid` int(10) unsigned NOT NULL COMMENT 'Guild Identificator',
  `disband_time` int(10) unsigned NOT NULL DEFAULT '0',
  `weekly_rep` bigint(20) NOT NULL DEFAULT '0',
  `total_rep` bigint(20) NOT NULL DEFAULT '0',
  UNIQUE KEY `guid_key` (`guid`),
  KEY `guildid_key` (`guildid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='Characters Guild Reputation System';

/*Data for the table `character_guild_reputation` */

insert  into `character_guild_reputation`(`guid`,`guildid`,`disband_time`,`weekly_rep`,`total_rep`) values 
(1,1,0,1,1),
(19,1,0,0,0),
(27,2,1791651134,0,0),
(29,2,0,0,0),
(37,2,0,0,0),
(38,2,0,0,0),
(39,2,0,0,0),
(41,2,0,0,0),
(45,2,0,0,0),
(77,2,0,0,0),
(86,1,1791374637,0,0),
(92,2,0,0,0),
(97,2,0,0,0),
(101,2,0,0,0),
(119,2,0,0,0),
(125,2,0,0,0),
(127,2,0,0,0),
(136,2,0,0,0),
(137,1,0,0,0),
(141,1,1791541482,0,0),
(143,2,0,0,0),
(147,2,1791912270,0,0),
(150,2,0,0,0),
(151,2,0,0,0),
(153,2,0,0,0),
(158,2,0,0,0),
(159,2,0,0,0),
(160,2,0,0,0),
(161,1,0,0,0),
(162,2,0,0,0),
(163,1,0,0,0),
(171,2,0,0,0),
(180,2,0,0,0),
(181,2,0,0,0),
(182,2,0,0,0),
(184,2,0,0,0),
(188,2,0,0,0),
(190,2,0,0,0),
(191,2,0,0,0),
(192,2,0,0,0),
(196,2,0,0,0),
(197,2,0,0,0),
(201,2,0,0,0),
(202,2,0,0,0),
(205,2,0,0,0),
(206,2,0,0,0),
(210,2,0,0,0),
(213,2,0,0,0),
(214,2,0,0,0),
(218,2,0,0,0),
(226,2,0,0,0),
(229,2,0,0,0),
(242,2,0,0,0),
(245,2,0,0,0),
(246,2,0,0,0),
(247,2,0,0,0),
(249,2,0,0,0),
(250,2,0,0,0),
(268,2,0,0,0),
(271,2,0,0,0),
(275,2,0,0,0),
(280,2,0,0,0),
(282,2,0,0,0),
(286,2,0,0,0),
(290,2,0,0,0),
(294,2,0,0,0),
(298,2,0,0,0),
(300,2,0,0,0),
(302,2,0,0,0),
(305,2,0,0,0),
(306,2,0,0,0),
(871,2,0,0,0),
(1087,2,0,0,0),
(1099,2,0,0,0),
(1649,2,0,0,0),
(1895,2,0,0,0),
(2994,2,0,0,0),
(3311,2,0,0,0),
(3801,2,0,0,0),
(3802,2,0,0,0),
(4073,2,0,0,0),
(4683,2,0,0,0),
(5211,2,0,0,0);

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
