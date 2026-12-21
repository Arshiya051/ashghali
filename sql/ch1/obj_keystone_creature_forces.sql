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

/*Table structure for table `keystone_creature_forces` */

DROP TABLE IF EXISTS `keystone_creature_forces`;

CREATE TABLE `keystone_creature_forces` (
  `map_id` smallint(5) unsigned NOT NULL,
  `difficulty_mask` tinyint(3) unsigned NOT NULL DEFAULT '1',
  `creature_entry` int(10) unsigned NOT NULL,
  `forces_value` smallint(5) unsigned NOT NULL DEFAULT '1',
  `is_boss` tinyint(1) NOT NULL DEFAULT '0',
  PRIMARY KEY (`map_id`,`difficulty_mask`,`creature_entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

/*Data for the table `keystone_creature_forces` */

insert  into `keystone_creature_forces`(`map_id`,`difficulty_mask`,`creature_entry`,`forces_value`,`is_boss`) values 
(645,3,39670,5,0),
(645,3,39708,1,0),
(645,3,39978,1,0),
(645,3,39980,1,0),
(645,3,39982,1,0),
(645,3,39985,1,0),
(645,3,39987,1,0),
(645,3,39990,1,0),
(645,3,39994,1,0),
(645,3,40004,1,0),
(645,3,40017,1,0),
(645,3,40019,1,0),
(645,3,40021,1,0),
(645,3,40023,1,0),
(645,3,40084,1,0),
(645,3,50284,1,0),
(657,3,45477,1,0),
(657,3,45572,1,0),
(657,3,45704,1,0),
(657,3,45912,1,0),
(657,3,45915,1,0),
(657,3,45917,1,0),
(657,3,45919,1,0),
(657,3,45922,1,0),
(657,3,45928,1,0),
(657,3,45930,1,0),
(657,3,45935,1,0),
(725,1,42428,1,0),
(725,1,42691,1,0),
(725,1,42692,1,0),
(725,1,42695,1,0),
(725,1,42696,1,0),
(725,1,42789,1,0),
(725,1,42808,1,0),
(725,1,42810,1,0),
(725,1,42845,1,0),
(725,1,43430,1,0),
(725,1,43537,1,0),
(725,1,43662,1,0),
(725,2,49647,1,0),
(725,2,49648,1,0),
(725,2,49655,1,0),
(725,2,49660,1,0),
(725,2,49661,1,0),
(725,2,49662,1,0),
(725,2,49663,1,0),
(725,2,49664,1,0),
(725,2,49665,1,0),
(725,2,49666,1,0),
(725,2,49667,1,0),
(725,2,49669,1,0);

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
