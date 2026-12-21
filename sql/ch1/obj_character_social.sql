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

/*Table structure for table `character_social` */

DROP TABLE IF EXISTS `character_social`;

CREATE TABLE `character_social` (
  `guid` int(10) unsigned NOT NULL DEFAULT '0' COMMENT 'Character Global Unique Identifier',
  `friend` int(10) unsigned NOT NULL DEFAULT '0' COMMENT 'Friend Global Unique Identifier',
  `flags` tinyint(3) unsigned NOT NULL DEFAULT '0' COMMENT 'Friend Flags',
  `note` varchar(48) NOT NULL DEFAULT '' COMMENT 'Friend Note',
  PRIMARY KEY (`guid`,`friend`,`flags`),
  KEY `friend` (`friend`) USING BTREE
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='Player System';

/*Data for the table `character_social` */

insert  into `character_social`(`guid`,`friend`,`flags`,`note`) values 
(18,17,1,''),
(18,27,1,''),
(18,29,1,''),
(18,32,1,''),
(18,38,1,''),
(18,45,1,''),
(18,60,1,''),
(18,77,3,''),
(19,102,1,''),
(37,39,1,''),
(37,101,1,''),
(37,268,1,''),
(37,280,1,''),
(38,151,1,''),
(38,2994,1,''),
(39,37,1,''),
(39,73,1,''),
(45,17,1,''),
(45,92,1,''),
(77,18,2,''),
(92,17,1,''),
(92,45,1,''),
(92,150,1,''),
(97,37,1,''),
(97,101,1,''),
(97,160,1,''),
(97,180,1,''),
(97,242,1,''),
(101,37,1,''),
(101,45,1,''),
(101,92,1,''),
(101,97,1,''),
(101,141,1,''),
(101,159,1,''),
(101,160,1,''),
(101,181,1,''),
(101,190,1,''),
(101,191,1,''),
(101,197,1,''),
(101,205,1,''),
(101,213,1,''),
(101,214,1,''),
(101,242,1,''),
(101,271,1,''),
(101,2510,1,''),
(119,29,1,''),
(141,205,2,''),
(147,150,1,''),
(153,158,1,''),
(158,143,1,''),
(158,305,1,''),
(158,1087,1,''),
(159,29,1,''),
(159,37,1,''),
(159,41,1,''),
(159,45,1,''),
(159,86,1,''),
(159,92,1,''),
(159,101,1,''),
(159,158,1,''),
(159,162,1,''),
(159,181,1,''),
(159,184,1,''),
(159,190,1,''),
(159,205,1,''),
(159,213,1,''),
(159,2510,1,''),
(162,92,1,''),
(162,190,1,''),
(162,192,1,''),
(162,205,1,''),
(162,242,1,''),
(162,249,1,''),
(162,2510,1,''),
(180,158,1,''),
(180,160,1,''),
(180,190,1,''),
(180,205,1,''),
(180,242,1,''),
(180,2510,1,''),
(190,159,1,''),
(197,150,1,''),
(213,190,1,''),
(213,197,1,''),
(219,223,1,''),
(223,219,1,''),
(226,205,1,''),
(242,101,1,''),
(242,180,1,''),
(242,205,1,''),
(242,250,1,''),
(268,37,1,''),
(268,197,1,''),
(275,17,1,''),
(275,158,1,''),
(294,77,3,''),
(305,153,1,''),
(305,158,1,''),
(1099,1087,1,'');

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
