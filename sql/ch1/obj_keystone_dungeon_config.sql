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

/*Table structure for table `keystone_dungeon_config` */

DROP TABLE IF EXISTS `keystone_dungeon_config`;

CREATE TABLE `keystone_dungeon_config` (
  `map_id` smallint(5) unsigned NOT NULL,
  `enabled` tinyint(1) NOT NULL DEFAULT '0',
  `time_limit_seconds` smallint(5) unsigned NOT NULL,
  `required_forces` int(10) unsigned NOT NULL DEFAULT '10000',
  `health_damage_multiplier_per_level` decimal(6,4) NOT NULL DEFAULT '1.0800',
  `min_keystone_level` tinyint(3) unsigned NOT NULL DEFAULT '2',
  `max_keystone_level` tinyint(3) unsigned NOT NULL DEFAULT '30',
  `two_upgrade_remaining_percent` tinyint(3) unsigned NOT NULL DEFAULT '40',
  `three_upgrade_remaining_percent` tinyint(3) unsigned NOT NULL DEFAULT '60',
  PRIMARY KEY (`map_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

/*Data for the table `keystone_dungeon_config` */

insert  into `keystone_dungeon_config`(`map_id`,`enabled`,`time_limit_seconds`,`required_forces`,`health_damage_multiplier_per_level`,`min_keystone_level`,`max_keystone_level`,`two_upgrade_remaining_percent`,`three_upgrade_remaining_percent`) values 
(645,1,1800,140,1.0800,2,20,40,60),
(657,0,1800,43,1.0800,2,20,40,60),
(725,1,1800,223,1.0800,2,20,40,60);

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
