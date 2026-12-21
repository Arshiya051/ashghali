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

/*Table structure for table `character_queststatus_seasonal` */

DROP TABLE IF EXISTS `character_queststatus_seasonal`;

CREATE TABLE `character_queststatus_seasonal` (
  `guid` int(10) unsigned NOT NULL DEFAULT '0' COMMENT 'Global Unique Identifier',
  `quest` int(10) unsigned NOT NULL DEFAULT '0' COMMENT 'Quest Identifier',
  `event` int(10) unsigned NOT NULL DEFAULT '0' COMMENT 'Event Identifier',
  PRIMARY KEY (`guid`,`quest`),
  KEY `idx_guid` (`guid`) USING BTREE
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='Player System';

/*Data for the table `character_queststatus_seasonal` */

insert  into `character_queststatus_seasonal`(`guid`,`quest`,`event`) values 
(1,29740,0),
(18,29740,0),
(27,29740,0),
(29,29740,0),
(37,29740,0),
(38,29740,0),
(41,29740,0),
(45,29740,0),
(77,29740,0),
(86,29740,0),
(95,29740,0),
(97,29740,0),
(101,29740,0),
(119,29740,0),
(136,29740,0),
(141,29740,0),
(143,29740,0),
(150,29740,0),
(151,29740,0),
(153,29740,0),
(158,29740,0),
(159,29740,0),
(160,29740,0),
(162,29740,0),
(171,29740,0),
(180,29740,0),
(184,29740,0),
(190,29740,0),
(192,29740,0),
(197,29740,0),
(205,29740,0),
(213,29740,0),
(223,29740,0),
(242,29740,0),
(250,29740,0),
(268,29740,0),
(282,29740,0),
(286,29740,0),
(294,29740,0),
(2994,29740,0),
(3311,29740,0),
(4073,29740,0);

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
