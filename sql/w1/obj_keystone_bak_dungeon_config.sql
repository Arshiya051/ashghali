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

/*Table structure for table `keystone_bak_dungeon_config` */

DROP TABLE IF EXISTS `keystone_bak_dungeon_config`;

CREATE TABLE `keystone_bak_dungeon_config` (
  `snapshot_id` bigint(20) unsigned NOT NULL,
  `captured_at` datetime NOT NULL DEFAULT '0000-00-00 00:00:00',
  `map_id` smallint(5) unsigned NOT NULL,
  `enabled` tinyint(1) NOT NULL DEFAULT '0',
  `time_limit_seconds` smallint(5) unsigned NOT NULL,
  `required_forces` int(10) unsigned NOT NULL DEFAULT '10000',
  `health_damage_multiplier_per_level` decimal(6,4) NOT NULL DEFAULT '1.0800',
  `min_keystone_level` tinyint(3) unsigned NOT NULL DEFAULT '2',
  `max_keystone_level` tinyint(3) unsigned NOT NULL DEFAULT '30',
  `two_upgrade_remaining_percent` tinyint(3) unsigned NOT NULL DEFAULT '40',
  `three_upgrade_remaining_percent` tinyint(3) unsigned NOT NULL DEFAULT '60'
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

/*Data for the table `keystone_bak_dungeon_config` */

insert  into `keystone_bak_dungeon_config`(`snapshot_id`,`captured_at`,`map_id`,`enabled`,`time_limit_seconds`,`required_forces`,`health_damage_multiplier_per_level`,`min_keystone_level`,`max_keystone_level`,`two_upgrade_remaining_percent`,`three_upgrade_remaining_percent`) values 
(4294967295,'2026-12-19 17:58:53',645,0,1800,140,1.0800,2,30,40,60),
(4294967295,'2026-12-19 17:58:53',725,0,1800,223,1.0800,2,30,40,60),
(4294967295,'2026-12-19 17:59:14',645,0,1800,140,1.0800,2,30,40,60),
(4294967295,'2026-12-19 17:59:14',725,0,1800,223,1.0800,2,30,40,60),
(4294967295,'2026-12-19 18:02:14',645,0,1800,140,1.0800,2,30,40,60),
(4294967295,'2026-12-19 18:02:14',725,0,1800,223,1.0800,2,30,40,60);

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
