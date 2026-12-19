#include "KeystoneRunRepository.h"
#include "KeystoneDebugLog.h"

#include "DatabaseEnv.h"

#include <stdlib.h>

namespace
{
    char const* GetPersistedState(KeystoneRunStatus status)
    {
        switch (status)
        {
            case KEYSTONE_RUN_COUNTDOWN: return "COUNTDOWN";
            case KEYSTONE_RUN_RUNNING:   return "RUNNING";
            case KEYSTONE_RUN_OVERTIME:  return "OVERTIME";
            default:                     return NULL;
        }
    }

    char const* GetPersistedTerminalState(KeystoneRunStatus status)
    {
        switch (status)
        {
            case KEYSTONE_RUN_FAILED:      return "FAILED";
            case KEYSTONE_RUN_INTERRUPTED: return "INTERRUPTED";
            default:                       return NULL;
        }
    }

    void UnlockKeystoneItem(uint32 ownerGuid, uint32 itemGuid, uint64 runId)
    {
        if (!ownerGuid || !itemGuid || !runId)
            return;

        SQLTransaction transaction = CharacterDatabase.BeginTransaction();
        PreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_KEYSTONE_UNLOCK_ITEM);
        stmt->setUInt32(0, ownerGuid);
        stmt->setUInt32(1, itemGuid);
        stmt->setUInt64(2, runId);
        transaction->Append(stmt);

        stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_KEYSTONE_ACTIVE_INSTANCE);
        stmt->setUInt64(0, runId);
        transaction->Append(stmt);

        CharacterDatabase.DirectCommitTransaction(transaction);
    }
}

bool KeystoneRunRepository::LoadDungeonConfig(uint16 mapId, KeystoneDungeonConfig& config)
{
    KeystoneDebugLog("repository", "LoadDungeonConfig map=%u", mapId);

    PreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_DUNGEON_CONFIG);
    stmt->setUInt16(0, mapId);

    PreparedQueryResult result = CharacterDatabase.Query(stmt);
    if (!result)
    {
        KeystoneDebugLog("repository", "LoadDungeonConfig failed: no row returned map=%u", mapId);
        return false;
    }

    Field* fields = result->Fetch();
    config.Enabled = fields[0].GetUInt8() != 0;
    config.TimeLimitSeconds = fields[1].GetUInt16();
    config.RequiredForces = fields[2].GetUInt32();
    // The prepared query casts DECIMAL to DOUBLE for this fork's typed Field accessor.
    config.HealthDamageMultiplierPerLevel = float(atof(fields[3].GetString().c_str()));
    config.MinKeystoneLevel = fields[4].GetUInt8();
    config.MaxKeystoneLevel = fields[5].GetUInt8();
    config.TwoUpgradeRemainingPercent = fields[6].GetUInt8();
    config.ThreeUpgradeRemainingPercent = fields[7].GetUInt8();

    KeystoneDebugLog("repository", "DungeonConfig values map=%u enabled=%u timer=%u forces=%u multiplier=%.4f min=%u max=%u two=%u three=%u",
        mapId, config.Enabled ? 1 : 0, config.TimeLimitSeconds, config.RequiredForces,
        config.HealthDamageMultiplierPerLevel, config.MinKeystoneLevel,
        config.MaxKeystoneLevel, config.TwoUpgradeRemainingPercent,
        config.ThreeUpgradeRemainingPercent);

    if (!config.TimeLimitSeconds || !config.RequiredForces ||
        !config.MinKeystoneLevel || config.MaxKeystoneLevel < config.MinKeystoneLevel ||
        config.MaxKeystoneLevel > 60 ||
        config.HealthDamageMultiplierPerLevel < 1.0f ||
        config.HealthDamageMultiplierPerLevel > 1.5f ||
        !config.TwoUpgradeRemainingPercent || config.TwoUpgradeRemainingPercent > 100 ||
        config.ThreeUpgradeRemainingPercent < config.TwoUpgradeRemainingPercent ||
        config.ThreeUpgradeRemainingPercent > 100)
    {
        KeystoneDebugLog("repository", "DungeonConfig rejected by validation map=%u", mapId);
        return false;
    }

    float maxScalingMultiplier = 1.0f;
    for (uint8 level = 2; level < config.MaxKeystoneLevel; ++level)
    {
        maxScalingMultiplier *= config.HealthDamageMultiplierPerLevel;
        if (maxScalingMultiplier > 100.0f)
        {
            KeystoneDebugLog("repository", "DungeonConfig rejected: scaling exceeds 100 map=%u level=%u multiplier=%.4f", mapId, level, maxScalingMultiplier);
            return false;
        }
    }

    return true;
}




bool KeystoneRunRepository::LoadKeystoneForItem(uint32 ownerGuid, uint32 itemGuid,
    KeystoneItemRecord& record)
{
    KeystoneDebugLog("repository", "LoadKeystoneForItem owner=%u item=%u", ownerGuid, itemGuid);

    record = KeystoneItemRecord();
    if (!ownerGuid || !itemGuid)
        return false;

    PreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_ITEM);
    stmt->setUInt32(0, ownerGuid);
    stmt->setUInt32(1, itemGuid);
    PreparedQueryResult result = CharacterDatabase.Query(stmt);
    if (!result)
        return false;

    Field* fields = result->Fetch();
    record.MapId = fields[0].GetUInt16();
    record.Level = fields[1].GetUInt8();
    record.IsDepleted = fields[2].GetUInt8() != 0;
    record.ActiveRunId = fields[3].IsNull() ? 0 : fields[3].GetUInt64();
    return true;
}

bool KeystoneRunRepository::LoadDungeonObjectives(uint16 mapId, uint8 difficultyMask,
    KeystoneDungeonObjectives& objectives)
{
    KeystoneDebugLog("repository", "LoadDungeonObjectives map=%u difficultyMask=%u", mapId, difficultyMask);

    objectives.BossEntries.clear();
    objectives.CreatureForces.clear();
    objectives.BossCreatureEntries.clear();

    // Pilot instances use one concrete difficulty at a time: 1=Normal, 2=Heroic.
    if (!mapId || (difficultyMask != 1 && difficultyMask != 2))
    {
        KeystoneDebugLog("repository", "Objectives rejected: invalid map or difficulty map=%u mask=%u", mapId, difficultyMask);
        return false;
    }

    PreparedStatement* bossStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_BOSSES);
    bossStmt->setUInt16(0, mapId);
    bossStmt->setUInt8(1, difficultyMask);
    bossStmt->setUInt8(2, difficultyMask);
    PreparedQueryResult bossResult = CharacterDatabase.Query(bossStmt);
    if (!bossResult)
    {
        KeystoneDebugLog("repository", "Objectives rejected: no boss rows map=%u mask=%u", mapId, difficultyMask);
        return false;
    }

    uint32 bossRows = 0;
    do
    {
        Field* fields = bossResult->Fetch();
        uint8 bossId = fields[0].GetUInt8();
        uint32 creatureEntry = fields[1].GetUInt32();
        ++bossRows;
        if (bossId >= 32 || !creatureEntry ||
            !objectives.BossEntries.insert(std::make_pair(bossId, creatureEntry)).second ||
            !objectives.BossCreatureEntries.insert(creatureEntry).second)
        {
            KeystoneDebugLog("repository", "Objectives rejected: invalid/duplicate boss row map=%u mask=%u bossId=%u entry=%u rows=%u",
                mapId, difficultyMask, bossId, creatureEntry, bossRows);
            objectives.BossEntries.clear();
            objectives.BossCreatureEntries.clear();
            return false;
        }
    } while (bossResult->NextRow());

    // Boss slots must be contiguous and zero-based because the progress
    // primitive uses a compact slot range.
    if (objectives.BossEntries.size() > 32)
    {
        KeystoneDebugLog("repository", "Objectives rejected: too many bosses map=%u count=%u", mapId, uint32(objectives.BossEntries.size()));
        objectives.BossEntries.clear();
        objectives.BossCreatureEntries.clear();
        return false;
    }

    for (uint8 bossSlot = 0; bossSlot < objectives.BossEntries.size(); ++bossSlot)
        if (objectives.BossEntries.find(bossSlot) == objectives.BossEntries.end())
        {
            KeystoneDebugLog("repository", "Objectives rejected: non-contiguous boss slots map=%u missingSlot=%u count=%u",
                mapId, bossSlot, uint32(objectives.BossEntries.size()));
            objectives.BossEntries.clear();
            objectives.BossCreatureEntries.clear();
            return false;
        }

    PreparedStatement* forceStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_FORCES);
    forceStmt->setUInt16(0, mapId);
    forceStmt->setUInt8(1, difficultyMask);
    forceStmt->setUInt8(2, difficultyMask);
    PreparedQueryResult forceResult = CharacterDatabase.Query(forceStmt);
    if (!forceResult)
    {
        KeystoneDebugLog("repository", "Objectives rejected: no enemy-force rows map=%u mask=%u bossRows=%u",
            mapId, difficultyMask, bossRows);
        objectives.BossEntries.clear();
        objectives.BossCreatureEntries.clear();
        return false;
    }

    uint32 forceRows = 0;
    do
    {
        Field* fields = forceResult->Fetch();
        uint32 creatureEntry = fields[0].GetUInt32();
        uint16 forceValue = fields[1].GetUInt16();
        bool isBoss = fields[2].GetUInt8() != 0;
        ++forceRows;
        if (!creatureEntry || !forceValue ||
            !objectives.CreatureForces.insert(std::make_pair(creatureEntry, KeystoneCreatureForceData())).second)
        {
            KeystoneDebugLog("repository", "Objectives rejected: invalid/duplicate force row map=%u mask=%u entry=%u value=%u rows=%u",
                mapId, difficultyMask, creatureEntry, forceValue, forceRows);
            objectives.BossEntries.clear();
            objectives.CreatureForces.clear();
            objectives.BossCreatureEntries.clear();
            return false;
        }

        KeystoneCreatureForceData& forceData = objectives.CreatureForces[creatureEntry];
        forceData.Value = forceValue;
        forceData.IsBoss = isBoss;
    } while (forceResult->NextRow());

    if (objectives.BossEntries.empty() || objectives.CreatureForces.empty())
    {
        KeystoneDebugLog("repository", "Objectives rejected: empty final objectives map=%u mask=%u bossRows=%u bossCount=%u forceRows=%u forceCount=%u",
            mapId, difficultyMask, bossRows, uint32(objectives.BossEntries.size()), forceRows, uint32(objectives.CreatureForces.size()));
        objectives.BossEntries.clear();
        objectives.CreatureForces.clear();
        objectives.BossCreatureEntries.clear();
        return false;
    }

    KeystoneDebugLog("repository", "Objectives loaded map=%u mask=%u bossRows=%u bossCount=%u forceRows=%u forceCount=%u",
        mapId, difficultyMask, bossRows, uint32(objectives.BossEntries.size()), forceRows, uint32(objectives.CreatureForces.size()));
    return true;
}

bool KeystoneRunRepository::CreateRun(uint16 mapId, uint32 instanceId, uint8 difficulty,
    uint8 keystoneLevel, uint32 timeLimitMs, uint32 requiredForces,
    uint32 keyOwnerGuid, uint32 keyItemGuid,
    KeystoneRunRoster const& roster, uint64& runId)
{
    KeystoneDebugLog("repository", "CreateRun map=%u instance=%u difficulty=%u level=%u owner=%u item=%u members=%u frozen=%u", mapId, instanceId, difficulty, keystoneLevel, keyOwnerGuid, keyItemGuid, uint32(roster.GetMemberCount()), roster.IsFrozen() ? 1 : 0);

    runId = 0;
    if (!mapId || !instanceId || !timeLimitMs || !requiredForces ||
        !keystoneLevel || !keyOwnerGuid || !keyItemGuid ||
        !roster.IsFrozen() || roster.GetMemberCount() != KeystoneRunRoster::MAX_MEMBERS)
        {

        KeystoneDebugLog("repository", "CreateRun failed at line %d", __LINE__);
        return false;
        }

    bool ownerIsMember = false;
    for (uint8 i = 0; i < KeystoneRunRoster::MAX_MEMBERS; ++i)
    {
        uint32 characterGuid = 0;
        if (!roster.GetMemberGuid(i, characterGuid) || !characterGuid)
        {

            KeystoneDebugLog("repository", "CreateRun failed at line %d", __LINE__);
        return false;
        }
        if (characterGuid == keyOwnerGuid)
            ownerIsMember = true;
    }

    if (!ownerIsMember)
        {

        KeystoneDebugLog("repository", "CreateRun failed at line %d", __LINE__);
        return false;
        }

    KeystoneItemRecord keyRecord;
    if (!LoadKeystoneForItem(keyOwnerGuid, keyItemGuid, keyRecord) ||
        keyRecord.MapId != mapId || keyRecord.Level != keystoneLevel ||
        keyRecord.ActiveRunId)
        {

        KeystoneDebugLog("repository", "CreateRun failed at line %d", __LINE__);
        return false;
        }

    PreparedStatement* activeInstanceStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_ACTIVE_INSTANCE);
    activeInstanceStmt->setUInt16(0, mapId);
    activeInstanceStmt->setUInt32(1, instanceId);
    if (CharacterDatabase.Query(activeInstanceStmt))
        {

        KeystoneDebugLog("repository", "CreateRun failed at line %d", __LINE__);
        return false;
        }

    // UUID_SHORT is generated by MySQL and avoids relying on auto-increment
    // retrieval from a different pooled connection.
    PreparedStatement* idStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_NEW_RUN_ID);
    PreparedQueryResult idResult = CharacterDatabase.Query(idStmt);
    if (!idResult)
        {

        KeystoneDebugLog("repository", "CreateRun failed at line %d", __LINE__);
        return false;
        }

    uint64 candidateRunId = idResult->Fetch()[0].GetUInt64();
    if (!candidateRunId)
        {

        KeystoneDebugLog("repository", "CreateRun failed at line %d", __LINE__);
        return false;
        }

    PreparedStatement* existsStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_RUN_EXISTS);
    existsStmt->setUInt64(0, candidateRunId);
    if (CharacterDatabase.Query(existsStmt))
        {

        KeystoneDebugLog("repository", "CreateRun failed at line %d", __LINE__);
        return false;
        }

    SQLTransaction transaction = CharacterDatabase.BeginTransaction();

    // Reserve both the map/instance and physical key. Unique indexes on the
    // active table serialize competing starts, including starts using different
    // keys in the same instance.
    PreparedStatement* activeLockStmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_KEYSTONE_ACTIVE_INSTANCE);
    activeLockStmt->setUInt16(0, mapId);
    activeLockStmt->setUInt32(1, instanceId);
    activeLockStmt->setUInt64(2, candidateRunId);
    activeLockStmt->setUInt32(3, keyOwnerGuid);
    activeLockStmt->setUInt32(4, keyItemGuid);
    activeLockStmt->setUInt32(5, keyOwnerGuid);
    activeLockStmt->setUInt32(6, keyItemGuid);
    activeLockStmt->setUInt16(7, mapId);
    activeLockStmt->setUInt8(8, keystoneLevel);
    activeLockStmt->setUInt16(9, mapId);
    activeLockStmt->setUInt32(10, instanceId);
    transaction->Append(activeLockStmt);

    PreparedStatement* lockStmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_KEYSTONE_LOCK);
    lockStmt->setUInt64(0, candidateRunId);
    lockStmt->setUInt32(1, keyOwnerGuid);
    lockStmt->setUInt32(2, keyItemGuid);
    lockStmt->setUInt16(3, mapId);
    lockStmt->setUInt8(4, keystoneLevel);
    lockStmt->setUInt16(5, mapId);
    lockStmt->setUInt32(6, instanceId);
    transaction->Append(lockStmt);

    PreparedStatement* runStmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_KEYSTONE_RUN);
    runStmt->setUInt64(0, candidateRunId);
    runStmt->setUInt16(1, mapId);
    runStmt->setUInt32(2, instanceId);
    runStmt->setUInt8(3, difficulty);
    runStmt->setUInt8(4, keystoneLevel);
    runStmt->setUInt32(5, keyOwnerGuid);
    runStmt->setUInt32(6, keyItemGuid);
    runStmt->setUInt32(7, timeLimitMs);
    runStmt->setUInt32(8, requiredForces);
    runStmt->setUInt32(9, keyOwnerGuid);
    runStmt->setUInt32(10, keyItemGuid);
    runStmt->setUInt16(11, mapId);
    runStmt->setUInt8(12, keystoneLevel);
    runStmt->setUInt64(13, candidateRunId);
    runStmt->setUInt64(14, candidateRunId);
    runStmt->setUInt16(15, mapId);
    runStmt->setUInt32(16, instanceId);
    transaction->Append(runStmt);

    for (uint8 i = 0; i < KeystoneRunRoster::MAX_MEMBERS; ++i)
    {
        uint32 characterGuid = 0;
        roster.GetMemberGuid(i, characterGuid);

        PreparedStatement* memberStmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_KEYSTONE_RUN_MEMBER);
        memberStmt->setUInt64(0, candidateRunId);
        memberStmt->setUInt32(1, characterGuid);
        memberStmt->setUInt8(2, 0);
        memberStmt->setUInt64(3, candidateRunId);
        transaction->Append(memberStmt);
    }

    CharacterDatabase.DirectCommitTransaction(transaction);

    // DirectCommitTransaction returns void in this fork. Verify every durable
    // invariant after commit; do not infer success from the absence of an error.
    PreparedStatement* verifyRunStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_RUN_EXISTS);
    verifyRunStmt->setUInt64(0, candidateRunId);
    PreparedQueryResult runResult = CharacterDatabase.Query(verifyRunStmt);

    PreparedStatement* verifyMembersStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_RUN_MEMBER_COUNT);
    verifyMembersStmt->setUInt64(0, candidateRunId);
    PreparedQueryResult membersResult = CharacterDatabase.Query(verifyMembersStmt);

    PreparedStatement* verifyLockStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_LOCK);
    verifyLockStmt->setUInt32(0, keyOwnerGuid);
    verifyLockStmt->setUInt32(1, keyItemGuid);
    PreparedQueryResult lockResult = CharacterDatabase.Query(verifyLockStmt);

    PreparedStatement* verifyActiveStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_ACTIVE_INSTANCE);
    verifyActiveStmt->setUInt16(0, mapId);
    verifyActiveStmt->setUInt32(1, instanceId);
    PreparedQueryResult activeResult = CharacterDatabase.Query(verifyActiveStmt);

    bool runInserted = false;
    if (runResult)
        runInserted = true;

    bool membersInserted = membersResult &&
        membersResult->Fetch()[0].GetUInt64() == KeystoneRunRoster::MAX_MEMBERS;
    bool keyLocked = false;
    if (lockResult)
    {
        Field* lockFields = lockResult->Fetch();
        keyLocked = !lockFields[0].IsNull() &&
            lockFields[0].GetUInt64() == candidateRunId;
    }
    bool instanceLocked = activeResult &&
        activeResult->Fetch()[0].GetUInt64() == candidateRunId;

    if (!runInserted || !membersInserted || !keyLocked || !instanceLocked)
    {
        KeystoneRunRepository::TerminalizeRun(candidateRunId, KEYSTONE_RUN_INTERRUPTED, false, 0);
        UnlockKeystoneItem(keyOwnerGuid, keyItemGuid, candidateRunId);
        runId = 0;
        KeystoneDebugLog("repository", "CreateRun failed at line %d", __LINE__);
        return false;
    }

    runId = candidateRunId;
    KeystoneDebugLog("repository", "CreateRun committed and verified run=%llu", (unsigned long long)runId);
    return true;
}


bool KeystoneRunRepository::CompleteRunWithReward(uint64 runId, uint32 ownerGuid, uint32 itemGuid,
    uint8 newKeyLevel, bool depleted, uint32 elapsedMs, uint32 forcesCurrent,
    uint16 deaths, uint8 bestLevel)
{
    KeystoneDebugLog("repository", "CompleteRunWithReward run=%llu owner=%u item=%u level=%u depleted=%u elapsed=%u forces=%u deaths=%u", (unsigned long long)runId, ownerGuid, itemGuid, newKeyLevel, depleted ? 1 : 0, elapsedMs, forcesCurrent, uint32(deaths));

    if (!runId || !ownerGuid || !itemGuid || !newKeyLevel)
        return false;

    SQLTransaction transaction = CharacterDatabase.BeginTransaction();

    PreparedStatement* claimStmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_KEYSTONE_COMPLETE_REWARD);
    claimStmt->setUInt8(0, depleted ? 0 : newKeyLevel);
    claimStmt->setUInt32(1, elapsedMs);
    claimStmt->setUInt32(2, forcesCurrent);
    claimStmt->setUInt16(3, deaths);
    claimStmt->setUInt64(4, runId);
    claimStmt->setUInt32(5, ownerGuid);
    claimStmt->setUInt32(6, itemGuid);
    claimStmt->setUInt64(7, runId);
    transaction->Append(claimStmt);

    PreparedStatement* keyStmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_KEYSTONE_COMPLETE_KEY);
    keyStmt->setUInt8(0, newKeyLevel);
    keyStmt->setUInt8(1, depleted ? 1 : 0);
    keyStmt->setUInt32(2, ownerGuid);
    keyStmt->setUInt32(3, itemGuid);
    keyStmt->setUInt64(4, runId);
    keyStmt->setUInt64(5, runId);
    transaction->Append(keyStmt);

    if (!depleted && bestLevel)
    {
        PreparedStatement* bestStmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_KEYSTONE_BEST_RUN);
        bestStmt->setUInt8(0, bestLevel);
        bestStmt->setUInt32(1, elapsedMs);
        bestStmt->setUInt64(2, runId);
        transaction->Append(bestStmt);
    }

    PreparedStatement* activeDeleteStmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_KEYSTONE_ACTIVE_INSTANCE);
    activeDeleteStmt->setUInt64(0, runId);
    transaction->Append(activeDeleteStmt);

    // The reward flag, key update, best-run rows, and instance-lock release
    // commit together. Replaying is idempotent and cannot claim twice.
    CharacterDatabase.DirectCommitTransaction(transaction);

    PreparedStatement* verifyRunStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_REWARD_VERIFY);
    verifyRunStmt->setUInt64(0, runId);
    PreparedQueryResult runResult = CharacterDatabase.Query(verifyRunStmt);
    if (!runResult)
        return false;

    Field* runFields = runResult->Fetch();
    if (runFields[0].GetString() != "COMPLETED" || runFields[1].GetUInt8() == 0)
        return false;

    KeystoneItemRecord keyRecord;
    if (!LoadKeystoneForItem(ownerGuid, itemGuid, keyRecord))
        return false;

    return keyRecord.Level == newKeyLevel &&
        keyRecord.IsDepleted == depleted &&
        keyRecord.ActiveRunId == 0;
}

bool KeystoneRunRepository::TerminalizeRun(uint64 runId, KeystoneRunStatus terminalState,
    bool hasResultLevel, uint8 resultLevel, uint32 elapsedMs,
    uint32 forcesCurrent, uint16 deaths, bool depleteKey)
{
    KeystoneDebugLog("repository", "TerminalizeRun run=%llu state=%u depleteKey=%u", (unsigned long long)runId, uint32(terminalState), depleteKey ? 1 : 0);

    char const* persistedState = GetPersistedTerminalState(terminalState);
    if (!runId || !persistedState)
        return false;

    SQLTransaction transaction = CharacterDatabase.BeginTransaction();
    PreparedStatement* updateStmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_KEYSTONE_RUN_TERMINAL);
    updateStmt->setString(0, persistedState);
    if (hasResultLevel)
        updateStmt->setUInt8(1, resultLevel);
    else
        updateStmt->setNull(1);
    updateStmt->setUInt32(2, elapsedMs);
    updateStmt->setUInt32(3, forcesCurrent);
    updateStmt->setUInt16(4, deaths);
    updateStmt->setUInt64(5, runId);
    transaction->Append(updateStmt);

    PreparedStatement* unlockStmt = CharacterDatabase.GetPreparedStatement(
        depleteKey ? CHAR_UPD_KEYSTONE_DEPL_TERMINAL : CHAR_UPD_KEYSTONE_UNLOCK_TERMINAL);
    unlockStmt->setUInt64(0, runId);
    transaction->Append(unlockStmt);

    PreparedStatement* activeDeleteStmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_KEYSTONE_ACTIVE_INSTANCE);
    activeDeleteStmt->setUInt64(0, runId);
    transaction->Append(activeDeleteStmt);

    // This fork's direct transaction API is synchronous but has no success
    // return. Read the persisted state after commit rather than trusting it.
    CharacterDatabase.DirectCommitTransaction(transaction);

    PreparedStatement* verifyStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_RUN_STATE);
    verifyStmt->setUInt64(0, runId);
    PreparedQueryResult result = CharacterDatabase.Query(verifyStmt);
    if (!result)
        return false;

    return result->Fetch()[0].GetString() == persistedState;
}

bool KeystoneRunRepository::SaveRunSnapshot(uint64 runId, KeystoneRunState const& state,
    uint32 forcesCurrent, uint16 deaths)
{
    KeystoneDebugLog("repository", "SaveRunSnapshot run=%llu status=%u elapsed=%u forces=%u deaths=%u", (unsigned long long)runId, uint32(state.GetStatus()), state.GetElapsedMs(), forcesCurrent, uint32(deaths));

    char const* persistedState = GetPersistedState(state.GetStatus());
    if (!runId || !persistedState)
        return false;

    PreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_KEYSTONE_RUN_SNAPSHOT);
    stmt->setString(0, persistedState);
    stmt->setString(1, persistedState);
    stmt->setString(2, persistedState);
    stmt->setUInt32(3, state.GetElapsedMs());
    stmt->setUInt32(4, forcesCurrent);
    stmt->setUInt16(5, deaths);
    stmt->setUInt64(6, runId);

    CharacterDatabase.DirectExecute(stmt);
    return true;
}

bool KeystoneRunRepository::InterruptStaleActiveRuns()
{
    KeystoneDebugLog("repository", "InterruptStaleActiveRuns startup recovery begin");

    PreparedStatement* schemaStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_SCHEMA_READY);
    PreparedQueryResult schemaResult = CharacterDatabase.Query(schemaStmt);
    if (!schemaResult || schemaResult->Fetch()[0].GetUInt64() == 0)
        return false;

    SQLTransaction transaction = CharacterDatabase.BeginTransaction();

    PreparedStatement* unlockStmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_KEYSTONE_UNLOCK_STALE_KEYS);
    transaction->Append(unlockStmt);

    PreparedStatement* interruptStmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_KEYSTONE_INTERRUPT_ACTIVE);
    transaction->Append(interruptStmt);

    PreparedStatement* activeDeleteStmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_KEYSTONE_ACTIVE_INSTANCES);
    transaction->Append(activeDeleteStmt);

    // Unlock reservations, interrupt active runs, and clear instance guards atomically before instances load.
    CharacterDatabase.DirectCommitTransaction(transaction);

    PreparedStatement* verifyStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_ACTIVE_RUN_COUNT);
    PreparedQueryResult verifyResult = CharacterDatabase.Query(verifyStmt);

    PreparedStatement* activeInstanceCountStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_ACTIVE_INSTANCE_COUNT);
    PreparedQueryResult activeInstanceCountResult = CharacterDatabase.Query(activeInstanceCountStmt);

    return verifyResult && verifyResult->Fetch()[0].GetUInt64() == 0 &&
        activeInstanceCountResult && activeInstanceCountResult->Fetch()[0].GetUInt64() == 0;
}
