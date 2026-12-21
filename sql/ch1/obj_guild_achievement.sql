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

/*Table structure for table `guild_achievement` */

DROP TABLE IF EXISTS `guild_achievement`;

CREATE TABLE `guild_achievement` (
  `guildId` int(10) unsigned NOT NULL,
  `achievement` smallint(5) unsigned NOT NULL,
  `date` int(10) unsigned NOT NULL DEFAULT '0',
  `guids` text NOT NULL,
  PRIMARY KEY (`guildId`,`achievement`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;

/*Data for the table `guild_achievement` */

insert  into `guild_achievement`(`guildId`,`achievement`,`date`,`guids`) values 
(1,5362,1791331782,''),
(2,4861,1793192281,''),
(2,4986,1792747313,'29,38,101,159,181,190,205,213,'),
(2,4989,1792077662,''),
(2,5040,1792777031,'38,141,159,190,205,'),
(2,5091,1793556920,'38,45,101,141,158,159,213,218,'),
(2,5129,1797391654,''),
(2,5130,1792096718,''),
(2,5137,1792949986,'38,45,205,213,247,'),
(2,5138,1792659490,'38,151,205,'),
(2,5139,1793809429,'92,141,205,280,'),
(2,5142,1792777031,'38,141,159,190,205,'),
(2,5184,1796698428,''),
(2,5362,1792672499,''),
(2,5425,1793552903,'17,38,45,92,101,141,184,205,213,'),
(2,5840,1793192281,''),
(2,6182,1793360286,'');

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
