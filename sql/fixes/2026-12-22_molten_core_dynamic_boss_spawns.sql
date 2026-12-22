-- Pars-WoW / DeathCore 4.3.4
-- Molten Core: remove stale static spawns for Majordomo and Ragnaros.
-- The instance script creates these creatures dynamically at the correct
-- encounter transitions. Keeping the static rows creates early/duplicate
-- bosses because both templates are active and have the same ScriptName.
-- Target schema: world1 (MySQL 5.7).
-- Back up world1 before applying. Safe to re-run.

USE `world1`;

-- Majordomo is dynamically summoned only after the first eight bosses are DONE.
DELETE FROM `creature`
WHERE `guid` = 313860
  AND `id` = 12018
  AND `map` = 409;

-- Ragnaros is dynamically summoned only after Majordomo's gossip event.
DELETE FROM `creature`
WHERE `guid` = 313858
  AND `id` = 11502
  AND `map` = 409;

-- Verification: both queries should return zero rows.
SELECT 'stale Molten Core boss spawn' AS check_name, `guid`, `id`, `map`
FROM `creature`
WHERE (`guid` = 313860 AND `id` = 12018 AND `map` = 409)
   OR (`guid` = 313858 AND `id` = 11502 AND `map` = 409);

SELECT 'unexpected static Majordomo/Ragnaros spawn' AS check_name, `guid`, `id`, `map`
FROM `creature`
WHERE `map` = 409
  AND `id` IN (12018, 11502);
