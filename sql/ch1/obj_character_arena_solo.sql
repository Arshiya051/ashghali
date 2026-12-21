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

/*Table structure for table `character_arena_solo` */

DROP TABLE IF EXISTS `character_arena_solo`;

CREATE TABLE `character_arena_solo` (
  `guid` int(10) unsigned NOT NULL,
  `arena_type` tinyint(3) unsigned NOT NULL,
  `rating` int(10) unsigned NOT NULL DEFAULT '1000',
  `mmr` int(10) unsigned NOT NULL DEFAULT '1000',
  `week_games` int(10) unsigned NOT NULL DEFAULT '0',
  `week_wins` int(10) unsigned NOT NULL DEFAULT '0',
  `season_games` int(10) unsigned NOT NULL DEFAULT '0',
  `season_wins` int(10) unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`guid`,`arena_type`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;

/*Data for the table `character_arena_solo` */

insert  into `character_arena_solo`(`guid`,`arena_type`,`rating`,`mmr`,`week_games`,`week_wins`,`season_games`,`season_wins`) values 
(45,3,1156,1556,2,2,2,2),
(92,2,1251,1573,5,4,5,4),
(92,3,1706,1859,22,20,22,20),
(92,5,1114,1451,6,2,6,2),
(101,3,1313,1639,5,5,5,5),
(151,3,1206,1559,4,3,4,3),
(162,3,1080,1507,2,1,2,1),
(229,5,994,1476,1,0,1,0),
(247,2,1125,1478,5,2,5,2),
(247,3,1206,1455,11,4,11,4),
(247,5,1191,1505,6,3,6,3),
(286,3,1388,1692,7,7,7,7);

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
