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

/*Table structure for table `arena_team_member` */

DROP TABLE IF EXISTS `arena_team_member`;

CREATE TABLE `arena_team_member` (
  `arenaTeamId` int(10) unsigned NOT NULL DEFAULT '0',
  `guid` int(10) unsigned NOT NULL DEFAULT '0',
  `weekGames` smallint(5) unsigned NOT NULL DEFAULT '0',
  `weekWins` smallint(5) unsigned NOT NULL DEFAULT '0',
  `seasonGames` smallint(5) unsigned NOT NULL DEFAULT '0',
  `seasonWins` smallint(5) unsigned NOT NULL DEFAULT '0',
  `personalRating` smallint(5) unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`arenaTeamId`,`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;

/*Data for the table `arena_team_member` */

insert  into `arena_team_member`(`arenaTeamId`,`guid`,`weekGames`,`weekWins`,`seasonGames`,`seasonWins`,`personalRating`) values 
(15,219,0,0,0,0,0),
(15,223,0,0,0,0,0),
(19,41,0,0,0,0,0),
(20,98,0,0,0,0,0),
(39,280,0,0,0,0,0),
(39,282,0,0,0,0,0),
(72,151,0,0,3,2,192),
(81,151,0,0,1,1,96),
(86,92,0,0,44,43,2208),
(86,101,0,0,32,32,2203),
(94,151,0,0,0,0,0),
(94,1895,0,0,0,0,0),
(101,162,1,1,1,1,96),
(103,162,0,0,0,0,0),
(111,92,0,0,14,11,1056),
(111,101,2,0,9,5,480),
(113,159,0,0,0,0,0),
(114,247,3,1,3,1,96),
(117,3801,2,2,2,2,192),
(118,3801,0,0,0,0,0),
(120,3801,0,0,0,0,0),
(121,150,3,2,3,2,192),
(122,150,0,0,0,0,0),
(130,45,0,0,0,0,0),
(133,45,0,0,0,0,0);

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
