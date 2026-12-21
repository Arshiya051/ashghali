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

/*Table structure for table `pet_aura` */

DROP TABLE IF EXISTS `pet_aura`;

CREATE TABLE `pet_aura` (
  `guid` int(10) unsigned NOT NULL DEFAULT '0' COMMENT 'Global Unique Identifier',
  `caster_guid` bigint(20) unsigned NOT NULL DEFAULT '0' COMMENT 'Full Global Unique Identifier',
  `spell` mediumint(8) unsigned NOT NULL DEFAULT '0',
  `effect_mask` tinyint(3) unsigned NOT NULL DEFAULT '0',
  `recalculate_mask` tinyint(3) unsigned NOT NULL DEFAULT '0',
  `stackcount` tinyint(3) unsigned NOT NULL DEFAULT '1',
  `amount0` mediumint(8) NOT NULL,
  `amount1` mediumint(8) NOT NULL,
  `amount2` mediumint(8) NOT NULL,
  `base_amount0` mediumint(8) NOT NULL,
  `base_amount1` mediumint(8) NOT NULL,
  `base_amount2` mediumint(8) NOT NULL,
  `maxduration` int(11) NOT NULL DEFAULT '0',
  `remaintime` int(11) NOT NULL DEFAULT '0',
  `remaincharges` tinyint(3) unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`guid`,`spell`,`effect_mask`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='Pet System';

/*Data for the table `pet_aura` */

insert  into `pet_aura`(`guid`,`caster_guid`,`spell`,`effect_mask`,`recalculate_mask`,`stackcount`,`amount0`,`amount1`,`amount2`,`base_amount0`,`base_amount1`,`base_amount2`,`maxduration`,`remaintime`,`remaincharges`) values 
(21,0,6307,1,1,1,12,0,0,20,0,0,-1,-1,0),
(32,0,23145,1,1,1,80,0,0,80,0,0,16000,12994,0),
(45,17379616696914314244,98226,1,1,1,0,0,0,0,0,0,-1,-1,0),
(45,17379625072100465353,101842,2,2,1,0,0,0,0,0,0,-1,-1,0),
(93,0,90328,7,7,1,375,-50,20,50,-50,20,-1,-1,1),
(100,0,1742,3,3,1,-40,-50,0,-40,-50,0,6000,3641,0),
(100,0,93435,3,3,1,549,549,0,10,10,0,60000,9451,0),
(143,0,24604,1,1,1,5,0,0,5,0,0,60000,13546,0),
(151,92,68391,1,1,1,0,0,0,0,0,0,9000,3750,0),
(161,0,53646,1,1,1,10,0,0,10,0,0,-1,-1,0),
(166,0,90328,7,7,1,375,-50,20,50,-50,20,-1,-1,1),
(166,17379625072100466529,101842,2,2,1,0,0,0,0,0,0,-1,-1,0),
(168,0,90328,7,7,1,375,-50,20,50,-50,20,-1,-1,1),
(170,41,136,1,1,1,5,0,0,5,0,0,10000,6059,0),
(170,0,90363,3,3,1,5,97,0,5,1,0,-1,-1,0),
(172,0,90363,3,3,1,5,97,0,5,1,0,-1,-1,0),
(174,0,53646,1,1,1,10,0,0,10,0,0,-1,-1,0),
(179,0,53646,1,1,1,10,0,0,10,0,0,-1,-1,0),
(179,218,91264,1,1,1,0,0,0,0,0,0,3000,3000,0),
(182,0,6307,1,1,1,11,0,0,20,0,0,-1,-1,0),
(193,0,80354,1,1,1,0,0,0,0,0,0,600000,158265,0),
(198,0,24604,1,1,1,5,0,0,5,0,0,60000,18494,0),
(198,0,53401,1,1,1,0,0,0,0,0,0,20000,8175,0),
(198,0,53403,1,1,4,20,0,0,5,0,0,-1,-1,0),
(206,0,6307,1,1,1,17,0,0,20,0,0,-1,-1,0),
(214,0,53434,3,3,1,10,10,0,10,10,0,20000,19509,0),
(219,0,6307,1,1,1,16,0,0,20,0,0,-1,-1,0),
(244,0,24604,1,1,1,5,0,0,5,0,0,60000,53016,0),
(244,0,53401,1,1,1,0,0,0,0,0,0,20000,10954,0),
(244,0,53434,3,3,1,10,10,0,10,10,0,20000,15047,0),
(244,0,61684,1,1,1,80,0,0,80,0,0,16000,10032,0),
(244,1057,86105,3,3,1,8,-184,0,8,-45,0,3500,2453,0),
(247,0,19615,1,1,5,20,0,0,4,0,0,10000,4554,0),
(247,0,24604,1,1,1,5,0,0,5,0,0,60000,22895,0),
(247,0,57724,1,1,1,0,0,0,0,0,0,600000,30929,0),
(247,0,61684,1,1,1,80,0,0,80,0,0,16000,14537,0),
(298,0,6307,1,1,1,8,0,0,20,0,0,-1,-1,0),
(582,2096,86105,3,3,1,8,-184,0,8,-45,0,3500,3359,0),
(1035,0,6307,1,1,1,12,0,0,20,0,0,-1,-1,0),
(1149,0,7870,3,3,1,100,1,0,100,1,0,300000,296332,0),
(1194,0,24604,1,1,1,5,0,0,5,0,0,60000,34247,0),
(1296,6320,57669,1,1,1,108,0,0,1,0,0,15000,11344,0),
(1299,6339,57669,1,1,1,99,0,0,1,0,0,15000,5669,0);

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
