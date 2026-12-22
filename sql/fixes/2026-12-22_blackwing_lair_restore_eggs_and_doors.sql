-- Restore the canonical Blackwing Lair eggs and the five documented door spawns.
-- Coordinates are taken from the AzerothCore WotLK world database's map 469 rows.
-- The BWL map geometry and GO entry IDs are shared; rows are inserted only when
-- the same entry/position is absent. GUIDs are auto-assigned by this database.
-- Review in-game after import; do not run on a different map/instance dataset.

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7549.48,-1069.96,408.49,5.75959,0,0,0.258817,-0.965926,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7549.48)) < 0.01 AND ABS(position_y - (-1069.96)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7554.42,-1061.5,408.49,3.99681,0,0,0.90996,-0.414696,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7554.42)) < 0.01 AND ABS(position_y - (-1061.5)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7563.15,-1088.7,413.381,5.8294,0,0,0.224951,-0.97437,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7563.15)) < 0.01 AND ABS(position_y - (-1088.7)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7564.89,-1058.87,408.49,2.28638,0,0,0.909961,0.414694,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7564.89)) < 0.01 AND ABS(position_y - (-1058.87)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7566,-1045.93,408.49,3.05433,0,0,0.999048,0.0436174,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7566)) < 0.01 AND ABS(position_y - (-1045.93)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7568.27,-1097.68,413.381,2.79252,0,0,0.984807,0.173652,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7568.27)) < 0.01 AND ABS(position_y - (-1097.68)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7568.62,-1086.58,413.381,0.85521,0,0,0.414693,0.909962,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7568.62)) < 0.01 AND ABS(position_y - (-1086.58)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7569.38,-1079.73,413.381,3.59538,0,0,0.97437,-0.224952,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7569.38)) < 0.01 AND ABS(position_y - (-1079.73)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7572.49,-1095.03,413.381,3.42085,0,0,0.990268,-0.139175,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7572.49)) < 0.01 AND ABS(position_y - (-1095.03)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7576.92,-1083.69,413.381,3.38594,0,0,0.992546,-0.12187,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7576.92)) < 0.01 AND ABS(position_y - (-1083.69)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7577.84,-1035.97,408.49,5.16618,0,0,0.529917,-0.84805,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7577.84)) < 0.01 AND ABS(position_y - (-1035.97)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7578.64,-1089.95,413.381,2.21656,0,0,0.894933,0.446202,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7578.64)) < 0.01 AND ABS(position_y - (-1089.95)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7579.49,-1051.48,408.157,0.523598,0,0,0.258819,0.965926,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7579.49)) < 0.01 AND ABS(position_y - (-1051.48)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7580.8,-1067.29,408.49,3.29869,0,0,0.996917,-0.078468,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7580.8)) < 0.01 AND ABS(position_y - (-1067.29)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7584.68,-1075.84,408.49,3.01941,0,0,0.998134,0.0610534,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7584.68)) < 0.01 AND ABS(position_y - (-1075.84)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7586.37,-1024.43,408.49,3.35105,0,0,0.994521,-0.104537,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7586.37)) < 0.01 AND ABS(position_y - (-1024.43)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7588.84,-1053.79,408.157,4.55531,0,0,0.760406,-0.649448,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7588.84)) < 0.01 AND ABS(position_y - (-1053.79)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7592.35,-1010.84,408.49,3.73501,0,0,0.956304,-0.292374,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7592.35)) < 0.01 AND ABS(position_y - (-1010.84)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7592.38,-1035.68,408.157,1.62316,0,0,0.725376,0.688353,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7592.38)) < 0.01 AND ABS(position_y - (-1035.68)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7594.37,-1102.9,408.49,5.37562,0,0,0.438369,-0.898795,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7594.37)) < 0.01 AND ABS(position_y - (-1102.9)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7597.53,-1094.54,408.49,2.37364,0,0,0.927182,0.37461,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7597.53)) < 0.01 AND ABS(position_y - (-1094.54)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7599,-1044.77,408.157,5.25344,0,0,0.492424,-0.870355,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7599)) < 0.01 AND ABS(position_y - (-1044.77)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7601.14,-1077.11,408.218,5.0091,0,0,0.594821,-0.803858,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7601.14)) < 0.01 AND ABS(position_y - (-1077.11)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7604.36,-1060.24,408.157,3.50812,0,0,0.983254,-0.18224,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7604.36)) < 0.01 AND ABS(position_y - (-1060.24)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7609.94,-1035.11,408.49,4.34587,0,0,0.824126,-0.566406,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7609.94)) < 0.01 AND ABS(position_y - (-1035.11)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7611.6,-1020.32,413.381,3.08918,0,0,0.999657,0.0262033,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7611.6)) < 0.01 AND ABS(position_y - (-1020.32)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7618.1,-1069.33,408.49,4.95674,0,0,0.61566,-0.788012,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7618.1)) < 0.01 AND ABS(position_y - (-1069.33)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7619.76,-1058.94,408.49,1.81514,0,0,0.78801,0.615662,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7619.76)) < 0.01 AND ABS(position_y - (-1058.94)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7626.69,-1011.71,413.381,0.226893,0,0,0.113203,0.993572,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7626.69)) < 0.01 AND ABS(position_y - (-1011.71)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 177807,469,2677,2677,1,1,-7628.32,-1044.57,408.49,6.10865,0,0,0.0871568,-0.996195,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 177807 AND ABS(position_x - (-7628.32)) < 0.01 AND ABS(position_y - (-1044.57)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 179365,469,2677,2677,1,1,-7568.43,-1031.59,449.109,3.75246,0,0,0.953717,-0.300707,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 179365 AND ABS(position_x - (-7568.43)) < 0.01 AND ABS(position_y - (-1031.59)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 176966,469,2677,2677,1,1,-7488.1,-1150.7,476.535,3.73064,0,0,0.956941,-0.290284,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 176966 AND ABS(position_x - (-7488.1)) < 0.01 AND ABS(position_y - (-1150.7)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 179116,469,2677,2677,1,1,-7506.29,-1043.16,480.03,0.610865,0,0,0.300706,0.953717,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 179116 AND ABS(position_x - (-7506.29)) < 0.01 AND ABS(position_y - (-1043.16)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 179117,469,2677,2677,1,1,-7464,-1103.55,480.03,0.610865,0,0,0.300706,0.953717,7200,255,1 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 179117 AND ABS(position_x - (-7464)) < 0.01 AND ABS(position_y - (-1103.55)) < 0.01);

INSERT INTO gameobject (id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 179115,469,2677,2677,1,1,-7455.24,-1051.71,480.03,2.18166,0,0,0.88701,0.461749,7200,255,0 FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE map = 469 AND id = 179115 AND ABS(position_x - (-7455.24)) < 0.01 AND ABS(position_y - (-1051.71)) < 0.01);

-- Verification: exactly 30 egg objects should now exist on map 469.
SELECT id, COUNT(*) AS spawn_count
FROM gameobject
WHERE map = 469 AND id = 177807
GROUP BY id;

SELECT id, COUNT(*) AS spawn_count
FROM gameobject
WHERE map = 469 AND id IN (176966, 179115, 179116, 179117, 179365)
GROUP BY id
ORDER BY id;
