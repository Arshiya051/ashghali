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

/*Table structure for table `arena_team` */

DROP TABLE IF EXISTS `arena_team`;

CREATE TABLE `arena_team` (
  `arenaTeamId` int(10) unsigned NOT NULL DEFAULT '0',
  `name` varchar(24) NOT NULL,
  `captainGuid` int(10) unsigned NOT NULL DEFAULT '0',
  `type` tinyint(3) unsigned NOT NULL DEFAULT '0',
  `rating` smallint(5) unsigned NOT NULL DEFAULT '0',
  `seasonGames` smallint(5) unsigned NOT NULL DEFAULT '0',
  `seasonWins` smallint(5) unsigned NOT NULL DEFAULT '0',
  `weekGames` smallint(5) unsigned NOT NULL DEFAULT '0',
  `weekWins` smallint(5) unsigned NOT NULL DEFAULT '0',
  `rank` int(10) unsigned NOT NULL DEFAULT '0',
  `backgroundColor` int(10) unsigned NOT NULL DEFAULT '0',
  `emblemColor` int(10) unsigned NOT NULL DEFAULT '0',
  `borderColor` int(10) unsigned NOT NULL DEFAULT '0',
  `emblemStyle` tinyint(3) unsigned NOT NULL DEFAULT '0',
  `borderStyle` tinyint(3) unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`arenaTeamId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8;

/*Data for the table `arena_team` */

insert  into `arena_team`(`arenaTeamId`,`name`,`captainGuid`,`type`,`rating`,`seasonGames`,`seasonWins`,`weekGames`,`weekWins`,`rank`,`backgroundColor`,`emblemColor`,`borderColor`,`emblemStyle`,`borderStyle`) values 
(15,'chortiha',219,2,0,0,0,0,0,0,4294966526,4278190080,4283375908,55,3),
(19,'Niff',41,2,0,0,0,0,0,0,4278519040,4294242546,4283633174,26,5),
(20,'parswow',98,2,0,0,0,0,0,0,4280248630,4286211635,4283900959,101,6),
(39,'Smoke',282,2,0,0,0,0,0,0,4278193062,4278950144,4291037991,71,4),
(72,'Eye 2x2',151,2,192,3,2,0,0,2,4294355082,4291281162,4287673455,5,2),
(81,'Eye 5x5',151,5,96,1,1,0,0,1,4285816700,4291648910,4279528215,5,2),
(86,'Vulcan 3x3',92,3,2208,44,43,0,0,1,4284647191,4294124490,4283592791,3,3),
(94,'hossein jon',151,3,0,0,0,0,0,0,4285074828,4281899432,4283041881,81,4),
(101,'Donttouchme 2x2',162,2,96,1,1,1,1,5,4284675676,4283682474,4290826273,5,3),
(103,'Donttouchme 3x3 2',162,3,0,0,0,0,0,0,4281827649,4281864849,4289696511,2,2),
(111,'cdc',92,2,1043,15,11,1,0,2,4281540912,4284396979,4281887636,61,2),
(113,'ashli',159,2,0,0,0,0,0,0,4284701793,4280917038,4288414515,44,1),
(114,'Eagel',247,2,96,3,1,3,1,4,4280093235,4293587711,4292205526,101,3),
(117,'safd',3801,2,192,2,2,2,2,4,4281868559,4294719552,4286100749,67,2),
(118,'sad',3801,3,0,0,0,0,0,0,4293436305,4278551211,4281023813,55,5),
(120,'hygb',3801,5,0,0,0,0,0,0,4292877040,4294112749,4286224683,68,1),
(121,'Driinter 2x2',150,2,288,3,3,3,3,2,4290154866,4286395481,4280271531,1,1),
(122,'fasdsd',150,5,0,0,0,0,0,0,4287934469,4281343155,4294633628,76,4),
(130,'Monoxid 5x5',45,5,0,0,0,0,0,0,4284447052,4294628445,4284303432,4,0),
(133,'Monoxid 3x3',45,3,0,0,0,0,0,0,4282654717,4294031451,4280148250,4,0);

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
