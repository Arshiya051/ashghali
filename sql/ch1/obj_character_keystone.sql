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

/*Table structure for table `character_keystone` */

DROP TABLE IF EXISTS `character_keystone`;

CREATE TABLE `character_keystone` (
  `guid` int(10) unsigned NOT NULL,
  `item_guid` int(10) unsigned NOT NULL,
  `map_id` smallint(5) unsigned NOT NULL DEFAULT '0',
  `keystone_level` tinyint(3) unsigned NOT NULL DEFAULT '2',
  `is_depleted` tinyint(1) NOT NULL DEFAULT '0',
  `active_run_id` bigint(20) unsigned DEFAULT NULL,
  `created_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`guid`),
  UNIQUE KEY `uq_character_keystone_item` (`item_guid`),
  KEY `idx_character_keystone_map_level` (`map_id`,`keystone_level`),
  KEY `idx_character_keystone_active_run` (`active_run_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

/*Data for the table `character_keystone` */

insert  into `character_keystone`(`guid`,`item_guid`,`map_id`,`keystone_level`,`is_depleted`,`active_run_id`,`created_at`,`updated_at`) values 
(38,9262438,725,2,0,NULL,'2026-12-20 04:20:38','2026-12-20 04:20:38'),
(92,9285145,645,2,0,NULL,'2026-12-21 03:20:52','2026-12-21 03:42:45'),
(147,9284049,725,2,0,NULL,'2026-12-21 03:44:11','2026-12-21 03:44:11'),
(151,9269930,645,7,1,NULL,'2026-12-19 10:05:15','2026-12-21 04:44:06'),
(229,9248389,725,2,0,NULL,'2026-12-19 10:51:54','2026-12-20 08:20:00'),
(2994,9264876,725,3,0,NULL,'2026-12-20 04:37:03','2026-12-20 05:03:12'),
(6313,9289963,725,5,0,NULL,'2026-12-21 04:08:25','2026-12-21 04:51:10');

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
