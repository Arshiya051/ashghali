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

/*Table structure for table `item_loot_items` */

DROP TABLE IF EXISTS `item_loot_items`;

CREATE TABLE `item_loot_items` (
  `container_id` int(10) unsigned NOT NULL DEFAULT '0' COMMENT 'guid of container (item_instance.guid)',
  `item_id` int(10) unsigned NOT NULL DEFAULT '0' COMMENT 'loot item entry (item_instance.itemEntry)',
  `item_count` int(10) NOT NULL DEFAULT '0' COMMENT 'stack size',
  `follow_rules` tinyint(1) NOT NULL DEFAULT '0' COMMENT 'follow loot rules',
  `ffa` tinyint(1) NOT NULL DEFAULT '0' COMMENT 'free-for-all',
  `blocked` tinyint(1) NOT NULL DEFAULT '0',
  `counted` tinyint(1) NOT NULL DEFAULT '0',
  `under_threshold` tinyint(1) NOT NULL DEFAULT '0',
  `needs_quest` tinyint(1) NOT NULL DEFAULT '0' COMMENT 'quest drop',
  `rnd_prop` int(10) NOT NULL DEFAULT '0' COMMENT 'random enchantment added when originally rolled',
  `rnd_suffix` int(10) NOT NULL DEFAULT '0' COMMENT 'random suffix added when originally rolled'
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

/*Data for the table `item_loot_items` */

insert  into `item_loot_items`(`container_id`,`item_id`,`item_count`,`follow_rules`,`ffa`,`blocked`,`counted`,`under_threshold`,`needs_quest`,`rnd_prop`,`rnd_suffix`) values 
(16011,33447,5,0,0,0,0,0,0,0,0),
(16011,33448,5,0,0,0,0,0,0,0,0),
(16011,40211,5,0,0,0,0,0,0,0,0),
(16011,41427,5,0,0,0,0,0,0,0,0),
(5815631,52185,1,0,0,0,0,0,0,0,0),
(5815631,52326,5,0,0,0,0,0,0,0,0),
(5815631,53010,10,0,0,0,0,0,0,0,0),
(9843,52192,1,0,0,0,0,0,0,0,0),
(9843,52194,2,0,0,0,0,0,0,0,0),
(7844393,33470,20,0,0,0,0,0,0,0,0),
(7844393,37700,4,0,0,0,0,0,0,0,0),
(7844393,37701,3,0,0,0,0,0,0,0,0),
(7844393,37705,1,0,0,0,0,0,0,0,0),
(9007736,51991,1,0,0,0,0,0,0,2147483647,23),
(9007736,51961,1,0,0,0,0,0,0,2147483647,30);

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
