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

/*Table structure for table `item_script_names` */

DROP TABLE IF EXISTS `item_script_names`;

CREATE TABLE `item_script_names` (
  `Id` int(10) unsigned NOT NULL,
  `ScriptName` varchar(64) NOT NULL,
  PRIMARY KEY (`Id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8 ROW_FORMAT=DYNAMIC;

/*Data for the table `item_script_names` */

insert  into `item_script_names`(`Id`,`ScriptName`) values 
(24538,'item_only_for_flight'),
(30175,'item_gor_dreks_ointment'),
(31088,'item_tainted_core'),
(31742,'item_nether_wraith_beacon'),
(34475,'item_only_for_flight'),
(34489,'item_only_for_flight'),
(33098,'item_petrov_cluster_bombs'),
(35127,'item_pile_fake_furs'),
(35228,'item_dehta_trap_smasher'),
(35704,'item_incendiary_explosives'),
(35850,'item_Trident_of_Nazjan'),
(39878,'item_mysterious_egg'),
(44717,'item_disgusting_jar'),
(35205,'internalitemhandler'),
(35214,'internalitemhandler'),
(53510,'item_captured_frog'),
(49867,'423'),
(5397,'item_defias_gunpowder'),
(28769,'item_keystone_pilot'),
(1007000,'item_keystone_pilot'),
(1007001,'item_keystone_pilot'),
(1007002,'item_keystone_pilot'),
(1007003,'item_keystone_pilot'),
(1007004,'item_keystone_pilot'),
(1007005,'item_keystone_pilot'),
(1007006,'item_keystone_pilot'),
(1007007,'item_keystone_pilot'),
(1007008,'item_keystone_pilot'),
(1007009,'item_keystone_pilot'),
(1007010,'item_keystone_pilot'),
(1007011,'item_keystone_pilot'),
(1007012,'item_keystone_pilot'),
(1007013,'item_keystone_pilot'),
(1007014,'item_keystone_pilot'),
(1007015,'item_keystone_pilot'),
(1007016,'item_keystone_pilot'),
(1007017,'item_keystone_pilot'),
(1007018,'item_keystone_pilot'),
(1007019,'item_keystone_pilot'),
(1007020,'item_keystone_pilot'),
(1007021,'item_keystone_pilot'),
(1007022,'item_keystone_pilot'),
(1007023,'item_keystone_pilot'),
(1007024,'item_keystone_pilot'),
(1007025,'item_keystone_pilot'),
(1007026,'item_keystone_pilot'),
(1007027,'item_keystone_pilot'),
(1007028,'item_keystone_pilot'),
(1007029,'item_keystone_pilot'),
(1007030,'item_keystone_pilot'),
(1007031,'item_keystone_pilot'),
(1007032,'item_keystone_pilot'),
(1007033,'item_keystone_pilot'),
(1007034,'item_keystone_pilot'),
(1007035,'item_keystone_pilot'),
(1007036,'item_keystone_pilot'),
(1007037,'item_keystone_pilot'),
(1007038,'item_keystone_pilot'),
(1007039,'item_keystone_pilot'),
(1007040,'item_keystone_pilot'),
(1007041,'item_keystone_pilot'),
(1007042,'item_keystone_pilot'),
(1007043,'item_keystone_pilot'),
(1007044,'item_keystone_pilot'),
(1007045,'item_keystone_pilot'),
(1007046,'item_keystone_pilot'),
(1007047,'item_keystone_pilot'),
(1007048,'item_keystone_pilot'),
(1007049,'item_keystone_pilot'),
(1007050,'item_keystone_pilot'),
(1007051,'item_keystone_pilot'),
(1007052,'item_keystone_pilot'),
(1007053,'item_keystone_pilot'),
(1007054,'item_keystone_pilot'),
(1007055,'item_keystone_pilot'),
(1007056,'item_keystone_pilot'),
(1007057,'item_keystone_pilot');

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
