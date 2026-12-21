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

/*Table structure for table `gm_tickets` */

DROP TABLE IF EXISTS `gm_tickets`;

CREATE TABLE `gm_tickets` (
  `ticketId` int(10) unsigned NOT NULL AUTO_INCREMENT,
  `guid` int(10) unsigned NOT NULL DEFAULT '0' COMMENT 'Global Unique Identifier of ticket creator',
  `name` varchar(12) NOT NULL COMMENT 'Name of ticket creator',
  `message` text NOT NULL,
  `createTime` int(10) unsigned NOT NULL DEFAULT '0',
  `mapId` smallint(5) unsigned NOT NULL DEFAULT '0',
  `posX` float NOT NULL DEFAULT '0',
  `posY` float NOT NULL DEFAULT '0',
  `posZ` float NOT NULL DEFAULT '0',
  `lastModifiedTime` int(10) unsigned NOT NULL DEFAULT '0',
  `closedBy` int(10) NOT NULL DEFAULT '0',
  `assignedTo` int(10) unsigned NOT NULL DEFAULT '0' COMMENT 'GUID of admin to whom ticket is assigned',
  `comment` text NOT NULL,
  `response` text NOT NULL,
  `completed` tinyint(3) unsigned NOT NULL DEFAULT '0',
  `escalated` tinyint(3) unsigned NOT NULL DEFAULT '0',
  `viewed` tinyint(3) unsigned NOT NULL DEFAULT '0',
  `haveTicket` tinyint(3) unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`ticketId`)
) ENGINE=InnoDB AUTO_INCREMENT=152 DEFAULT CHARSET=utf8 COMMENT='Player System';

/*Data for the table `gm_tickets` */

insert  into `gm_tickets`(`ticketId`,`guid`,`name`,`message`,`createTime`,`mapId`,`posX`,`posY`,`posZ`,`lastModifiedTime`,`closedBy`,`assignedTo`,`comment`,`response`,`completed`,`escalated`,`viewed`,`haveTicket`) values 
(1,4,'Pivattik','jhgvgkhcjtdcku;okm',1758371487,1,2026.38,-4680.07,28.3257,1758371487,151,0,'','',0,0,1,0),
(2,27,'Fury','dada ye goldi mounti chizi bde fast levlup shim',1791194915,1,-27.9976,-3577.12,27.3406,1791194915,34,0,'','',0,0,1,0),
(3,32,'Ojex','salam Ostad Bug Payda Karam Barat Beri To Ab miri:D\n',1791199466,1,-2193.65,-362.806,-3.84652,1791199471,32,0,'','',0,0,0,0),
(4,32,'Ojex','salam mishe ye 10 ta gold bedi ',1791199831,1,-1286.32,189.583,72.9757,1791199831,151,0,'','',0,0,1,0),
(6,95,'Prettydead','Gold mikham',1791209017,1,-465.967,-4194.54,50.9391,1791209931,98,0,'','',0,0,1,0),
(7,27,'Fury','chera levelam kam shod server back khord fix kon pls',1791209422,1,-985.114,1357.97,61.5749,1791210125,98,0,'','',0,0,1,0),
(8,45,'Monoxid','miracle dada alan oke?',1791210016,1,-302.362,-2304.38,95.9911,1791210016,45,0,'','',0,0,0,0),
(9,27,'Fury','miri to ab mimiri',1791210393,1,-4512.47,2006.35,0.000274677,1791210393,27,0,'','',0,0,1,0),
(11,41,'Niff','salam mishe gold vase train bedin',1791210922,1,1792.25,-4354.82,102.385,1791210922,41,34,'','',0,1,1,0),
(12,45,'Monoxid','salam kasi hast ?;/',1791211527,1,2041.12,-1471.65,89.3517,1791211698,45,0,'','',0,0,0,0),
(13,27,'Fury','salam gm pls gold for train ',1791212153,1,-4428.97,2064.36,47.2604,1791213861,27,0,'','',0,0,1,0),
(15,29,'Milad','salam gold yekam add mikonid lvlamo learn konam\n',1791213628,1,2744.78,-814.528,149.204,1791213628,29,0,'','',0,0,1,0),
(17,102,'Umok','bi zahmt y meqdar gold b in herom midid?\ndarzemn inja barkhalafe wowzone bayad har lvl ro train konim/ ya faqt mn injoriam?\n',1791216236,1,-489.695,-4330.91,38.4889,1791216236,98,0,'','',0,0,1,0),
(18,102,'Umok','ostad bbkhshid baz mozahem shodm\nmn aln dakhele in map ba tavajoh b lvl am bayad quest bznm\nvali hichja bhm quest nmide',1791217173,1,-948.297,-3737.16,6.06604,1791217173,98,0,'','',0,0,1,0),
(20,27,'Fury','pls teleport me dalaran',1791221249,530,3966.71,3031.95,202.988,1791221249,27,0,'','',0,0,1,0),
(26,73,'Roko','gold me\nwwwwwwwwwwwww',1791237549,1,9820.61,1241.98,1290.64,1791282307,98,0,'','',0,0,1,0),
(28,102,'Umok','slm. mishe y mount zamini bhm bdid? hade aql bgo az koja mitonm bkhrm\ndarzemn mn baazi vaqta yeho az bazi miuftm biron. dastan chie?\n',1791276677,1,2146.53,-1036.03,99.7135,1791280120,102,0,'','',0,0,0,0),
(30,143,'Tanris','slm aziz jan gold tashbighi baram ok mikonid mmnon',1791283521,1,1780.03,-4380.16,102.718,1791283521,143,0,'','',0,0,0,0),
(31,73,'Roko','yekam dig gold me\n',1791283885,1,5142.34,240.483,30.6399,1791283885,98,0,'','',0,0,1,0),
(32,143,'Tanris','slm aziz jan gold tashbighi baram ok mikonid mmnon',1791283999,1,-305.369,-1983.06,91.8762,1791283999,143,0,'','',0,0,1,0),
(33,102,'Umok','slm. mishe y mount zamini bhm bdid? hade aql bgo az koja mitonm bkhrm\n',1791287692,1,-7510.75,-1498.96,-265.67,1791288523,102,0,'','',0,0,1,0),
(34,102,'Umok','dadash toro qoran y mount bde mn. pare shodm az bas piade rftm invr onvr. 2 roze nmitonm y hero lvl 85 konm',1791288689,1,-7041.18,-1185.15,-268.501,1791288689,98,0,'','',0,0,1,0),
(37,141,'Siya','slm gm \n80shodm \n3 k goldo bi zahmat mizni\n',1791293284,571,3256.91,-2252.26,114.248,1791295386,141,0,'','',0,0,1,0),
(38,141,'Siya','slm golde hedye man hanoz nadadin :((\n123',1791306885,571,5915.65,619.478,646.373,1791307181,34,0,'','',0,0,1,0),
(40,143,'Tanris','mishe sumin beshin kenaram man inja bug neshon bedam\nmale mob hast',1791313917,571,3669.08,1901.62,81.1243,1791313917,98,0,'','',0,0,1,0),
(41,38,'You','salam test',1791314633,571,5804.19,627.084,647.423,1791314633,34,0,'','',0,0,0,0),
(42,143,'Tanris','yedone q bage inja sumen mishin fix konin',1791315803,571,3773.14,1389.5,102.355,1791315803,143,0,'','',0,0,1,0),
(43,150,'Driinter','alooo',1791316356,0,2007.37,1509.34,74.0508,1791316356,151,0,'','',0,0,1,0),
(46,45,'Monoxid','hiii gold me plz :/',1791323768,571,7392.99,-1759.97,1246.91,1791323768,45,0,'','',0,0,0,0),
(47,153,'Powershut','khaste nabashid bi zahmad gold tashvigi midin mmnon',1791361352,609,2526.61,-5549.97,377.039,1791361352,153,0,'','',0,0,1,0),
(50,153,'Powershut','man ye moshkeli pish omade bi zahmat sumin mishin kenaram\n',1791372366,0,2362.56,-5659.25,426.026,1791372366,153,0,'','',0,0,0,0),
(51,45,'Monoxid','slm ina highlandan bugan  [Another Maw to Feed] [Total War] [War Forage]\ngheyr az ina chend ta dg ham hast yani toy highland 70% bugan to uldum hamchand ta buge',1791376747,1,1788.73,-4280.31,136.447,1791378122,45,0,'','',0,0,1,0),
(52,153,'Powershut','yedone q moshkel dare bayad fix beshe esm quest overstock hast male k3 min kashtani mine ha nemitarake va in ke add ha kheyli ziyad mishe va yeja vaymistea',1791378581,571,6203.92,-1044.57,412.064,1791379751,153,0,'','',0,0,1,0),
(53,158,'Palatank','bizahmat biyayn in tauren quest fix konid ',1791382310,1,-2989.45,-684.76,47.0388,1791382310,158,0,'','',0,0,1,0),
(54,158,'Palatank','slm aziz man herom lvl 25 bod log kardam bad 15 dayge dg omadam didam herom back khorde 18 shode',1791387025,1,-136.444,-2138.93,91.6668,1791387025,158,0,'','',0,0,1,0),
(56,45,'Monoxid','gm salam\n [Relic of Ulduar]  az ina 9x mikham dalaran ham drop nemikone mob hash chekar konm buge ',1791388498,761,1401.38,977.125,7.43881,1791388535,45,0,'','',0,0,1,0),
(59,29,'Milad','salam 10 k gold baraye tarin mount',1791453188,1,1570.05,-4224.11,53.9024,1791453188,151,0,'','',0,0,1,0),
(60,136,'Sashagrey','flight master kar nemikone?',1791453253,0,-11340.5,-207.269,75.1811,1791453253,136,0,'','',0,0,0,0),
(61,136,'Sashagrey',' [How to Make Meat Fresh Again] bug e',1791457836,1,-7564.02,-1581.67,-268.919,1791457836,151,0,'','',0,0,1,0),
(63,136,'Sashagrey',' [Zeth\'Gor Must Burn!] Buge 2ta az towera complete nemishe',1791460532,530,-978.58,1866.97,116.976,1791460532,136,0,'','',0,0,1,0),
(66,45,'Monoxid','slm khobin chejori az org mitonam bram be kezan?',1791470752,1,3532.8,-6338.04,9.7366,1791471730,45,0,'','',0,0,0,0),
(70,158,'Palatank','khaste nabashid in gold tashvigi mishe bedin',1791499378,230,381.311,-63.2854,-63.266,1791499378,158,0,'','',0,0,0,0),
(72,181,'Warmil','masoud in quest buge npc nist bia',1791543741,1,-1585.43,118.388,-10.9736,1791543758,181,0,'','',0,0,1,0),
(74,150,'Driinter','!',1791574948,1,-4579.86,-3236.31,34.9018,1791574948,151,0,'','',0,0,1,0),
(75,171,'Noora','slm  dadash  ieen  quest  buge  mmnon  mishm okey  koni \n',1791631334,571,2949.87,6451.53,78.7464,1791631604,171,0,'','',0,0,0,0),
(76,158,'Palatank','slm aziz jan emkanesh hast be man 1 ya 2k gold bezanin daram work up mikonam bekhatere hamin kam daram ',1791711984,1,1848.97,-4413.81,135.193,1791711984,158,0,'','',0,0,1,0),
(78,27,'Fury','SALAM\nproto drake storm peaks hast ?\nman chand roze miam migardm peydash nemikonm',1791820671,571,7236.82,-1548.12,939.669,1791820671,151,0,'salam bale fix hast ','',0,0,1,0),
(80,97,'Deadpoll','submit me to dalaran',1791830942,1,1926.56,-4582.8,66.4323,1791831105,151,0,'','',0,0,1,0),
(86,41,'Niff','salam mishe gold bedin vase train fly',1791883020,726,1555.48,319.72,1.57177,1791883020,151,0,'','',0,0,1,0),
(93,150,'Driinter','KASI HAST!\n',1792139834,530,-4058.42,790.636,2.49249,1792139834,150,0,'','',0,0,1,0),
(98,219,'Itachi','salam ie seri enemy dakhele vir\'naal lake hast vase q baiad zad 8 ta ina dameg nemishan va attack ro evade mikonan ie sar ta ja ma biai ma jashim nemizarim dar bere :D',1792266861,1,-9610.46,-1042.76,72.5023,1792266889,151,0,'','',0,0,1,0),
(99,219,'Itachi','salam migam iki iesar ta ja ma biad inja vaz kharabe XD\n',1792269356,1,-9011.05,-1551.42,94.4548,1792269356,219,0,'','',0,0,0,0),
(100,219,'Itachi','q  [Just the Tip] bug e attack evade mikone\nq  [The Crucible of Carnage: Calder\'s Creation!] bug e enemy fly mikone miad ve radet :D akharesh ham mire bala miteke q com nemishe\nq  [Just the Tip] ham bug e zade q com shode vali nashode va item q mikhad to map ham nist jash \nq  [Take it to \'Em!] ham buge :D\n',1792270088,1,-9330.65,-1760.92,82.7991,1792351655,219,0,'','',0,0,1,0),
(105,45,'Monoxid','arshia dada',1792358784,595,2410.86,1209.79,133.514,1792358784,45,0,'','',0,0,1,0),
(106,238,'Bastani','arshia dada',1792441721,1,-1169.65,-5263.56,0.842082,1792441721,238,0,'','',0,0,1,0),
(109,249,'Shamaner','salam mihe had aghal ye gold baraye start behem bedid 2-3k',1792832171,1,453.642,-4238.09,84.2598,1792832171,249,0,'','',0,0,0,0),
(110,160,'Savior','salam arshiya\nhasti',1792850767,761,1401.38,977.125,7.43872,1792850767,160,0,'','',0,0,0,0),
(111,246,'Rius','Gold mE Pls',1792858049,1,10442.4,795.602,1345.4,1792858049,246,0,'','',0,0,0,0),
(116,159,'Gaidoo','submit me to orgrimar',1793013399,1,4565.99,-2585.8,829.493,1793013399,159,0,'','',0,0,1,0),
(117,150,'Driinter','!\n!!!!!!!!',1793047035,761,1405.45,985.502,7.44063,1793047541,150,0,'','',0,0,1,0),
(118,150,'Driinter','!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!',1793047561,489,944.435,1424.04,345.444,1793048130,150,0,'','',0,0,0,0),
(122,45,'Monoxid','arshia dada',1793561720,1,-8297.65,-4574.88,-218.119,1793561720,151,0,'','',0,0,1,0),
(124,275,'Smoker','salam\nkhaste nabashi\ndadash man mikham az site gold begiram vali be samane pardakht nemire\nchikar konam???',1793710401,0,-1842.09,-4232.38,2.13489,1793710401,151,0,'','',0,0,1,0),
(129,275,'Smoker','salam\ndadash archelogy bug dare nemishe up kard\nlocation dorost neshon nemide',1793794647,0,-1844.78,-4240.01,5.63519,1793829191,151,0,'','',0,0,1,0),
(130,280,'Green','salam\nman harchi BG miram honor nemide behem\nkolan bara 2 ta Win BG behem 38 ta honor dade',1793817537,0,-1816.32,-4240.99,2.13522,1793817537,151,0,'','',0,0,1,0),
(131,45,'Monoxid','arshia dada',1793821572,530,-3406.7,3622.05,278.069,1793821572,45,0,'','',0,0,1,0),
(132,45,'Monoxid','arshia dada',1793825381,530,-4192.46,377.561,118.526,1793825381,45,0,'','',0,0,0,0),
(133,286,'Bastanikim','arshia dada',1793826454,726,1561.3,332.499,1.56301,1793826454,286,0,'','',0,0,1,0),
(135,282,'Smoke','salam\ndadash hanoz Quest nagrand fix nashode va buge',1793877075,530,-720.645,7925.36,58.6144,1793877075,151,0,'','',0,0,1,0),
(136,282,'Smoke','slm\ndadash quest zul dark fixe???\n',1793887707,571,5788.9,-3023.55,286.304,1793887707,282,0,'','',0,0,1,0),
(137,141,'Siya','droud q (delicate chain smasher) to depholm buge com nemishe\n',1793892385,646,1384.28,26.2377,-89.1888,1793892385,141,0,'','',0,0,1,0),
(139,45,'Monoxid','arshia dada',1793910087,564,534.583,930.738,54.1066,1793914024,45,0,'','',0,0,0,0),
(140,286,'Bastanikim','arshi dada',1793914931,1,1478.14,-4170.33,53.0375,1793915831,286,0,'','',0,0,1,0),
(141,282,'Smoke','salam\nQuest  [Lycanthoth the Corruptor] to map hijal bug hast',1793965328,1,5140.53,-2305.63,1279.47,1793965328,282,0,'','',0,0,1,0),
(143,286,'Bastanikim','arshia dada',1794077687,529,705.271,704.031,-16.5553,1794077687,286,0,'','',0,0,0,0),
(144,295,'Erila','arshia dada',1794163523,0,-8754.59,594.513,97.3465,1794163523,295,0,'','',0,0,0,0),
(145,150,'Driinter','milad onlini?',1794205558,0,-1819.58,-4238.37,2.13499,1794205558,150,0,'','',0,0,1,0),
(146,150,'Driinter','eye?',1794206117,0,-1818.75,-4235.3,2.13595,1794206363,150,0,'','',0,0,0,0),
(147,273,'Raga','gold me pls',1794330906,1,-94.2981,-2944.48,92.697,1794330906,273,0,'','',0,0,0,0),
(148,101,'Huntwtf','kesi hast?',1795124363,0,-1832.64,-4234.18,2.13533,1795124363,101,0,'','',0,0,0,0),
(149,45,'Monoxid','arshia!\n',1796792841,0,-8853.11,645.074,96.4715,1796794637,45,0,'','',0,0,1,0),
(150,4498,'Guldaan','hi GM\n',1797054267,1,-1045.95,-5578.61,14.567,1797054267,4498,0,'','',0,0,0,0),
(151,150,'Driinter','kasi has?',1797139451,564,791.226,346.151,112.756,1797139451,150,0,'','',0,0,0,0);

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;
