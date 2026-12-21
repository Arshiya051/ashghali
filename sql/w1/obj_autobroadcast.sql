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

/*Table structure for table `autobroadcast` */

DROP TABLE IF EXISTS `autobroadcast`;

CREATE TABLE `autobroadcast` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `text` longtext NOT NULL,
  PRIMARY KEY (`id`)
) ENGINE=MyISAM AUTO_INCREMENT=12 DEFAULT CHARSET=utf8;

/*Data for the table `autobroadcast` */

insert  into `autobroadcast`(`id`,`text`) values 
(1,'Wellcome to Pars-WoW . Jashnvare Rate Xp Tamam Shod . Vali baraye Taghviyate Server rate Xp Ro Roi 10 Gzashtim. Hamchenin Shop Sait Ham jahate Kharid Boost Va Gold O Work Be Addres Wowpars.ir Faal Mibashad.'),
(2,'Kasani ke Quest Bug Peyda Va Esme Quest Ro Ticket konan Va MA Barasi konim Va on Quest Bug bashe, Be oon Player 1Level Hadiye Dade Mishe'),
(3,'  .1v1 join Baraye Join Shodan Arena PvP 1v1 Faal Ast. Lezat Duel Ro Dar Arena Va ba Jayeze Bebarin.'),
(4,' Baraye Rahati Player Va Estefade Az Portal Va Esterahat Mitonid be Park Server beravid. Kafie Command .p Ya .park Ro Type Konid. Jahate Nazarat Va Enteghadaton Ham Kafie Ticket Bezarid.');

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
