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

/*Table structure for table `keystone_audit_force_entries` */

DROP TABLE IF EXISTS `keystone_audit_force_entries`;

CREATE TABLE `keystone_audit_force_entries` (
  `snapshot_id` bigint(20) unsigned NOT NULL,
  `captured_at` datetime NOT NULL DEFAULT '0000-00-00 00:00:00',
  `map_id` int(1) unsigned NOT NULL DEFAULT '0',
  `difficulty_mask` int(1) unsigned NOT NULL DEFAULT '0',
  `creature_entry` int(1) unsigned NOT NULL DEFAULT '0',
  `creature_name` varchar(255) CHARACTER SET utf8 DEFAULT NULL,
  `forces_value` int(1) unsigned NOT NULL DEFAULT '0',
  `matching_live_spawns` int(1) unsigned NOT NULL DEFAULT '0',
  `readiness` varchar(64) CHARACTER SET utf8 DEFAULT NULL
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

/*Data for the table `keystone_audit_force_entries` */

insert  into `keystone_audit_force_entries`(`snapshot_id`,`captured_at`,`map_id`,`difficulty_mask`,`creature_entry`,`creature_name`,`forces_value`,`matching_live_spawns`,`readiness`) values 
(4294967295,'2026-12-19 17:59:14',645,3,39670,'Raz the Crazed',5,2,'OK'),
(4294967295,'2026-12-19 17:59:14',645,3,39708,'Twilight Flame Caller',1,14,'OK'),
(4294967295,'2026-12-19 17:59:14',645,3,39978,'Twilight Torturer',1,8,'OK'),
(4294967295,'2026-12-19 17:59:14',645,3,39980,'Twilight Sadist',1,4,'OK'),
(4294967295,'2026-12-19 17:59:14',645,3,39982,'Crazed Mage',1,6,'OK'),
(4294967295,'2026-12-19 17:59:14',645,3,39985,'Mad Prisoner',1,9,'OK'),
(4294967295,'2026-12-19 17:59:14',645,3,39987,'Evolved Twilight Zealot',1,18,'OK'),
(4294967295,'2026-12-19 17:59:14',645,3,39990,'Twilight Zealot',1,16,'OK'),
(4294967295,'2026-12-19 17:59:14',645,3,39994,'Conflagration',1,2,'OK'),
(4294967295,'2026-12-19 17:59:14',645,3,40004,'Quicksilver',1,27,'OK'),
(4294967295,'2026-12-19 17:59:14',645,3,40017,'Twilight Element Warden',1,7,'OK'),
(4294967295,'2026-12-19 17:59:14',645,3,40019,'Twilight Obsidian Borer',1,14,'OK'),
(4294967295,'2026-12-19 17:59:14',645,3,40021,'Incendiary Spark',1,7,'OK'),
(4294967295,'2026-12-19 17:59:14',645,3,40023,'Defiled Earth Rager',1,4,'OK'),
(4294967295,'2026-12-19 17:59:14',645,3,40084,'Bellows Slave',1,27,'OK'),
(4294967295,'2026-12-19 17:59:14',645,3,50284,'Twilight Zealot',1,2,'OK'),
(4294967295,'2026-12-19 17:59:14',725,1,42428,'Devout Follower',1,100,'OK'),
(4294967295,'2026-12-19 17:59:14',725,1,42691,'Stonecore Rift Conjurer',1,15,'OK'),
(4294967295,'2026-12-19 17:59:14',725,1,42692,'Stonecore Bruiser',1,5,'OK'),
(4294967295,'2026-12-19 17:59:14',725,1,42695,'Stonecore Sentry',1,5,'OK'),
(4294967295,'2026-12-19 17:59:14',725,1,42696,'Stonecore Warbringer',1,32,'OK'),
(4294967295,'2026-12-19 17:59:14',725,1,42789,'Stonecore Magmalord',1,10,'OK'),
(4294967295,'2026-12-19 17:59:14',725,1,42808,'Stonecore Flayer',1,27,'OK'),
(4294967295,'2026-12-19 17:59:14',725,1,42810,'Crystalspawn Giant',1,3,'OK'),
(4294967295,'2026-12-19 17:59:14',725,1,42845,'Rock Borer',1,44,'OK'),
(4294967295,'2026-12-19 17:59:14',725,1,43430,'Stonecore Berserker',1,3,'OK'),
(4294967295,'2026-12-19 17:59:14',725,1,43537,'Stonecore Earthshaper',1,4,'OK'),
(4294967295,'2026-12-19 17:59:14',725,1,43662,'Unbound Earth Rager',1,13,'OK'),
(4294967295,'2026-12-19 17:59:14',725,2,49647,'Crystalspawn Giant (H)',1,3,'OK'),
(4294967295,'2026-12-19 17:59:14',725,2,49648,'Devout Follower (H)',1,100,'OK'),
(4294967295,'2026-12-19 17:59:14',725,2,49655,'Rock Borer (H)',1,49,'OK'),
(4294967295,'2026-12-19 17:59:14',725,2,49660,'Stonecore Berserker (H)',1,5,'OK'),
(4294967295,'2026-12-19 17:59:14',725,2,49661,'Stonecore Bruiser (H)',1,5,'OK'),
(4294967295,'2026-12-19 17:59:14',725,2,49662,'Stonecore Earthshaper (H)',1,6,'OK'),
(4294967295,'2026-12-19 17:59:14',725,2,49663,'Stonecore Flayer (H)',1,29,'OK'),
(4294967295,'2026-12-19 17:59:14',725,2,49664,'Stonecore Magmalord (H)',1,10,'OK'),
(4294967295,'2026-12-19 17:59:14',725,2,49665,'Stonecore Rift Conjurer (H)',1,15,'OK'),
(4294967295,'2026-12-19 17:59:14',725,2,49666,'Stonecore Sentry (H)',1,5,'OK'),
(4294967295,'2026-12-19 17:59:14',725,2,49667,'Stonecore Warbringer (H)',1,33,'OK'),
(4294967295,'2026-12-19 17:59:14',725,2,49669,'Unbound Earth Rager (H)',1,18,'OK'),
(4294967295,'2026-12-19 18:02:14',645,3,39670,'Raz the Crazed',5,2,'OK'),
(4294967295,'2026-12-19 18:02:14',645,3,39708,'Twilight Flame Caller',1,14,'OK'),
(4294967295,'2026-12-19 18:02:14',645,3,39978,'Twilight Torturer',1,8,'OK'),
(4294967295,'2026-12-19 18:02:14',645,3,39980,'Twilight Sadist',1,4,'OK'),
(4294967295,'2026-12-19 18:02:14',645,3,39982,'Crazed Mage',1,6,'OK'),
(4294967295,'2026-12-19 18:02:14',645,3,39985,'Mad Prisoner',1,9,'OK'),
(4294967295,'2026-12-19 18:02:14',645,3,39987,'Evolved Twilight Zealot',1,18,'OK'),
(4294967295,'2026-12-19 18:02:14',645,3,39990,'Twilight Zealot',1,16,'OK'),
(4294967295,'2026-12-19 18:02:14',645,3,39994,'Conflagration',1,2,'OK'),
(4294967295,'2026-12-19 18:02:14',645,3,40004,'Quicksilver',1,27,'OK'),
(4294967295,'2026-12-19 18:02:14',645,3,40017,'Twilight Element Warden',1,7,'OK'),
(4294967295,'2026-12-19 18:02:14',645,3,40019,'Twilight Obsidian Borer',1,14,'OK'),
(4294967295,'2026-12-19 18:02:14',645,3,40021,'Incendiary Spark',1,7,'OK'),
(4294967295,'2026-12-19 18:02:14',645,3,40023,'Defiled Earth Rager',1,4,'OK'),
(4294967295,'2026-12-19 18:02:14',645,3,40084,'Bellows Slave',1,27,'OK'),
(4294967295,'2026-12-19 18:02:14',645,3,50284,'Twilight Zealot',1,2,'OK'),
(4294967295,'2026-12-19 18:02:14',725,1,42428,'Devout Follower',1,100,'OK'),
(4294967295,'2026-12-19 18:02:14',725,1,42691,'Stonecore Rift Conjurer',1,15,'OK'),
(4294967295,'2026-12-19 18:02:14',725,1,42692,'Stonecore Bruiser',1,5,'OK'),
(4294967295,'2026-12-19 18:02:14',725,1,42695,'Stonecore Sentry',1,5,'OK'),
(4294967295,'2026-12-19 18:02:14',725,1,42696,'Stonecore Warbringer',1,32,'OK'),
(4294967295,'2026-12-19 18:02:14',725,1,42789,'Stonecore Magmalord',1,10,'OK'),
(4294967295,'2026-12-19 18:02:14',725,1,42808,'Stonecore Flayer',1,27,'OK'),
(4294967295,'2026-12-19 18:02:14',725,1,42810,'Crystalspawn Giant',1,3,'OK'),
(4294967295,'2026-12-19 18:02:14',725,1,42845,'Rock Borer',1,44,'OK'),
(4294967295,'2026-12-19 18:02:14',725,1,43430,'Stonecore Berserker',1,3,'OK'),
(4294967295,'2026-12-19 18:02:14',725,1,43537,'Stonecore Earthshaper',1,4,'OK'),
(4294967295,'2026-12-19 18:02:14',725,1,43662,'Unbound Earth Rager',1,13,'OK'),
(4294967295,'2026-12-19 18:02:14',725,2,49647,'Crystalspawn Giant (H)',1,3,'OK'),
(4294967295,'2026-12-19 18:02:14',725,2,49648,'Devout Follower (H)',1,100,'OK'),
(4294967295,'2026-12-19 18:02:14',725,2,49655,'Rock Borer (H)',1,49,'OK'),
(4294967295,'2026-12-19 18:02:14',725,2,49660,'Stonecore Berserker (H)',1,5,'OK'),
(4294967295,'2026-12-19 18:02:14',725,2,49661,'Stonecore Bruiser (H)',1,5,'OK'),
(4294967295,'2026-12-19 18:02:14',725,2,49662,'Stonecore Earthshaper (H)',1,6,'OK'),
(4294967295,'2026-12-19 18:02:14',725,2,49663,'Stonecore Flayer (H)',1,29,'OK'),
(4294967295,'2026-12-19 18:02:14',725,2,49664,'Stonecore Magmalord (H)',1,10,'OK'),
(4294967295,'2026-12-19 18:02:14',725,2,49665,'Stonecore Rift Conjurer (H)',1,15,'OK'),
(4294967295,'2026-12-19 18:02:14',725,2,49666,'Stonecore Sentry (H)',1,5,'OK'),
(4294967295,'2026-12-19 18:02:14',725,2,49667,'Stonecore Warbringer (H)',1,33,'OK'),
(4294967295,'2026-12-19 18:02:14',725,2,49669,'Unbound Earth Rager (H)',1,18,'OK');

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
