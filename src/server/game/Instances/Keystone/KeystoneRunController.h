/*
 * Keystone Pilot - per-instance run orchestration primitive.
 *
 * Group validation, item ownership/consumption, and InstanceScript ownership
 * remain the caller's responsibility. This controller owns only the active
 * run lifecycle after those checks have succeeded.
 */

#ifndef KEYSTONE_RUN_CONTROLLER_H
#define KEYSTONE_RUN_CONTROLLER_H

#include "KeystoneCreatureCredit.h"
#include "KeystoneRunProgress.h"
#include "KeystoneRunRepository.h"
#include "KeystoneRunRoster.h"
#include "KeystoneRunState.h"

#include <map>
#include <set>
#include <string>
#include <vector>

class Creature;
class Player;
class Unit;
class InstanceScript;

class KeystoneRunController
{
public:
    explicit KeystoneRunController(InstanceScript* instance);

    // A controller instance is single-use. The caller must validate the exact
    // five-player group and target instance before calling Start.
    bool Start(uint16 mapId, uint32 instanceId, uint8 difficulty,
        uint8 difficultyMask, uint8 keystoneLevel,
        uint32 keyOwnerGuid, uint32 keyItemGuid,
        KeystoneRunRoster const& roster);

    bool Update(uint32 diff);
    bool OnCreatureKill(Creature* creature, Player* creditedPlayer);
    bool OnBossStateChange(uint32 bossId, bool isDone);
    bool OnPlayerDeath(Player* deadPlayer);
    void OnPlayerEnter(Player* player);
    void OnPlayerLeave(Player* player);
    bool Fail();
    bool Interrupt(bool depleteKey = false);

    bool IsActive() const { return _started && _state.IsActive(); }
    bool ShouldSuppressLoot() const { return _started; }
    bool ShouldSuppressInstanceSave() const { return _started; }
    uint32 GetRewardLootId() const { return _rewardLootId; }
    uint8 GetKeystoneLevel() const { return _keystoneLevel; }
    bool IsRosterLocked() const { return _started && _state.GetStatus() != KEYSTONE_RUN_FAILED && _state.GetStatus() != KEYSTONE_RUN_INTERRUPTED; }
    bool IsScalingActive() const { return _started && (_state.GetStatus() == KEYSTONE_RUN_RUNNING || _state.GetStatus() == KEYSTONE_RUN_OVERTIME); }
    void TrackScaledCreature(Creature* creature);
    void TryApplyRagingAffix(Creature* creature, uint32 incomingDamage);
    bool IsRagingAffixCreature(Creature const* creature) const;
    bool HasAffix(char const* name) const;
    float GetCreatureScalingMultiplier(Creature const* creature) const;
    void ApplyNecroticAffix(Unit* attacker, Unit* victim, uint32 damage);
    KeystoneRunStatus GetStatus() const { return _state.GetStatus(); }
    uint64 GetRunId() const { return _runId; }
    uint32 GetElapsedMs() const { return _state.GetElapsedMs(); }
    uint32 GetTimeRemainingMs() const { return _state.GetTimeRemainingMs(); }
    float GetScalingMultiplier() const;
    KeystoneRunProgress const& GetProgress() const { return _progress; }
    KeystoneRunRoster const& GetRoster() const { return _roster; }

private:
    void Checkpoint();
    void ReleaseTemporaryInstanceBinds();
    void SendProgress();
    bool TryComplete();
    void UpdateRagingAffix(uint32 diff);
    void UpdateBurstingAffix(uint32 diff);
    void UpdateVolcanicAffix(uint32 diff);
    void UpdateQuakingAffix(uint32 diff);
    void UpdateGrievousAffix(uint32 diff);
    void UpdateInspiringAffix(uint32 diff);
    void UpdateStormingAffix(uint32 diff);
    void UpdateExplosiveAffix(uint32 diff);
    void UpdateThunderingAffix(uint32 diff);
    void UpdatePridefulAffix();
    void ApplyShroudedAffix();
    void ApplyBolsteringAffix(Creature* deadCreature);
    void SpawnTeemingEnemy(Creature* source, Player* creditedPlayer);
    void ClearWeeklyAffixes();
    void SpawnSanguinePool(Creature* creature, Player* creditedPlayer);
    void UpdateSanguineAffix(uint32 diff);
    void ClearSanguineAffix();
    void ApplyRagingAffix(Creature* creature);
    void ClearRagingAffix();
    void ClearScaling();

    KeystoneRunState _state;
    KeystoneRunRoster _roster;
    KeystoneRunProgress _progress;
    KeystoneCreatureCredit _creatureCredit;
    KeystoneDungeonConfig _config;
    KeystoneDungeonObjectives _objectives;
    uint64 _runId;
    uint32 _checkpointTimer;
    uint8 _keystoneLevel;
    std::string _activeAffixList;
    float _scalingMultiplier;
    uint32 _keyOwnerGuid;
    uint32 _keyItemGuid;
    uint32 _rewardLootId;
    bool _rewardChestSpawned;
    uint64 _rewardChestGuid;
    bool _rewardAutoLootProcessed;
    bool _started;
    bool _depleted;
    InstanceScript* _instance;
    uint32 _completionRetryTimer;
    bool _completionAttemptPending;
    struct SanguinePool
    {
        uint64 TriggerGuid;
        uint32 RemainingMs;
    };

    uint32 _ragingAffixTimer;
    uint32 _sanguineAffixTimer;
    uint32 _burstingTimer;
    uint8 _burstingStacks;
    uint32 _volcanicTimer;
    uint32 _quakingTimer;
    uint32 _quakingWarningTimer;
    bool _quakingPending;
    uint32 _grievousTimer;
    uint32 _inspiringTimer;
    uint32 _stormingTimer;
    uint32 _explosiveTimer;
    uint32 _thunderingTimer;
    uint32 _thunderingWarningTimer;
    bool _thunderingPending;
    uint8 _pridefulMilestone;
    std::set<uint64> _inspiringCreatures;
    std::set<uint32> _affixAffectedPlayers;
    std::set<uint64> _teemingSummons;
    std::map<uint64, uint8> _bolsteringStacks;
    struct VolcanicHazard
    {
        uint64 TriggerGuid;
        uint32 RemainingMs;
    };
    std::vector<VolcanicHazard> _volcanicHazards;
    std::vector<VolcanicHazard> _stormingHazards;
    std::vector<VolcanicHazard> _explosiveHazards;
    std::vector<SanguinePool> _sanguinePools;
    std::set<uint64> _ragingAffectedCreatures;
    std::set<uint64> _scaledCreatures;
};

#endif
