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

/*Table structure for table `group_member` */

DROP TABLE IF EXISTS `group_member`;

CREATE TABLE `group_member` (
  `guid` int(10) unsigned NOT NULL DEFAULT '0',
  `memberGuid` int(10) unsigned NOT NULL DEFAULT '0',
  `memberFlags` tinyint(3) unsigned NOT NULL DEFAULT '0',
  `subgroup` tinyint(3) unsigned NOT NULL DEFAULT '0',
  `roles` tinyint(3) unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`memberGuid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='Groups';

/*Data for the table `group_member` */

insert  into `group_member`(`guid`,`memberGuid`,`memberFlags`,`subgroup`,`roles`) values 
(1,6315,0,0,0),
(8,6316,0,0,0),
(1,6317,0,0,0),
(8,6318,0,0,0),
(1,6319,0,0,0),
(8,6320,0,0,0),
(1,6321,0,0,0),
(8,6322,0,0,0),
(1,6323,0,0,0),
(8,6324,0,0,0),
(9,6325,0,0,0),
(10,6326,0,0,0),
(9,6327,0,0,0),
(10,6328,0,0,0),
(9,6329,0,0,0),
(10,6330,0,0,0),
(9,6331,0,0,0),
(10,6332,0,0,0),
(9,6333,0,0,0),
(10,6334,0,0,0),
(11,6335,0,0,0),
(12,6336,0,0,0),
(11,6337,0,0,0),
(12,6338,0,0,0),
(11,6339,0,0,0),
(12,6340,0,0,0),
(11,6341,0,0,0),
(12,6342,0,0,0),
(11,6343,0,0,0),
(12,6344,0,0,0);

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
