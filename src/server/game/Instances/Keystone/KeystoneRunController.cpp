#include "KeystoneRunController.h"

#include "Creature.h"
#include "Player.h"

KeystoneRunController::KeystoneRunController()
    : _runId(0),
      _checkpointTimer(0),
      _keystoneLevel(0),
      _started(false)
{
}

bool KeystoneRunController::Start(uint16 mapId, uint32 instanceId, uint8 difficulty,
    uint8 difficultyMask, uint8 keystoneLevel, uint32 keyOwnerGuid, uint32 keyItemGuid,
    KeystoneRunRoster const& roster)
{
    if (_started || _state.GetStatus() != KEYSTONE_RUN_IDLE ||
        !roster.IsFrozen() || roster.GetMemberCount() != KeystoneRunRoster::MAX_MEMBERS)
        return false;

    if (!KeystoneRunRepository::LoadDungeonConfig(mapId, _config) ||
        !_config.Enabled ||
        keystoneLevel < _config.MinKeystoneLevel ||
        keystoneLevel > _config.MaxKeystoneLevel)
        return false;

    KeystoneItemRecord keyRecord;
    if (!KeystoneRunRepository::LoadKeystoneForItem(keyOwnerGuid, keyItemGuid, keyRecord) ||
        keyRecord.MapId != mapId || keyRecord.Level != keystoneLevel ||
        keyRecord.IsDepleted || keyRecord.ActiveRunId)
        return false;

    if (!KeystoneRunRepository::LoadDungeonObjectives(mapId, difficultyMask, _objectives))
        return false;

    uint8 const bossCount = uint8(_objectives.BossEntries.size());
    _progress = KeystoneRunProgress(bossCount, _config.RequiredForces);
    if (!_progress.IsValid())
        return false;

    uint32 const timeLimitMs = uint32(_config.TimeLimitSeconds) * 1000;
    if (!_state.StartCountdown(10000, timeLimitMs))
        return false;

    uint64 createdRunId = 0;
    if (!KeystoneRunRepository::CreateRun(mapId, instanceId, difficulty,
        keystoneLevel, timeLimitMs, _config.RequiredForces,
        keyOwnerGuid, keyItemGuid, roster, createdRunId))
    {
        _state.Fail();
        return false;
    }

    _roster = roster;
    _runId = createdRunId;
    _keystoneLevel = keystoneLevel;
    _checkpointTimer = 0;
    _started = true;
    return true;
}

bool KeystoneRunController::Update(uint32 diff)
{
    if (!IsActive() || !diff)
        return false;

    bool const stateChanged = _state.Update(diff);
    bool checkpointDue = false;

    if (diff >= 5000 - _checkpointTimer)
    {
        _checkpointTimer = 0;
        checkpointDue = true;
    }
    else
        _checkpointTimer += diff;

    if (stateChanged || checkpointDue)
        Checkpoint();

    return TryComplete() || stateChanged;
}

bool KeystoneRunController::OnCreatureKill(Creature* creature, Player* creditedPlayer)
{
    if (!IsActive() || !creature || !creditedPlayer ||
        (_state.GetStatus() != KEYSTONE_RUN_RUNNING && _state.GetStatus() != KEYSTONE_RUN_OVERTIME) ||
        !_roster.CanEnter(creditedPlayer->GetGUIDLow()))
        return false;

    std::map<uint32, KeystoneCreatureForceData>::const_iterator itr =
        _objectives.CreatureForces.find(creature->GetEntry());
    if (itr == _objectives.CreatureForces.end())
        return false;

    if (!_creatureCredit.Credit(creature->GetGUID(), itr->second.Value, _progress))
        return false;

    if (TryComplete())
        return true;

    Checkpoint();
    return true;
}

bool KeystoneRunController::OnBossStateChange(uint32 bossId, bool isDone)
{
    if (!IsActive() || !isDone || bossId >= 32 ||
        (_state.GetStatus() != KEYSTONE_RUN_RUNNING && _state.GetStatus() != KEYSTONE_RUN_OVERTIME) ||
        _objectives.BossEntries.find(uint8(bossId)) == _objectives.BossEntries.end())
        return false;

    if (!_progress.MarkBossComplete(uint8(bossId)))
        return false;

    if (TryComplete())
        return true;

    Checkpoint();
    return true;
}


bool KeystoneRunController::OnPlayerDeath(Player* deadPlayer)
{
    if (!IsActive() || !deadPlayer ||
        (_state.GetStatus() != KEYSTONE_RUN_RUNNING && _state.GetStatus() != KEYSTONE_RUN_OVERTIME) ||
        !_roster.CanEnter(deadPlayer->GetGUIDLow()) || !_progress.AddDeath())
        return false;

    Checkpoint();
    return true;
}

bool KeystoneRunController::Fail()
{
    if (!IsActive() || !KeystoneRunRepository::TerminalizeRun(
        _runId, KEYSTONE_RUN_FAILED, false, 0))
        return false;

    return _state.Fail();
}

bool KeystoneRunController::Interrupt()
{
    if (!IsActive() || !KeystoneRunRepository::TerminalizeRun(
        _runId, KEYSTONE_RUN_INTERRUPTED, false, 0))
        return false;

    return _state.Interrupt();
}

void KeystoneRunController::Checkpoint()
{
    if (IsActive())
        KeystoneRunRepository::SaveRunSnapshot(_runId, _state,
            _progress.GetCurrentForces(), _progress.GetDeaths());
}

bool KeystoneRunController::TryComplete()
{
    if (!IsActive() || !_progress.IsComplete() ||
        (_state.GetStatus() != KEYSTONE_RUN_RUNNING && _state.GetStatus() != KEYSTONE_RUN_OVERTIME))
        return false;

    bool const inTime = _state.GetStatus() == KEYSTONE_RUN_RUNNING;
    if (!KeystoneRunRepository::TerminalizeRun(_runId, KEYSTONE_RUN_COMPLETED,
        inTime, inTime ? _keystoneLevel : 0))
        return false;

    return _state.Complete();
}
