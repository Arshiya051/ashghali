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

/*Table structure for table `keystone_audit_boss_templates` */

DROP TABLE IF EXISTS `keystone_audit_boss_templates`;

CREATE TABLE `keystone_audit_boss_templates` (
  `snapshot_id` bigint(20) unsigned NOT NULL,
  `captured_at` datetime NOT NULL DEFAULT '0000-00-00 00:00:00',
  `map_id` int(1) unsigned NOT NULL DEFAULT '0',
  `difficulty_mask` int(1) unsigned NOT NULL DEFAULT '0',
  `boss_id` int(1) unsigned NOT NULL DEFAULT '0',
  `creature_entry` int(1) unsigned NOT NULL DEFAULT '0',
  `creature_name` varchar(255) CHARACTER SET utf8 DEFAULT NULL,
  `readiness` varchar(64) CHARACTER SET utf8 DEFAULT NULL
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

/*Data for the table `keystone_audit_boss_templates` */

insert  into `keystone_audit_boss_templates`(`snapshot_id`,`captured_at`,`map_id`,`difficulty_mask`,`boss_id`,`creature_entry`,`creature_name`,`readiness`) values 
(4294967295,'2026-12-19 17:59:14',645,3,0,39665,'Rom ogg Bonecrusher','OK'),
(4294967295,'2026-12-19 17:59:14',645,3,1,39679,'Corla, Herald of Twilight','OK'),
(4294967295,'2026-12-19 17:59:14',645,3,2,39698,'Karsh Steelbender','OK'),
(4294967295,'2026-12-19 17:59:14',645,3,3,39700,'Beauty','OK'),
(4294967295,'2026-12-19 17:59:14',645,3,4,39705,'Ascendant Lord Obsidius','OK'),
(4294967295,'2026-12-19 17:59:14',725,1,2,42188,'Ozruk','OK'),
(4294967295,'2026-12-19 17:59:14',725,1,3,42333,'High Priestess Azil','OK'),
(4294967295,'2026-12-19 17:59:14',725,1,1,43214,'Slabhide','OK'),
(4294967295,'2026-12-19 17:59:14',725,1,0,43438,'Corborus','OK'),
(4294967295,'2026-12-19 17:59:14',725,2,1,49538,'Slabhide (H)','OK'),
(4294967295,'2026-12-19 17:59:14',725,2,3,49624,'High Priestess Azil (H)','OK'),
(4294967295,'2026-12-19 17:59:14',725,2,0,49642,'Corborus (H)','OK'),
(4294967295,'2026-12-19 17:59:14',725,2,2,49654,'Ozruk (H)','OK'),
(4294967295,'2026-12-19 17:59:14',725,3,2,42188,'Ozruk','OK'),
(4294967295,'2026-12-19 17:59:14',725,3,3,42333,'High Priestess Azil','OK'),
(4294967295,'2026-12-19 17:59:14',725,3,1,43214,'Slabhide','OK'),
(4294967295,'2026-12-19 17:59:14',725,3,0,43438,'Corborus','OK'),
(4294967295,'2026-12-19 18:02:14',645,3,0,39665,'Rom ogg Bonecrusher','OK'),
(4294967295,'2026-12-19 18:02:14',645,3,1,39679,'Corla, Herald of Twilight','OK'),
(4294967295,'2026-12-19 18:02:14',645,3,2,39698,'Karsh Steelbender','OK'),
(4294967295,'2026-12-19 18:02:14',645,3,3,39700,'Beauty','OK'),
(4294967295,'2026-12-19 18:02:14',645,3,4,39705,'Ascendant Lord Obsidius','OK'),
(4294967295,'2026-12-19 18:02:14',725,1,2,42188,'Ozruk','OK'),
(4294967295,'2026-12-19 18:02:14',725,1,3,42333,'High Priestess Azil','OK'),
(4294967295,'2026-12-19 18:02:14',725,1,1,43214,'Slabhide','OK'),
(4294967295,'2026-12-19 18:02:14',725,1,0,43438,'Corborus','OK'),
(4294967295,'2026-12-19 18:02:14',725,2,1,49538,'Slabhide (H)','OK'),
(4294967295,'2026-12-19 18:02:14',725,2,3,49624,'High Priestess Azil (H)','OK'),
(4294967295,'2026-12-19 18:02:14',725,2,0,49642,'Corborus (H)','OK'),
(4294967295,'2026-12-19 18:02:14',725,2,2,49654,'Ozruk (H)','OK'),
(4294967295,'2026-12-19 18:02:14',725,3,2,42188,'Ozruk','OK'),
(4294967295,'2026-12-19 18:02:14',725,3,3,42333,'High Priestess Azil','OK'),
(4294967295,'2026-12-19 18:02:14',725,3,1,43214,'Slabhide','OK'),
(4294967295,'2026-12-19 18:02:14',725,3,0,43438,'Corborus','OK');

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
