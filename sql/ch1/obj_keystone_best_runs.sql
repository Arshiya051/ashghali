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

/*Table structure for table `keystone_best_runs` */

DROP TABLE IF EXISTS `keystone_best_runs`;

CREATE TABLE `keystone_best_runs` (
  `character_guid` int(10) unsigned NOT NULL,
  `map_id` smallint(5) unsigned NOT NULL,
  `best_level` tinyint(3) unsigned NOT NULL DEFAULT '0',
  `best_time_ms` int(10) unsigned NOT NULL DEFAULT '0',
  `completed_at` datetime NOT NULL,
  PRIMARY KEY (`character_guid`,`map_id`),
  KEY `idx_keystone_best_map_level` (`map_id`,`best_level`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

/*Data for the table `keystone_best_runs` */

insert  into `keystone_best_runs`(`character_guid`,`map_id`,`best_level`,`best_time_ms`,`completed_at`) values 
(151,725,7,171204,'2026-12-20 23:21:41'),
(2994,725,3,1520540,'2026-12-20 05:03:12'),
(6040,725,3,1520540,'2026-12-20 05:03:12'),
(6041,725,3,1520540,'2026-12-20 05:03:12'),
(6042,725,3,1520540,'2026-12-20 05:03:12'),
(6043,725,3,1520540,'2026-12-20 05:03:12'),
(6112,725,4,768930,'2026-12-20 18:52:09'),
(6113,725,4,768930,'2026-12-20 18:52:09'),
(6114,725,4,768930,'2026-12-20 18:52:09'),
(6115,725,4,768930,'2026-12-20 18:52:09'),
(6146,725,7,171204,'2026-12-20 23:21:41'),
(6147,725,7,171204,'2026-12-20 23:21:41'),
(6148,725,7,171204,'2026-12-20 23:21:41'),
(6149,725,7,171204,'2026-12-20 23:21:41'),
(6313,725,5,275700,'2026-12-21 04:51:10'),
(6348,725,5,275700,'2026-12-21 04:51:10'),
(6349,725,5,275700,'2026-12-21 04:51:10'),
(6350,725,5,275700,'2026-12-21 04:51:10');

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
