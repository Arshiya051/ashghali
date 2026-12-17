#include "KeystoneDatabaseRepository.h"

#include "DatabaseEnv.h"
#include "PreparedStatement.h"

#include <cstdlib>
#include <cstring>
#include <set>

bool KeystoneDatabaseRepository::IsSchemaReady()
{
    PreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_SCHEMA_READY);
    PreparedQueryResult result = CharacterDatabase.Query(stmt);
    return result && (*result)[0].GetUInt64() != 0;
}

bool KeystoneDatabaseRepository::LoadDungeonConfig(uint16 mapId, KeystoneDungeonConfig& config)
{
    PreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_DUNGEON_CONFIG);
    stmt->setUInt16(0, mapId);

    PreparedQueryResult result = CharacterDatabase.Query(stmt);
    if (!result)
        return false;

    Field* fields = result->Fetch();
    config.enabled = fields[0].GetBool();
    config.timeLimitSeconds = fields[1].GetUInt16();
    config.requiredForces = fields[2].GetUInt32();
    config.healthDamageMultiplierPerLevel = static_cast<float>(fields[3].GetDouble());
    config.minKeystoneLevel = fields[4].GetUInt8();
    config.maxKeystoneLevel = fields[5].GetUInt8();
    config.twoUpgradeRemainingPercent = fields[6].GetUInt8();
    config.threeUpgradeRemainingPercent = fields[7].GetUInt8();

    return config.enabled && config.timeLimitSeconds > 0 &&
        config.requiredForces > 0 && config.minKeystoneLevel <= config.maxKeystoneLevel &&
        config.twoUpgradeRemainingPercent <= 100 &&
        config.threeUpgradeRemainingPercent <= 100;
}

bool KeystoneDatabaseRepository::LoadBosses(uint16 mapId, uint8 difficultyMask,
    std::vector<KeystoneBossDefinition>& bosses)
{
    bosses.clear();
    if (!difficultyMask)
        return false;

    PreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_BOSSES);
    stmt->setUInt16(0, mapId);
    stmt->setUInt8(1, difficultyMask);

    PreparedQueryResult result = CharacterDatabase.Query(stmt);
    if (!result)
        return false;

    do
    {
        Field* fields = result->Fetch();
        KeystoneBossDefinition boss;
        boss.bossId = fields[0].GetUInt8();
        boss.creatureEntry = fields[1].GetUInt32();

        if (!boss.creatureEntry)
        {
            bosses.clear();
            return false;
        }

        bosses.push_back(boss);
    } while (result->NextRow());

    return !bosses.empty();
}

bool KeystoneDatabaseRepository::LoadForces(uint16 mapId, uint8 difficultyMask,
    std::vector<KeystoneForceDefinition>& forces)
{
    forces.clear();
    if (!difficultyMask)
        return false;

    PreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_FORCES);
    stmt->setUInt16(0, mapId);
    stmt->setUInt8(1, difficultyMask);

    PreparedQueryResult result = CharacterDatabase.Query(stmt);
    if (!result)
        return false;

    do
    {
        Field* fields = result->Fetch();
        KeystoneForceDefinition force;
        force.creatureEntry = fields[0].GetUInt32();
        force.forcesValue = fields[1].GetUInt16();
        force.isBoss = fields[2].GetBool();

        if (!force.creatureEntry || !force.forcesValue)
        {
            forces.clear();
            return false;
        }

        forces.push_back(force);
    } while (result->NextRow());

    return !forces.empty();
}

bool KeystoneDatabaseRepository::LoadKey(uint32 ownerGuid, uint32 itemGuid,
    KeystoneKeyRecord& key)
{
    PreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_ITEM);
    stmt->setUInt32(0, ownerGuid);
    stmt->setUInt32(1, itemGuid);

    PreparedQueryResult result = CharacterDatabase.Query(stmt);
    if (!result)
        return false;

    Field* fields = result->Fetch();
    key.mapId = fields[0].GetUInt16();
    key.level = fields[1].GetUInt8();
    key.depleted = fields[2].GetBool();
    key.activeRunId = fields[3].IsNull() ? 0 : fields[3].GetUInt64();
    return true;
}

bool KeystoneDatabaseRepository::GetActiveRun(uint16 mapId, uint32 instanceId, uint64& runId)
{
    runId = 0;

    PreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_ACTIVE_INSTANCE);
    stmt->setUInt16(0, mapId);
    stmt->setUInt32(1, instanceId);

    PreparedQueryResult result = CharacterDatabase.Query(stmt);
    if (!result)
        return false;

    runId = (*result)[0].GetUInt64();
    return runId != 0;
}

bool KeystoneDatabaseRepository::CreateRun(uint16 mapId, uint32 instanceId,
    uint8 difficulty, uint8 keystoneLevel, uint32 ownerGuid, uint32 itemGuid,
    uint32 timeLimitMs, uint32 requiredForces,
    std::vector<uint32> const& memberGuids, uint64& runId)
{
    runId = 0;

    if (!mapId || !ownerGuid || !itemGuid || !timeLimitMs || !requiredForces ||
        memberGuids.size() != 5)
        return false;

    std::set<uint32> uniqueMembers;
    bool ownerIsMember = false;
    for (std::vector<uint32>::const_iterator itr = memberGuids.begin();
        itr != memberGuids.end(); ++itr)
    {
        if (!*itr || !uniqueMembers.insert(*itr).second)
            return false;
        if (*itr == ownerGuid)
            ownerIsMember = true;
    }

    if (!ownerIsMember)
        return false;

    KeystoneKeyRecord key;
    if (!LoadKey(ownerGuid, itemGuid, key) || key.mapId != mapId ||
        key.level != keystoneLevel || key.depleted || key.activeRunId)
        return false;

    uint64 existingRun = 0;
    if (GetActiveRun(mapId, instanceId, existingRun))
        return false;

    PreparedStatement* idStatement = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_NEW_RUN_ID);
    PreparedQueryResult idResult = CharacterDatabase.Query(idStatement);
    if (!idResult)
        return false;

    runId = (*idResult)[0].GetUInt64();
    if (!runId)
        return false;

    SQLTransaction transaction = CharacterDatabase.BeginTransaction();

    // The active-instance table has unique keys for map/instance and for the
    // physical Keystone item. This prevents two simultaneous runs from
    // reserving the same instance or item.
    PreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_KEYSTONE_ACTIVE_INSTANCE);
    stmt->setUInt16(0, mapId);
    stmt->setUInt32(1, instanceId);
    stmt->setUInt64(2, runId);
    stmt->setUInt32(3, ownerGuid);
    stmt->setUInt32(4, itemGuid);
    stmt->setUInt32(5, ownerGuid);
    stmt->setUInt32(6, itemGuid);
    stmt->setUInt16(7, mapId);
    stmt->setUInt8(8, keystoneLevel);
    transaction->Append(stmt);

    stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_KEYSTONE_LOCK);
    stmt->setUInt64(0, runId);
    stmt->setUInt32(1, ownerGuid);
    stmt->setUInt32(2, itemGuid);
    stmt->setUInt16(3, mapId);
    stmt->setUInt8(4, keystoneLevel);
    transaction->Append(stmt);

    stmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_KEYSTONE_RUN);
    stmt->setUInt64(0, runId);
    stmt->setUInt16(1, mapId);
    stmt->setUInt32(2, instanceId);
    stmt->setUInt8(3, difficulty);
    stmt->setUInt8(4, keystoneLevel);
    stmt->setUInt32(5, ownerGuid);
    stmt->setUInt32(6, itemGuid);
    stmt->setUInt32(7, timeLimitMs);
    stmt->setUInt32(8, requiredForces);
    stmt->setUInt32(9, ownerGuid);
    stmt->setUInt32(10, itemGuid);
    stmt->setUInt16(11, mapId);
    stmt->setUInt8(12, keystoneLevel);
    stmt->setUInt64(13, runId);
    stmt->setUInt64(14, runId);
    stmt->setUInt16(15, mapId);
    stmt->setUInt32(16, instanceId);
    transaction->Append(stmt);

    for (std::vector<uint32>::const_iterator itr = memberGuids.begin();
        itr != memberGuids.end(); ++itr)
    {
        stmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_KEYSTONE_RUN_MEMBER);
        stmt->setUInt64(0, runId);
        stmt->setUInt32(1, *itr);
        stmt->setUInt8(2, 0);
        stmt->setUInt64(3, runId);
        transaction->Append(stmt);
    }

    CharacterDatabase.DirectCommitTransaction(transaction);

    // This fork's DirectCommitTransaction API returns void. Verify every
    // durable invariant after commit rather than assuming success.
    PreparedStatement* verifyStatement = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_RUN_EXISTS);
    verifyStatement->setUInt64(0, runId);
    PreparedQueryResult runResult = CharacterDatabase.Query(verifyStatement);

    verifyStatement = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_RUN_MEMBER_COUNT);
    verifyStatement->setUInt64(0, runId);
    PreparedQueryResult memberResult = CharacterDatabase.Query(verifyStatement);

    verifyStatement = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_LOCK);
    verifyStatement->setUInt32(0, ownerGuid);
    verifyStatement->setUInt32(1, itemGuid);
    PreparedQueryResult keyResult = CharacterDatabase.Query(verifyStatement);

    uint64 activeRun = 0;
    bool const activeInstanceReserved = GetActiveRun(mapId, instanceId, activeRun) && activeRun == runId;
    bool const keyReserved = keyResult && !(*keyResult)[0].IsNull() &&
        (*keyResult)[0].GetUInt64() == runId;
    bool runInserted = false;
    if (runResult)
        runInserted = true;
    bool const rosterInserted = memberResult && (*memberResult)[0].GetUInt64() == 5;

    if (activeInstanceReserved && keyReserved && runInserted && rosterInserted)
        return true;

    // Compensate for a partially applied transaction. These statements are
    // conditional on this generated run ID and cannot unlock another run.
    SQLTransaction cleanup = CharacterDatabase.BeginTransaction();

    stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_KEYSTONE_UNLOCK_ITEM);
    stmt->setUInt32(0, ownerGuid);
    stmt->setUInt32(1, itemGuid);
    stmt->setUInt64(2, runId);
    cleanup->Append(stmt);

    stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_KEYSTONE_ACTIVE_INSTANCE);
    stmt->setUInt64(0, runId);
    cleanup->Append(stmt);

    CharacterDatabase.DirectCommitTransaction(cleanup);
    runId = 0;
    return false;
}

bool KeystoneDatabaseRepository::CompleteRun(uint64 runId, uint32 ownerGuid,
    uint32 itemGuid, uint8 resultLevel, bool depleted, uint32 elapsedMs,
    uint32 forces, uint16 deaths)
{
    if (!runId || !ownerGuid || !itemGuid || !resultLevel)
        return false;

    SQLTransaction transaction = CharacterDatabase.BeginTransaction();

    PreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_KEYSTONE_COMPLETE_REWARD);
    stmt->setUInt8(0, resultLevel);
    stmt->setUInt32(1, elapsedMs);
    stmt->setUInt32(2, forces);
    stmt->setUInt16(3, deaths);
    stmt->setUInt64(4, runId);
    stmt->setUInt32(5, ownerGuid);
    stmt->setUInt32(6, itemGuid);
    stmt->setUInt64(7, runId);
    transaction->Append(stmt);

    stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_KEYSTONE_COMPLETE_KEY);
    stmt->setUInt8(0, resultLevel);
    stmt->setBool(1, depleted);
    stmt->setUInt32(2, ownerGuid);
    stmt->setUInt32(3, itemGuid);
    stmt->setUInt64(4, runId);
    stmt->setUInt64(5, runId);
    transaction->Append(stmt);

    stmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_KEYSTONE_BEST_RUN);
    stmt->setUInt8(0, resultLevel);
    stmt->setUInt32(1, elapsedMs);
    stmt->setUInt64(2, runId);
    transaction->Append(stmt);

    stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_KEYSTONE_ACTIVE_INSTANCE);
    stmt->setUInt64(0, runId);
    transaction->Append(stmt);

    CharacterDatabase.DirectCommitTransaction(transaction);

    stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_REWARD_VERIFY);
    stmt->setUInt64(0, runId);
    PreparedQueryResult rewardResult = CharacterDatabase.Query(stmt);
    if (!rewardResult || (*rewardResult)[0].GetString() != "COMPLETED" ||
        !(*rewardResult)[1].GetBool())
        return false;

    KeystoneKeyRecord key;
    return LoadKey(ownerGuid, itemGuid, key) &&
        key.activeRunId == 0 && key.level == resultLevel && key.depleted == depleted;
}

bool KeystoneDatabaseRepository::FinishRunWithoutReward(uint64 runId,
    uint32 ownerGuid, uint32 itemGuid, char const* terminalState,
    uint32 elapsedMs, uint32 forces, uint16 deaths)
{
    if (!runId || !ownerGuid || !itemGuid || !terminalState ||
        (strcmp(terminalState, "FAILED") && strcmp(terminalState, "INTERRUPTED")))
        return false;

    SQLTransaction transaction = CharacterDatabase.BeginTransaction();

    PreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_KEYSTONE_RUN_TERMINAL);
    stmt->setString(0, terminalState);
    stmt->setUInt8(1, 0);
    stmt->setUInt32(2, elapsedMs);
    stmt->setUInt32(3, forces);
    stmt->setUInt16(4, deaths);
    stmt->setUInt64(5, runId);
    transaction->Append(stmt);

    stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_KEYSTONE_UNLOCK_TERMINAL);
    stmt->setUInt64(0, runId);
    transaction->Append(stmt);

    stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_KEYSTONE_ACTIVE_INSTANCE);
    stmt->setUInt64(0, runId);
    transaction->Append(stmt);

    CharacterDatabase.DirectCommitTransaction(transaction);

    stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_RUN_STATE);
    stmt->setUInt64(0, runId);
    PreparedQueryResult stateResult = CharacterDatabase.Query(stmt);
    if (!stateResult || (*stateResult)[0].GetString() != terminalState)
        return false;

    KeystoneKeyRecord key;
    return LoadKey(ownerGuid, itemGuid, key) && key.activeRunId == 0;
}

void KeystoneDatabaseRepository::RecoverInterruptedRuns()
{
    SQLTransaction transaction = CharacterDatabase.BeginTransaction();

    // Release key locks while their owning runs are still in an active state,
    // then mark those runs interrupted and clear all ephemeral instance locks.
    PreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_KEYSTONE_UNLOCK_STALE_KEYS);
    transaction->Append(stmt);

    stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_KEYSTONE_INTERRUPT_ACTIVE);
    transaction->Append(stmt);

    stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_KEYSTONE_ACTIVE_INSTANCES);
    transaction->Append(stmt);

    CharacterDatabase.DirectCommitTransaction(transaction);
}

bool KeystoneDatabaseRepository::SaveSnapshot(uint64 runId, char const* state,
    uint32 elapsedMs, uint32 forces, uint16 deaths)
{
    if (!runId || !state ||
        (strcmp(state, "COUNTDOWN") && strcmp(state, "RUNNING") && strcmp(state, "OVERTIME")))
        return false;

    PreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_KEYSTONE_RUN_SNAPSHOT);
    stmt->setString(0, state);
    stmt->setString(1, state);
    stmt->setUInt32(2, elapsedMs);
    stmt->setUInt32(3, forces);
    stmt->setUInt16(4, deaths);
    stmt->setUInt64(5, runId);
    CharacterDatabase.DirectExecute(stmt);
    return true;
}
