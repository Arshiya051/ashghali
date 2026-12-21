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

/*Table structure for table `mail` */

DROP TABLE IF EXISTS `mail`;

CREATE TABLE `mail` (
  `id` int(10) unsigned NOT NULL DEFAULT '0' COMMENT 'Identifier',
  `messageType` tinyint(3) unsigned NOT NULL DEFAULT '0',
  `stationery` tinyint(3) NOT NULL DEFAULT '41',
  `mailTemplateId` smallint(5) unsigned NOT NULL DEFAULT '0',
  `sender` int(10) unsigned NOT NULL DEFAULT '0' COMMENT 'Character Global Unique Identifier',
  `receiver` int(10) unsigned NOT NULL DEFAULT '0' COMMENT 'Character Global Unique Identifier',
  `subject` longtext,
  `body` longtext,
  `has_items` tinyint(3) unsigned NOT NULL DEFAULT '0',
  `expire_time` int(10) unsigned NOT NULL DEFAULT '0',
  `deliver_time` int(10) unsigned NOT NULL DEFAULT '0',
  `money` bigint(20) unsigned NOT NULL DEFAULT '0',
  `cod` bigint(20) unsigned NOT NULL DEFAULT '0',
  `checked` tinyint(3) unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`id`),
  KEY `idx_receiver` (`receiver`) USING BTREE
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='Mail System';

/*Data for the table `mail` */

insert  into `mail`(`id`,`messageType`,`stationery`,`mailTemplateId`,`sender`,`receiver`,`subject`,`body`,`has_items`,`expire_time`,`deliver_time`,`money`,`cod`,`checked`) values 
(517,0,41,0,192,205,'s','',1,1798094059,1795502059,0,0,3),
(533,0,41,0,205,38,'Elementium Lockbox','',1,1798245977,1795653977,0,0,3),
(566,0,41,0,192,205,'s','',1,1798332644,1795740644,0,0,2),
(628,0,41,0,153,158,'Volatile Earth (200)','',1,1798937174,1796345174,0,0,2),
(734,0,41,0,17,160,'s','',1,1799424361,1796832361,0,0,2),
(2380,0,41,0,205,192,'RE: s','',0,1798126226,1795534226,0,0,4),
(2381,0,41,0,205,192,'RE: s','',0,1798126237,1795534237,0,0,4),
(2382,0,41,0,205,192,'RE: s','',0,1798126243,1795534243,0,0,4),
(2383,0,41,0,205,192,'RE: s','',0,1798126248,1795534248,0,0,4),
(2384,0,41,0,205,192,'RE: s','',0,1798126255,1795534255,0,0,4),
(3101,0,41,0,286,45,'Dragoncarver Belt','',1,1798758378,1796166378,0,0,5),
(3102,0,41,0,286,45,'Lava Bolt Crossbow','',1,1798758405,1796166405,0,0,5),
(3143,0,41,0,77,141,'Tin Bar (6)','',1,1798814359,1796222359,0,0,5),
(3345,0,41,0,77,141,'Thorium Bar (20)','',1,1798879620,1796287620,0,0,5),
(3945,0,41,0,141,77,'Design: Nimble Jasper','',1,1799115240,1796523240,0,0,5),
(4259,0,41,0,141,3311,'Apparatus of Khaz\'goroth','',0,1799196106,1796604106,0,0,5),
(4345,0,61,0,0,218,'Pars-WoW Store','Thank you for your purchase. Enjoy!',0,1799206412,1796614412,0,0,1),
(4346,0,61,0,0,92,'Pars-WoW Store','Thank you for your purchase. Enjoy!',0,1799206526,1796614526,0,0,1),
(4521,0,61,0,0,3801,'Pars-WoW Store','Thank you for your purchase. Enjoy!',0,1799384105,1796792105,0,0,1),
(4522,0,61,0,0,3801,'Pars-WoW Store','Thank you for your purchase. Enjoy!',0,1799384209,1796792209,0,0,1),
(4523,0,61,0,0,3801,'Pars-WoW Store','Thank you for your purchase. Enjoy!',1,1799384209,1796792209,0,0,1),
(4645,0,61,0,0,150,'Pars-WoW Store','Thank you for your purchase. Enjoy!',0,1799426916,1796834916,0,0,1),
(5581,0,41,0,123,125,'Girdle of Soulful Mending','',1,1799696766,1797104766,0,0,4),
(5599,0,41,0,162,180,'s','',0,1799715581,1797123581,620000000,0,4),
(6393,3,41,0,16128,6315,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797900963,1797814563,0,0,0),
(6394,3,41,0,16128,6316,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797900964,1797814564,0,0,0),
(6395,3,41,0,16128,6317,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797900966,1797814566,0,0,0),
(6396,3,41,0,16128,6318,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797900967,1797814567,0,0,0),
(6397,3,41,0,16128,6319,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797900969,1797814569,0,0,0),
(6398,3,41,0,16128,6320,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797900970,1797814570,0,0,0),
(6399,3,41,0,16128,6321,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797900972,1797814572,0,0,0),
(6400,3,41,0,16128,6322,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797900973,1797814573,0,0,0),
(6401,3,41,0,16128,6323,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797900975,1797814575,0,0,0),
(6402,3,41,0,16128,6324,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797900976,1797814576,0,0,0),
(6403,3,41,0,16128,6325,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797900978,1797814578,0,0,0),
(6404,3,41,0,16128,6326,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797900980,1797814580,0,0,0),
(6405,3,41,0,16128,6327,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797900981,1797814581,0,0,0),
(6406,3,41,0,16128,6328,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797900983,1797814583,0,0,0),
(6407,3,41,0,16128,6329,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797900984,1797814584,0,0,0),
(6408,3,41,0,16128,6330,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797900986,1797814586,0,0,0),
(6409,3,41,0,16128,6331,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797900987,1797814587,0,0,0),
(6410,3,41,0,16128,6332,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797900989,1797814589,0,0,0),
(6411,3,41,0,16128,6333,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797900990,1797814590,0,0,0),
(6412,3,41,0,16128,6334,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797900992,1797814592,0,0,0),
(6413,3,41,0,16128,6335,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797900993,1797814593,0,0,0),
(6414,3,41,0,16128,6336,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797900995,1797814595,0,0,0),
(6415,3,41,0,16128,6337,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797900996,1797814596,0,0,0),
(6416,3,41,0,16128,6338,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797900998,1797814598,0,0,0),
(6417,3,41,0,16128,6339,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797901000,1797814600,0,0,0),
(6418,3,41,0,16128,6340,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797901001,1797814601,0,0,0),
(6419,3,41,0,16128,6341,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797901003,1797814603,0,0,0),
(6420,3,41,0,16128,6342,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797901004,1797814604,0,0,0),
(6421,3,41,0,16128,6343,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797901006,1797814606,0,0,0),
(6422,3,41,0,16128,6344,'Level 80','Congratulations on your conviction to reach the 80th season of adventure. You are undoubtedly dedicated to the cause of ridding Azeroth of the evils which have plagued us.$B$BAnd while the journey thus far has been no minor feat, the true battle lies ahead.$B$BFight on!$B$BRhonin',1,1797901007,1797814607,0,0,0);

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
