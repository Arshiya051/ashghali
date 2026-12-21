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

/*Table structure for table `keystone_audit_steward` */

DROP TABLE IF EXISTS `keystone_audit_steward`;

CREATE TABLE `keystone_audit_steward` (
  `snapshot_id` bigint(20) unsigned NOT NULL,
  `captured_at` datetime NOT NULL DEFAULT '0000-00-00 00:00:00',
  `npc_entry` int(1) unsigned NOT NULL DEFAULT '0',
  `npc_name` varchar(255) CHARACTER SET utf8 DEFAULT NULL,
  `npcflag` int(0) unsigned DEFAULT NULL,
  `script_name` varchar(255) CHARACTER SET utf8 DEFAULT NULL,
  `readiness` varchar(64) CHARACTER SET utf8 DEFAULT NULL
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

/*Data for the table `keystone_audit_steward` */

insert  into `keystone_audit_steward`(`snapshot_id`,`captured_at`,`npc_entry`,`npc_name`,`npcflag`,`script_name`,`readiness`) values 
(4294967295,'2026-12-19 17:59:14',900001,'Keystone Steward',1,'npc_keystone_steward','OK'),
(4294967295,'2026-12-19 18:02:14',900001,'Keystone Steward',1,'npc_keystone_steward','OK');

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
