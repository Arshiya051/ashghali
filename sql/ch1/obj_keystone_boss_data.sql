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

/*Table structure for table `keystone_boss_data` */

DROP TABLE IF EXISTS `keystone_boss_data`;

CREATE TABLE `keystone_boss_data` (
  `map_id` smallint(5) unsigned NOT NULL,
  `difficulty_mask` tinyint(3) unsigned NOT NULL DEFAULT '1',
  `boss_id` tinyint(3) unsigned NOT NULL,
  `creature_entry` int(10) unsigned NOT NULL,
  `display_order` tinyint(3) unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`map_id`,`difficulty_mask`,`boss_id`),
  UNIQUE KEY `uq_keystone_boss_entry` (`map_id`,`difficulty_mask`,`creature_entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

/*Data for the table `keystone_boss_data` */

insert  into `keystone_boss_data`(`map_id`,`difficulty_mask`,`boss_id`,`creature_entry`,`display_order`) values 
(645,3,0,39665,0),
(645,3,1,39679,1),
(645,3,2,39698,2),
(645,3,3,39700,3),
(645,3,4,39705,4),
(657,3,0,43878,0),
(657,3,1,43873,1),
(657,3,2,43875,2),
(725,1,0,43438,0),
(725,1,1,43214,1),
(725,1,2,42188,2),
(725,1,3,42333,3),
(725,2,0,49642,0),
(725,2,1,49538,1),
(725,2,2,49654,2),
(725,2,3,49624,3),
(725,3,0,43438,0),
(725,3,1,43214,1),
(725,3,2,42188,2),
(725,3,3,42333,3);

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
