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

/*Table structure for table `zz_fl_map` */

DROP TABLE IF EXISTS `zz_fl_map`;

CREATE TABLE `zz_fl_map` (
  `name` varchar(100) NOT NULL,
  `nid` int(11) DEFAULT NULL,
  `hid` int(11) DEFAULT NULL,
  PRIMARY KEY (`name`)
) ENGINE=MyISAM DEFAULT CHARSET=latin1;

/*Data for the table `zz_fl_map` */

insert  into `zz_fl_map`(`name`,`nid`,`hid`) values 
('Coalwalker Sandals',71023,71447),
('Bracers of the Dread Hunter',71026,71452),
('Crystal Prison Band',71024,71449),
('Flickering Shoulderpads',71025,71450),
('Legplates of Absolute Control',71028,71453),
('Feeding Frenzy',71013,71441),
('Gloves of Dissolving Smoke',71020,71440),
('Legplates of Frenzied Devotion',70913,71444),
('Scalp of the Bandit Prince',71018,71442),
('Uncrushable Belt of Fury',71021,71443),
('Treads of Implicit Obedience',71027,71451),
('Necklace of Fetishes',71019,71446),
('Avool\'s Incendiary Shanker',71779,71778),
('Entrail Disgorger',71787,71786),
('Eye of Purification',71776,71777),
('Shatterskull Bonecrusher',71782,71783),
('Firethorn Mindslicer',71785,71784),
('Skullstealer Greataxe',71014,71445),
('Zoid\'s Firelit Greatsword',71780,71781),
('Smoldering Censer of Purity',71775,71774),
('Living Ember',69237,69237),
('Leggings of the Fiery Conqueror',71678,71678),
('Leggings of the Fiery Protector',71685,71685),
('Leggings of the Fiery Vanquisher',71671,71671),
('Crystallized Firestone',71617,71617),
('Flickering Cowl',71011,71421),
('Cracked Obsidian Stompers',70912,71420),
('Heartstone of Rhyolith',71012,71423),
('Hood of Rampant Disdain',71003,71416),
('Earthcrack Bracers',71004,71418),
('Volcanospike',71006,71422),
('Incendic Chestguard',71010,71424),
('Fireskin Gauntlets',70993,71419),
('Arbalest of Erupting Fury',70991,71414),
('Flaming Core Chestguard',71005,71417),
('Grips of the Raging Giant',71007,71426),
('Lava Line Wristbands',71009,71425),
('Dreadfire Drape',70992,71415),
('Robes of Smoldering Devastation',71041,71407),
('Thoracic Flame Kilt',71042,71412),
('Spidersilk Spindle',68981,69138),
('Cindersilk Gloves',71044,71410),
('Arachnaflame Treads',71029,71404),
('Mandible of Beth\'tilac',70922,71406),
('Cinderweb Leggings',71031,71402),
('Carapace of Imbibed Flame',70914,71405),
('Funeral Pyre',71039,71409),
('Cowl of the Clicking Menace',71040,71411),
('Spaulders of Manifold Eyes',71043,71413),
('Ward of the Red Widow',71038,71408),
('Flickering Shoulders',71030,71403),
('Widow\'s Kiss',71032,71401),
('Leggings of Billowing Fire',70989,71435),
('Moltenfeather Leggings',70736,71429),
('Wings of Flame',70990,71434),
('Flickering Wristbands',70735,71428),
('Clutch of the Firemother',70988,71439),
('Alysrazor\'s Band',70738,71433),
('Phoenix-Down Treads',70987,71436),
('Greathelm of the Voracious Maw',70734,71430),
('Eye of Blazing Power',68983,69149),
('Clawshaper Gauntlets',70986,71437),
('Lavaworm Legplates',70739,71431),
('Alysra\'s Razor',70733,71427),
('Craterflame Spaulders',70985,71438),
('Spaulders of Recurring Flame',70737,71432),
('Flametalon of Alysrazor',71665,71665),
('Chest of the Fiery Conqueror',71679,71679),
('Chest of the Fiery Protector',71686,71686),
('Chest of the Fiery Vanquisher',71672,71672),
('Mantle of Closed Doors',71343,71461),
('Gatekeeper\'s Embrace',71340,71464),
('Gatecrasher',71312,71454),
('Breastplate of the Incendiary Soul',71314,71455),
('Casque of Flame',71342,71465),
('Molten Scream',71323,71462),
('Glowing Wing Bracers',71341,71463),
('Flickering Handguards',70917,71458),
('Shard of Torment',70915,71460),
('Shoulderpads of the Forgotten Gate',71345,71456),
('Helm of Blazing Glory',70916,71459),
('Decimation Treads',71315,71457),
('Necromantic Focus',68982,69139),
('Gauntlets of the Fiery Conqueror',71676,71676),
('Gauntlets of the Fiery Protector',71683,71683),
('Gauntlets of the Fiery Vanquisher',71669,71669),
('Mantle of the Fiery Conqueror',71681,71681),
('Mantle of the Fiery Protector',71688,71688),
('Mantle of the Fiery Vanquisher',71674,71674),
('Wristwraps of Arrogant Doom',71350,71471),
('Bracers of the Fiery Path',70920,71470),
('Jaws of Defeat',68926,69111),
('Firecat Leggings',71349,71474),
('Breastplate of Shifting Visions',71344,71469),
('The Hungerer',68927,69112),
('Sandals of Leaping Coals',71313,71467),
('Treads of the Penitent Man',71351,71475),
('Fandral\'s Flamescythe',69897,71466),
('Grips of Unerring Precision',71346,71468),
('Flowform Choker',71348,71472),
('Stinger of the Flaming Scorpion',71347,71473),
('Shoulders of the Fiery Conqueror',71680,71680),
('Shoulders of the Fiery Protector',71687,71687),
('Shoulders of the Fiery Vanquisher',71673,71673),
('Helm of the Fiery Conqueror',71675,71675),
('Helm of the Fiery Protector',71682,71682),
('Helm of the Fiery Vanquisher',71668,71668),
('Smoldering Egg of Millagazor',69224,69224),
('Fingers of Incineration',71358,71614),
('Pauldrons of Roaring Flame',70921,71612),
('Variable Pulse Lightning Capacitor',68925,69110),
('Sulfuras, the Extinguished Hand',71352,70723),
('Majordomo\'s Chain of Office',71357,71613),
('Choker of the Vanquished Lord',71354,71610),
('Vessel of Acceleration',68995,69167),
('Sho\'ravon, Greatstaff of Annihilation',71798,71797),
('Crown of Flame',71356,71616),
('Matrix Restabilizer',68994,69150),
('Ko\'gun, Hammer of the Firelord',71355,71615),
('Crown of the Fiery Conqueror',71677,71677),
('Crown of the Fiery Protector',71684,71684),
('Crown of the Fiery Vanquisher',71670,71670);

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
