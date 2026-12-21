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

/*Table structure for table `disables` */

DROP TABLE IF EXISTS `disables`;

CREATE TABLE `disables` (
  `sourceType` int(10) unsigned NOT NULL,
  `entry` int(10) unsigned NOT NULL,
  `flags` tinyint(3) unsigned NOT NULL DEFAULT '0',
  `params_0` varchar(255) NOT NULL DEFAULT '',
  `params_1` varchar(255) NOT NULL DEFAULT '',
  `comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`sourceType`,`entry`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8;

/*Data for the table `disables` */

insert  into `disables`(`sourceType`,`entry`,`flags`,`params_0`,`params_1`,`comment`) values 
(0,32205,64,'','','Ignore LOS for Place Mag\'har Battle Standard'),
(0,45949,64,'','','Ignore LOS on Release Aberration'),
(4,15269,0,'','','Aberrant Behavior'),
(0,29917,64,'','','Ignore LOS on Feed Captured Animal'),
(0,29916,64,'','','Ignore LOS on Feed Captured Animal'),
(0,32979,64,'','','Ignore LOS on Ignite Horde Siege Engine'),
(0,102864,1,'','','Darkmoon-Faire Teleport Spell'),
(0,48188,64,'','','Ignore LOS on Flask of Blight'),
(3,11,0,'','','The Ring of Valor'),
(2,603,15,'','','Disable Ulduar'),
(2,624,15,'','','Disable Chamber of Archavon'),
(2,724,15,'','','Disable Ruby Sanctum'),
(2,940,1,'','','Hour of Twilight - Heroic only dungeon'),
(1,25310,0,'','','Disable Quest Item Abuse'),
(0,75554,1,'','','Disable Spell - Abuse'),
(0,49414,1,'','','Spell Generic Quest Invisibility 1 causing server to crash'),
(2,859,1,'','','Zul\'Gurub normal should not exist'),
(0,80962,1,'','','Disable Spell Kill Golden Stonefish - Abuse'),
(0,74087,1,'','','Disable Spell - Abuse');

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
