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

/*Table structure for table `keystone_backup_runs` */

DROP TABLE IF EXISTS `keystone_backup_runs`;

CREATE TABLE `keystone_backup_runs` (
  `snapshot_id` bigint(20) unsigned NOT NULL,
  `captured_at` datetime NOT NULL,
  `source_world_schema` varchar(64) NOT NULL,
  `source_characters_schema` varchar(64) NOT NULL,
  `notes` varchar(255) NOT NULL,
  PRIMARY KEY (`snapshot_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;

/*Data for the table `keystone_backup_runs` */

insert  into `keystone_backup_runs`(`snapshot_id`,`captured_at`,`source_world_schema`,`source_characters_schema`,`notes`) values 
(1797690533707,'2026-12-19 17:58:53','world1','characters1','Keystone pilot full readiness backup and audit; maps 645 and 725'),
(1797690554458,'2026-12-19 17:59:14','world1','characters1','Keystone pilot full readiness backup and audit; maps 645 and 725'),
(1797690734740,'2026-12-19 18:02:14','world1','characters1','Keystone pilot full readiness backup and audit; maps 645 and 725');

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
