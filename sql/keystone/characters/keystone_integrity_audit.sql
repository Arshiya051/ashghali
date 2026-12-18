-- Read-only integrity audit for Keystone Pilot runtime safety.
-- Run against the CHARACTER database. This script makes no changes.
-- It is safe to run before/after a restart and before final PR review.

USE `characters`;

SELECT 'A. KEYSTONE RECORDS WITHOUT A PHYSICAL ITEM OWNED BY THE CHARACTER' AS section;
SELECT
    ck.guid AS character_guid,
    ck.item_guid,
    ck.map_id,
    ck.keystone_level,
    ck.active_run_id,
    ii.owner_guid AS physical_item_owner,
    ii.itemEntry
FROM character_keystone ck
LEFT JOIN item_instance ii ON ii.guid = ck.item_guid
WHERE ii.guid IS NULL OR ii.owner_guid <> ck.guid
ORDER BY ck.guid, ck.item_guid;

SELECT 'B. ACTIVE RUNS WITH MISSING LOCKS, ITEMS, OR FIVE-MEMBER ROSTERS' AS section;
SELECT
    kr.run_id,
    kr.map_id,
    kr.instance_id,
    kr.state,
    kr.key_owner_guid,
    kr.key_item_guid,
    ck.active_run_id AS key_active_run_id,
    ii.owner_guid AS physical_item_owner,
    COALESCE(m.member_count, 0) AS roster_count,
    ai.run_id AS active_instance_run_id
FROM keystone_runs kr
LEFT JOIN character_keystone ck
    ON ck.guid = kr.key_owner_guid AND ck.item_guid = kr.key_item_guid
LEFT JOIN item_instance ii
    ON ii.guid = kr.key_item_guid AND ii.owner_guid = kr.key_owner_guid
LEFT JOIN (
    SELECT run_id, COUNT(*) AS member_count
    FROM keystone_run_members
    GROUP BY run_id
) m ON m.run_id = kr.run_id
LEFT JOIN keystone_active_instances ai
    ON ai.run_id = kr.run_id
WHERE kr.state IN ('COUNTDOWN', 'RUNNING', 'OVERTIME')
  AND (
      IFNULL(ck.active_run_id, 0) <> kr.run_id
      OR ii.guid IS NULL
      OR COALESCE(m.member_count, 0) <> 5
      OR ai.run_id IS NULL
  )
ORDER BY kr.created_at, kr.run_id;

SELECT 'C. ACTIVE-INSTANCE RESERVATIONS WITHOUT A LIVE RUN' AS section;
SELECT
    ai.map_id,
    ai.instance_id,
    ai.run_id,
    kr.state AS run_state,
    ai.key_owner_guid,
    ai.key_item_guid
FROM keystone_active_instances ai
LEFT JOIN keystone_runs kr ON kr.run_id = ai.run_id
WHERE kr.run_id IS NULL
   OR kr.state NOT IN ('COUNTDOWN', 'RUNNING', 'OVERTIME')
ORDER BY ai.map_id, ai.instance_id;

SELECT 'D. COMPLETED REWARDS THAT STILL HOLD A KEY LOCK' AS section;
SELECT
    kr.run_id,
    kr.state,
    kr.reward_claimed,
    kr.key_owner_guid,
    kr.key_item_guid,
    ck.active_run_id
FROM keystone_runs kr
INNER JOIN character_keystone ck
    ON ck.guid = kr.key_owner_guid AND ck.item_guid = kr.key_item_guid
WHERE kr.state = 'COMPLETED'
  AND kr.reward_claimed = 1
  AND ck.active_run_id = kr.run_id
ORDER BY kr.finished_at, kr.run_id;

SELECT 'E. CURRENT ACTIVE-RUN COUNTS' AS section;
SELECT
    (SELECT COUNT(*) FROM keystone_runs
     WHERE state IN ('COUNTDOWN', 'RUNNING', 'OVERTIME')) AS active_runs,
    (SELECT COUNT(*) FROM keystone_active_instances) AS active_instance_locks,
    (SELECT COUNT(*) FROM character_keystone
     WHERE active_run_id IS NOT NULL) AS locked_keys;
