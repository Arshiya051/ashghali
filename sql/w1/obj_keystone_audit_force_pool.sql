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

/*Table structure for table `keystone_audit_force_pool` */

DROP TABLE IF EXISTS `keystone_audit_force_pool`;

CREATE TABLE `keystone_audit_force_pool` (
  `snapshot_id` bigint(20) unsigned NOT NULL,
  `captured_at` datetime NOT NULL DEFAULT '0000-00-00 00:00:00',
  `map_id` int(1) unsigned NOT NULL DEFAULT '0',
  `difficulty_mask` int(1) unsigned NOT NULL DEFAULT '0',
  `required_forces` int(1) unsigned NOT NULL DEFAULT '0',
  `available_forces` decimal(20,2) NOT NULL DEFAULT '0.00',
  `readiness` varchar(64) CHARACTER SET utf8 DEFAULT NULL
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

/*Data for the table `keystone_audit_force_pool` */

insert  into `keystone_audit_force_pool`(`snapshot_id`,`captured_at`,`map_id`,`difficulty_mask`,`required_forces`,`available_forces`,`readiness`) values 
(4294967295,'2026-12-19 17:59:14',645,1,140,175.00,'OK'),
(4294967295,'2026-12-19 17:59:14',645,2,140,175.00,'OK'),
(4294967295,'2026-12-19 17:59:14',725,1,223,261.00,'OK'),
(4294967295,'2026-12-19 17:59:14',725,2,223,278.00,'OK'),
(4294967295,'2026-12-19 18:02:14',645,1,140,175.00,'OK'),
(4294967295,'2026-12-19 18:02:14',645,2,140,175.00,'OK'),
(4294967295,'2026-12-19 18:02:14',725,1,223,261.00,'OK'),
(4294967295,'2026-12-19 18:02:14',725,2,223,278.00,'OK');

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
