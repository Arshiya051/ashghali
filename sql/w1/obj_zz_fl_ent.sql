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

/*Table structure for table `zz_fl_ent` */

DROP TABLE IF EXISTS `zz_fl_ent`;

CREATE TABLE `zz_fl_ent` (
  `boss` varchar(20) NOT NULL,
  `diff` tinyint(4) NOT NULL,
  `entry` int(11) NOT NULL
) ENGINE=MyISAM DEFAULT CHARSET=latin1;

/*Data for the table `zz_fl_ent` */

insert  into `zz_fl_ent`(`boss`,`diff`,`entry`) values 
('shannox',0,53691),
('shannox',0,53979),
('shannox',1,54079),
('shannox',1,54080),
('rhyolith',0,52558),
('rhyolith',0,52559),
('rhyolith',1,52560),
('rhyolith',1,52561),
('bethtilac',0,52498),
('bethtilac',0,52499),
('bethtilac',1,53577),
('bethtilac',1,53578),
('alysrazor',0,52530),
('alysrazor',0,54044),
('alysrazor',1,54045),
('alysrazor',1,54046),
('baleroc',0,53494),
('baleroc',0,53496),
('baleroc',1,53588),
('baleroc',1,53589),
('staghelm',0,52571),
('staghelm',0,53856),
('staghelm',1,53857),
('staghelm',1,53858),
('ragnaros_npc',0,52409),
('ragnaros_npc',0,53797),
('ragnaros_npc',1,53798),
('ragnaros_npc',1,53799),
('ragnaros_chest',0,208967),
('ragnaros_chest',0,209261),
('ragnaros_chest',1,208936),
('ragnaros_chest',1,208937);

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
