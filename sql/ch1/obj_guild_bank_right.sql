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

/*Table structure for table `guild_bank_right` */

DROP TABLE IF EXISTS `guild_bank_right`;

CREATE TABLE `guild_bank_right` (
  `guildid` int(10) unsigned NOT NULL DEFAULT '0',
  `TabId` tinyint(3) unsigned NOT NULL DEFAULT '0',
  `rid` tinyint(3) unsigned NOT NULL DEFAULT '0',
  `gbright` tinyint(3) unsigned NOT NULL DEFAULT '0',
  `SlotPerDay` int(10) unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`guildid`,`TabId`,`rid`),
  KEY `guildid_key` (`guildid`) USING BTREE
) ENGINE=InnoDB DEFAULT CHARSET=utf8;

/*Data for the table `guild_bank_right` */

insert  into `guild_bank_right`(`guildid`,`TabId`,`rid`,`gbright`,`SlotPerDay`) values 
(2,0,0,255,4294967295),
(2,0,1,3,50),
(2,0,2,3,100),
(2,0,3,3,50),
(2,0,4,1,0),
(2,0,5,1,0),
(2,0,6,1,0),
(2,0,7,1,0),
(2,0,8,3,0),
(2,0,9,3,0),
(2,1,0,255,4294967295),
(2,1,1,3,50),
(2,1,2,3,100),
(2,1,3,3,50),
(2,1,4,1,0),
(2,1,5,1,0),
(2,1,6,1,0),
(2,1,7,1,0),
(2,1,8,3,0),
(2,1,9,3,0),
(2,2,0,255,4294967295),
(2,2,1,3,50),
(2,2,2,3,100),
(2,2,3,3,50),
(2,2,4,1,0),
(2,2,5,1,0),
(2,2,6,1,0),
(2,2,7,1,0),
(2,2,8,3,0),
(2,2,9,3,0),
(2,3,0,255,4294967295),
(2,3,1,3,50),
(2,3,2,3,100),
(2,3,3,3,50),
(2,3,4,1,0),
(2,3,5,1,0),
(2,3,6,1,0),
(2,3,7,1,0),
(2,3,8,3,0),
(2,3,9,3,0),
(2,4,0,255,4294967295),
(2,4,1,3,50),
(2,4,2,3,100),
(2,4,3,3,50),
(2,4,4,1,0),
(2,4,5,1,0),
(2,4,6,1,0),
(2,4,7,1,0),
(2,4,8,3,0),
(2,4,9,3,0),
(2,5,0,255,4294967295),
(2,5,1,3,50),
(2,5,2,3,100),
(2,5,3,3,50),
(2,5,4,1,0),
(2,5,5,1,0),
(2,5,6,1,0),
(2,5,7,1,0),
(2,5,8,1,0),
(2,5,9,1,0);

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
