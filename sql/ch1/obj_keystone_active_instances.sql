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

/*Table structure for table `keystone_active_instances` */

DROP TABLE IF EXISTS `keystone_active_instances`;

CREATE TABLE `keystone_active_instances` (
  `map_id` smallint(5) unsigned NOT NULL,
  `instance_id` int(10) unsigned NOT NULL,
  `run_id` bigint(20) unsigned NOT NULL,
  `key_owner_guid` int(10) unsigned NOT NULL,
  `key_item_guid` int(10) unsigned NOT NULL,
  `created_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`map_id`,`instance_id`),
  UNIQUE KEY `uq_keystone_active_run` (`run_id`),
  UNIQUE KEY `uq_keystone_active_item` (`key_owner_guid`,`key_item_guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

/*Data for the table `keystone_active_instances` */

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
