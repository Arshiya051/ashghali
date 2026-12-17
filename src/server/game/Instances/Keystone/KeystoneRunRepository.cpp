#include "KeystoneRunRepository.h"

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
}

bool KeystoneRunRepository::LoadDungeonConfig(uint16 mapId, KeystoneDungeonConfig& config)
{
    PreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_KEYSTONE_DUNGEON_CONFIG);
    stmt->setUInt16(0, mapId);

    PreparedQueryResult result = CharacterDatabase.Query(stmt);
    if (!result)
        return false;

    Field* fields = result->Fetch();
    config.Enabled = fields[0].GetUInt8() != 0;
    config.TimeLimitSeconds = fields[1].GetUInt16();
    config.RequiredForces = fields[2].GetUInt32();
    // MySQL DECIMAL is returned as text by this fork's Field implementation.
    config.HealthDamageMultiplierPerLevel = float(atof(fields[3].GetString()));
    config.MinKeystoneLevel = fields[4].GetUInt8();
    config.MaxKeystoneLevel = fields[5].GetUInt8();

    if (!config.TimeLimitSeconds || !config.RequiredForces ||
        !config.MinKeystoneLevel || config.MaxKeystoneLevel < config.MinKeystoneLevel ||
        config.HealthDamageMultiplierPerLevel <= 0.0f)
        return false;

    return true;
}

bool KeystoneRunRepository::SaveRunSnapshot(uint64 runId, KeystoneRunState const& state,
    uint32 forcesCurrent, uint16 deaths)
{
    char const* persistedState = GetPersistedState(state.GetStatus());
    if (!runId || !persistedState || state.GetElapsedMs() > 0xFFFFFFFF)
        return false;

    PreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_KEYSTONE_RUN_SNAPSHOT);
    stmt->setString(0, persistedState);
    stmt->setUInt32(1, state.GetElapsedMs());
    stmt->setUInt32(2, forcesCurrent);
    stmt->setUInt16(3, deaths);
    stmt->setUInt64(4, runId);

    CharacterDatabase.DirectExecute(stmt);
    return true;
}

void KeystoneRunRepository::InterruptStaleActiveRuns()
{
    PreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_KEYSTONE_INTERRUPT_ACTIVE);
    CharacterDatabase.DirectExecute(stmt);
}
