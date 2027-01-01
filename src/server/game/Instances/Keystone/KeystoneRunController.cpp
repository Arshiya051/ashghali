#include "KeystoneRunController.h"
#include "KeystoneDebugLog.h"

#include "Creature.h"
#include "CreatureAI.h"
#include "TemporarySummon.h"
#include "GameObject.h"
#include "Player.h"
#include "WorldSession.h"
#include "Item.h"
#include "ObjectAccessor.h"
#include "KeystoneItemCatalog.h"
#include "Group.h"
#include "Map.h"
#include "InstanceScript.h"
#include "InstanceSaveMgr.h"
#include "KeystoneRunRules.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "CellImpl.h"
#include "SpellMgr.h"
#include "SpellAuras.h"
#include "SpellAuraEffects.h"
#include "ObjectMgr.h"
#include "LootMgr.h"
#include "Mail.h"
#include "DatabaseEnv.h"
#include "LFGMgr.h"
#include "Util.h"
#include "Config.h"

#include <algorithm>
#include <cmath>
#include <cctype>
#include <string>


namespace
{
    uint32 const KEYSTONE_RAGING_SPELL = 8599;
    uint8 const KEYSTONE_RAGING_MIN_LEVEL = 6;
    uint32 const KEYSTONE_RAGING_UPDATE_INTERVAL = 1000;
    uint8 const KEYSTONE_SANGUINE_MIN_LEVEL = 11;
    uint32 const KEYSTONE_SANGUINE_VISUAL_KIT = 4409; // WorldEffect 7714 from Onyxia's Eruption (17731).
    uint32 const KEYSTONE_VOLCANIC_VISUAL_KIT = 7824; // Spell 40118 -> SpellVisual 9466.
    uint32 const KEYSTONE_STORMING_VISUAL_KIT = 388;  // Spell 53047 -> SpellVisual 246.
    uint32 const KEYSTONE_EXPLOSIVE_VISUAL_KIT = 608; // Spell 4050 -> SpellVisual 791.
    uint32 const KEYSTONE_SANGUINE_POOL_DURATION = 180000;
    uint32 const KEYSTONE_SANGUINE_MAX_POOLS = 50;
    uint32 const KEYSTONE_SANGUINE_TICK_INTERVAL = 1000;
    float const KEYSTONE_SANGUINE_POOL_RADIUS = 1.0f;
    uint32 const KEYSTONE_SANGUINE_PLAYER_DAMAGE_PERCENT = 2;
    uint32 const KEYSTONE_SANGUINE_CREATURE_HEAL_PERCENT = 5;
    float const KEYSTONE_RAGING_HEALTH_THRESHOLD = 30.0f;

    bool IsKeystoneRagingEnabled(uint8 keystoneLevel)
    {
        return keystoneLevel >= KEYSTONE_RAGING_MIN_LEVEL;
    }

    bool IsKeystoneSanguineEnabled(uint8 keystoneLevel)
    {
        return keystoneLevel >= KEYSTONE_SANGUINE_MIN_LEVEL;
    }

    bool IsKnownKeystoneWeeklyAffix(std::string const& name)
    {
        static char const* const names[] =
        {
            "BOLSTERING", "TYRANNICAL", "BURSTING", "FORTIFIED",
            "VOLCANIC", "BEGUILING", "AWAKENED", "STORMING",
            "PRIDEFUL", "INFERNAL", "ENCRYPTED", "SHROUDED",
            "THUNDERING", "EXPLOSIVE", "GRIEVOUS", "QUAKING",
            "INSPIRING", "NECROTIC", "TEEMING", "SKITTISH"
        };

        for (uint32 i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
            if (name == names[i])
                return true;

        return false;
    }

    void AppendKeystoneAffix(std::string& result, std::set<std::string>& used,
        std::string const& name)
    {
        if (name.empty() || used.find(name) != used.end())
            return;

        if (!result.empty())
            result += "|";
        result += name;
        used.insert(name);
    }

    void AppendConfiguredKeystoneAffixes(std::string& result,
        std::set<std::string>& used, char const* configKey, char const* defaultValue)
    {
        std::string configured = ConfigMgr::GetStringDefault(configKey, defaultValue);
        std::string token;

        for (size_t i = 0; i <= configured.size(); ++i)
        {
            char ch = i < configured.size() ? configured[i] : ',';
            if (ch == '|' || ch == ',' || ch == ';' || ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n')
            {
                if (!token.empty())
                {
                    std::transform(token.begin(), token.end(), token.begin(),
                        [](unsigned char value) { return char(std::toupper(value)); });

                    if (IsKnownKeystoneWeeklyAffix(token))
                    {
                        AppendKeystoneAffix(result, used, token);
                        return; // One weekly affix per configured tier slot.
                    }

                    KeystoneDebugLog("affix",
                        "Ignored unknown configured affix name='%s' setting=%s",
                        token.c_str(), configKey);
                    token.clear();
                }
            }
            else
                token += ch;
        }
    }

    std::string GetKeystoneAffixList(uint8 keystoneLevel)
    {
        std::string result;
        std::set<std::string> used;

        // Preserve the two existing Pars-WoW affixes and their original unlocks.
        if (IsKeystoneRagingEnabled(keystoneLevel))
            AppendKeystoneAffix(result, used, "RAGING");
        if (IsKeystoneSanguineEnabled(keystoneLevel))
            AppendKeystoneAffix(result, used, "SANGUINE");

        // Weekly affixes unlock cumulatively at +5/+10/+15/+20.
        if (keystoneLevel >= 5)
            AppendConfiguredKeystoneAffixes(result, used, "Keystone.Affix.Level5", "FORTIFIED");
        if (keystoneLevel >= 10)
            AppendConfiguredKeystoneAffixes(result, used, "Keystone.Affix.Level10", "BOLSTERING");
        if (keystoneLevel >= 15)
            AppendConfiguredKeystoneAffixes(result, used, "Keystone.Affix.Level15", "VOLCANIC");
        if (keystoneLevel >= 20)
            AppendConfiguredKeystoneAffixes(result, used, "Keystone.Affix.Level20", "PRIDEFUL");

        return result.empty() ? "NONE" : result;
    }

    bool IsKeystoneRagingEligible(Creature* creature, KeystoneDungeonObjectives const& objectives)
    {
        if (!creature || !creature->isAlive() || !creature->GetDBTableGUIDLow() ||
            creature->isSummon() || creature->isTrigger() || creature->isTotem() ||
            creature->isPet() || creature->GetCreatureType() == CREATURE_TYPE_CRITTER ||
            creature->isSpiritService() || creature->isGuard())
            return false;

        // Entry 39842 is the invisible Lava Spout trigger in Blackrock Caverns,
        // not a killable enemy. Never treat it as force or affix eligible.
        if (creature->GetMapId() == KEYSTONE_MAP_BLACKROCK_CAVERNS &&
            creature->GetEntry() == 39842)
            return false;

        std::map<uint32, KeystoneCreatureForceData>::const_iterator itr =
            objectives.CreatureForces.find(creature->GetEntry());
        return itr != objectives.CreatureForces.end() && !itr->second.IsBoss;
    }

    struct KeystoneRagingCreatureCheck
    {
        KeystoneRagingCreatureCheck(WorldObject const* searcher, KeystoneDungeonObjectives const& objectives)
            : _searcher(searcher), _objectives(objectives) { }

        bool operator()(Creature* creature) const
        {
            return _searcher && creature &&
                _searcher->IsWithinDistInMap(creature, 100.0f) &&
                IsKeystoneRagingEligible(creature, _objectives);
        }

    private:
        WorldObject const* _searcher;
        KeystoneDungeonObjectives const& _objectives;
    };

    struct KeystoneSanguineCreatureCheck
    {
        KeystoneSanguineCreatureCheck(WorldObject const* searcher, KeystoneDungeonObjectives const& objectives)
            : _searcher(searcher), _objectives(objectives) { }

        bool operator()(Creature* creature) const
        {
            if (!_searcher || !creature || !creature->isAlive() ||
                !creature->GetDBTableGUIDLow() || !creature->IsHostileToPlayers() ||
                creature->isSummon() || creature->isTrigger() || creature->isTotem() ||
                creature->isPet() || creature->GetCreatureType() == CREATURE_TYPE_CRITTER ||
                creature->isSpiritService() || creature->isGuard() ||
                !_searcher->IsWithinDistInMap(creature, KEYSTONE_SANGUINE_POOL_RADIUS))
                return false;

            // Sanguine heals dungeon trash, never bosses or temporary encounter
            // helpers. This deliberately includes hostile dungeon NPCs that
            // are not part of the Enemy Forces percentage table.
            for (std::map<uint8, uint32>::const_iterator itr = _objectives.BossEntries.begin();
                itr != _objectives.BossEntries.end(); ++itr)
                if (itr->second == creature->GetEntry())
                    return false;

            return true;
        }

    private:
        WorldObject const* _searcher;
        KeystoneDungeonObjectives const& _objectives;
    };

    struct KeystoneCompletionCreatureCheck
    {
        explicit KeystoneCompletionCreatureCheck(Unit const* target) : _target(target) { }

        bool operator()(Creature* creature) const
        {
            return _target && creature && creature->isAlive() &&
                !creature->isPet() && !creature->isTotem() && !creature->isTrigger() &&
                creature->GetCreatureType() != CREATURE_TYPE_CRITTER &&
                !creature->isSpiritService() && !creature->isGuard() &&
                creature->IsHostileTo(_target) &&
                _target->IsWithinDistInMap(creature, 1000.0f);
        }

    private:
        Unit const* _target;
    };

    void EndKeystoneCombatAndNeutralize(InstanceScript* instance,
        KeystoneRunRoster const& roster)
    {
        if (!instance || !instance->instance)
            return;

        std::set<uint64> processedCreatures;
        Map::PlayerList const& players = instance->instance->GetPlayers();
        for (Map::PlayerList::const_iterator playerItr = players.begin();
            playerItr != players.end(); ++playerItr)
        {
            Player* player = playerItr->getSource();
            if (!player || !roster.CanEnter(player->GetGUIDLow()))
                continue;

            // Clear player and controlled-pet combat first.
            player->CombatStopWithPets(true);

            // Include hostile summoned adds as well as database-spawned NPCs.
            // Some dungeon adds are invisible/temporary summons and were
            // previously skipped by the DB-GUID and objective-entry filters.
            std::list<Creature*> creatures;
            KeystoneCompletionCreatureCheck check(player);
            Trinity::CreatureListSearcher<KeystoneCompletionCreatureCheck> searcher(player, creatures, check);
            instance->instance->VisitAll(player->GetPositionX(), player->GetPositionY(), 1000.0f, searcher);

            for (std::list<Creature*>::const_iterator creatureItr = creatures.begin();
                creatureItr != creatures.end(); ++creatureItr)
            {
                Creature* creature = *creatureItr;
                if (!creature || !processedCreatures.insert(creature->GetGUID()).second)
                    continue;

                // Evade clears combat/threat and sends normal dungeon NPCs
                // back to their home position using their normal movement AI.
                if (creature->AI())
                    creature->AI()->EnterEvadeMode();
                else
                {
                    creature->CombatStop(true);
                    creature->DeleteThreatList();
                }

                // Keep surviving enemies neutral after the evade reset so
                // they remain yellow and cannot reacquire the party.
                creature->SetUInt32Value(UNIT_FIELD_FACTIONTEMPLATE, 35);
            }
        }
    }


    // Persist a Keystone reward when it cannot be applied to the owner's item
    // immediately (offline owner, full bags, or an existing active reservation).
    // The steward exposes this row through its pending-reward claim action.
    void QueuePendingKeystoneReward(uint32 characterGuid, uint16 mapId,
        uint8 level, bool depleted)
    {
        if (!characterGuid || !mapId || !level)
            return;

        CharacterDatabase.DirectPExecute(
            "INSERT INTO keystone_pending_rewards "
            "(character_guid, map_id, keystone_level, is_depleted) "
            "VALUES (%u, %u, %u, %u) "
            "ON DUPLICATE KEY UPDATE map_id = VALUES(map_id), "
            "keystone_level = VALUES(keystone_level), "
            "is_depleted = VALUES(is_depleted)",
            characterGuid, uint32(mapId), uint32(level), depleted ? 1 : 0);
    }

    // Only the player who activated this run may have their Keystone changed.
    // Keep that player's physical item GUID when possible; recreate a deleted
    // key and repair only the owner's character_keystone row.
    void UpdateOwnerKeystone(Player* player, uint32 keyOwnerGuid,
        uint16 mapId, uint8 level, bool depleted)
    {
        if (!player || !keyOwnerGuid || player->GetGUIDLow() != keyOwnerGuid)
            return;

        uint32 const entry = KeystoneGetItemEntry(mapId, level);
        if (!entry)
            return;

        uint32 oldItemGuid = 0;
        QueryResult stored = CharacterDatabase.PQuery(
            "SELECT item_guid, active_run_id FROM character_keystone WHERE guid = %u",
            player->GetGUIDLow());
        if (stored)
        {
            Field* fields = stored->Fetch();
            oldItemGuid = fields[0].GetUInt32();
            if (!fields[1].IsNull())
            {
                QueuePendingKeystoneReward(player->GetGUIDLow(), mapId, level, depleted);
                player->GetSession()->SendNotification(
                    "Your new Keystone reward is saved and can be claimed from the Keystone Steward after your other run ends.");
                return;
            }
        }

        Item* keyItem = oldItemGuid
            ? player->GetItemByGuid(MAKE_NEW_GUID(oldItemGuid, 0, HIGHGUID_ITEM))
            : NULL;

        if (!keyItem)
        {
            for (uint32 candidate = KEYSTONE_FIRST_CATALOG_ITEM_ENTRY;
                candidate < KEYSTONE_FIRST_CATALOG_ITEM_ENTRY + KEYSTONE_CATALOG_ITEM_COUNT && !keyItem; ++candidate)
                if (player->GetItemCount(candidate, true))
                    keyItem = player->GetItemByEntry(candidate);

            if (!keyItem && player->GetItemCount(KEYSTONE_LEGACY_ITEM_ENTRY, true))
                keyItem = player->GetItemByEntry(KEYSTONE_LEGACY_ITEM_ENTRY);
        }

        if (!keyItem)
        {
            if (!player->AddItem(entry, 1))
            {
                QueuePendingKeystoneReward(player->GetGUIDLow(), mapId, level, depleted);
                player->GetSession()->SendNotification(
                    "Your Keystone reward is saved. Free a bag slot and claim it from the Keystone Steward.");
                return;
            }
            keyItem = player->GetItemByEntry(entry);
        }

        if (!keyItem || keyItem->GetOwnerGUID() != player->GetGUID())
        {
            QueuePendingKeystoneReward(player->GetGUIDLow(), mapId, level, depleted);
            return;
        }

        keyItem->SetEntry(entry);
        keyItem->SetState(ITEM_CHANGED, player);
        player->SaveToDB();

        if (stored)
            CharacterDatabase.DirectPExecute(
                "UPDATE character_keystone SET item_guid = %u, map_id = %u, "
                "keystone_level = %u, is_depleted = %u "
                "WHERE guid = %u AND active_run_id IS NULL",
                keyItem->GetGUIDLow(), uint32(mapId), uint32(level),
                depleted ? 1 : 0, player->GetGUIDLow());
        else
            CharacterDatabase.DirectPExecute(
                "INSERT INTO character_keystone "
                "(guid, item_guid, map_id, keystone_level, is_depleted, active_run_id) "
                "VALUES (%u, %u, %u, %u, %u, NULL)",
                player->GetGUIDLow(), keyItem->GetGUIDLow(), uint32(mapId),
                uint32(level), depleted ? 1 : 0);

        QueryResult verify = CharacterDatabase.PQuery(
            "SELECT item_guid FROM character_keystone "
            "WHERE guid = %u AND item_guid = %u AND map_id = %u "
            "AND keystone_level = %u AND is_depleted = %u AND active_run_id IS NULL",
            player->GetGUIDLow(), keyItem->GetGUIDLow(), uint32(mapId),
            uint32(level), depleted ? 1 : 0);

        if (verify)
        {
            CharacterDatabase.DirectPExecute(
                "DELETE FROM keystone_pending_rewards WHERE character_guid = %u",
                player->GetGUIDLow());
            player->GetSession()->SendNotification(
                "Your new Keystone: %s +%u (Pars-WoW)%s.",
                KeystoneGetDungeonName(mapId),
                uint32(level), depleted ? " (Depleted)" : "");
        }
        else
            QueuePendingKeystoneReward(player->GetGUIDLow(), mapId, level, depleted);
    }
}


KeystoneRunController::KeystoneRunController(InstanceScript* instance)
    : _runId(0),
      _checkpointTimer(0),
      _keystoneLevel(0),
      _scalingMultiplier(1.0f),
      _keyOwnerGuid(0),
      _keyItemGuid(0),
      _rewardLootId(0),
      _rewardChestSpawned(false),
      _rewardChestGuid(0),
      _rewardAutoLootProcessed(false),
      _started(false),
      _depleted(false),
      _instance(instance),
      _completionRetryTimer(0),
      _completionAttemptPending(false),
      _ragingAffixTimer(0),
      _sanguineAffixTimer(0),
      _burstingTimer(0),
      _burstingStacks(0),
      _volcanicTimer(10000),
      _quakingTimer(20000),
      _quakingWarningTimer(0),
      _quakingPending(false),
      _grievousTimer(1000),
      _inspiringTimer(1000),
      _stormingTimer(15000),
      _explosiveTimer(20000),
      _thunderingTimer(20000),
      _thunderingWarningTimer(0),
      _thunderingPending(false),
      _pridefulMilestone(0)
{
}

float KeystoneRunController::GetScalingMultiplier() const
{
    return IsScalingActive() ? _scalingMultiplier : 1.0f;
}

void KeystoneRunController::TrackScaledCreature(Creature* creature)
{
    if (IsScalingActive() && creature)
        _scaledCreatures.insert(creature->GetGUID());
}

void KeystoneRunController::ApplyRagingAffix(Creature* creature)
{
    if (!creature || !IsKeystoneRagingEligible(creature, _objectives))
        return;

    // Keep the 4.3.4 Enrage aura for its visible buff and +30% melee speed,
    // but neutralize its DBC physical-only damage component. Keystone Raging
    // applies a controlled x2 bonus to all outgoing damage types centrally.
    if (!creature->HasAura(KEYSTONE_RAGING_SPELL) &&
        !creature->AddAura(KEYSTONE_RAGING_SPELL, creature))
        return;

    if (AuraEffect* physicalDamage = creature->GetAuraEffect(KEYSTONE_RAGING_SPELL, EFFECT_0))
        physicalDamage->ChangeAmount(0);

    if (_ragingAffectedCreatures.insert(creature->GetGUID()).second)
        KeystoneDebugLog("affix", "Raging activated entry=%u guid=%llu healthPct=%.2f damageMultiplier=2.0 meleeHaste=30%%",
            creature->GetEntry(), (unsigned long long)creature->GetGUID(), creature->GetHealthPct());
}

bool KeystoneRunController::IsRagingAffixCreature(Creature const* creature) const
{
    return creature && creature->HasAura(KEYSTONE_RAGING_SPELL) &&
        _ragingAffectedCreatures.find(creature->GetGUID()) != _ragingAffectedCreatures.end();
}

bool KeystoneRunController::HasAffix(char const* name) const
{
    if (!name || !*name)
        return false;

    std::string const& affixes = _activeAffixList;
    std::string const token = std::string("|") + name + "|";
    std::string const padded = std::string("|") + affixes + "|";
    return padded.find(token) != std::string::npos;
}

void KeystoneRunController::ApplyNecroticAffix(Unit* attacker, Unit* victim, uint32 damage)
{
    if (!IsActive() || !HasAffix("NECROTIC") || !damage || !attacker || !victim ||
        victim->GetTypeId() != TYPEID_PLAYER || !attacker->ToCreature() ||
        !attacker->IsHostileTo(victim) ||
        attacker->ToCreature()->GetCharmerOrOwnerPlayerOrPlayerItself())
        return;

    Player* player = victim->ToPlayer();
    if (!player || !_roster.CanEnter(player->GetGUIDLow()))
        return;

    // Cataclysm's Necrotic Poison aura is a healing-reduction debuff. Reapply
    // on each eligible enemy hit so its duration is maintained during combat.
    player->AddAura(28776, attacker);
    _affixAffectedPlayers.insert(player->GetGUIDLow());
}

float KeystoneRunController::GetCreatureScalingMultiplier(Creature const* creature) const
{
    float multiplier = GetScalingMultiplier();
    if (!creature || !IsScalingActive())
        return multiplier;

    bool isBoss = false;
    for (std::map<uint8, uint32>::const_iterator itr = _objectives.BossEntries.begin();
        itr != _objectives.BossEntries.end(); ++itr)
        if (itr->second == creature->GetEntry())
        {
            isBoss = true;
            break;
        }

    if (isBoss && HasAffix("TYRANNICAL"))
        multiplier *= 1.30f;
    if (isBoss && HasAffix("AWAKENED"))
        multiplier *= 1.15f;

    bool const isTeemingSummon =
        _teemingSummons.find(creature->GetGUID()) != _teemingSummons.end();
    if (!isBoss && HasAffix("FORTIFIED") &&
        (isTeemingSummon || IsKeystoneRagingEligible(const_cast<Creature*>(creature), _objectives)))
        multiplier *= 1.20f;

    std::map<uint64, uint8>::const_iterator bolstering = _bolsteringStacks.find(creature->GetGUID());
    if (bolstering != _bolsteringStacks.end())
        multiplier *= 1.0f + (0.20f * bolstering->second);

    return multiplier;
}

void KeystoneRunController::TryApplyRagingAffix(Creature* creature, uint32 incomingDamage)
{
    if (!IsActive() || !incomingDamage ||
        (_state.GetStatus() != KEYSTONE_RUN_RUNNING && _state.GetStatus() != KEYSTONE_RUN_OVERTIME) ||
        !IsKeystoneRagingEnabled(_keystoneLevel) ||
        !sSpellMgr->GetSpellInfo(KEYSTONE_RAGING_SPELL) ||
        !IsKeystoneRagingEligible(creature, _objectives) ||
        incomingDamage >= creature->GetHealth() ||
        !creature->GetMaxHealth() ||
        uint64(creature->GetHealth() - incomingDamage) * 100 >
            uint64(creature->GetMaxHealth()) * 30)
        return;

    ApplyRagingAffix(creature);
}

bool KeystoneRunController::Start(uint16 mapId, uint32 instanceId, uint8 difficulty,
    uint8 difficultyMask, uint8 keystoneLevel, uint32 keyOwnerGuid, uint32 keyItemGuid,
    KeystoneRunRoster const& roster)
{
    KeystoneDebugLog("controller", "Start requested map=%u instance=%u difficulty=%u mask=%u level=%u owner=%u item=%u members=%u frozen=%u", mapId, instanceId, difficulty, difficultyMask, keystoneLevel, keyOwnerGuid, keyItemGuid, uint32(roster.GetMemberCount()), roster.IsFrozen() ? 1 : 0);

    if (_started || _state.GetStatus() != KEYSTONE_RUN_IDLE ||
        !KeystoneIsSupportedDungeon(mapId) ||
        !roster.IsFrozen() || roster.GetMemberCount() != KeystoneRunRoster::MAX_MEMBERS)
        {

        KeystoneDebugLog("controller", "Start rejected at line %d", __LINE__);
        return false;
        }

    if (!KeystoneRunRepository::LoadDungeonConfig(mapId, _config))
    {
        KeystoneDebugLog("controller", "Start rejected: LoadDungeonConfig failed map=%u", mapId);
        return false;
    }

    if (!_config.Enabled)
    {
        KeystoneDebugLog("controller", "Start rejected: dungeon disabled map=%u", mapId);
        return false;
    }

    uint8 const effectiveMaxKeystoneLevel =
        _config.MaxKeystoneLevel < KEYSTONE_LEVEL_MAX
            ? _config.MaxKeystoneLevel : KEYSTONE_LEVEL_MAX;
    if (keystoneLevel < _config.MinKeystoneLevel ||
        keystoneLevel > effectiveMaxKeystoneLevel)
    {
        KeystoneDebugLog("controller", "Start rejected: level out of range keyLevel=%u min=%u max=%u configuredMax=%u map=%u",
            keystoneLevel, _config.MinKeystoneLevel, effectiveMaxKeystoneLevel,
            _config.MaxKeystoneLevel, mapId);
        return false;
    }

    KeystoneItemRecord keyRecord;
    if (!KeystoneRunRepository::LoadKeystoneForItem(keyOwnerGuid, keyItemGuid, keyRecord) ||
        keyRecord.MapId != mapId || keyRecord.Level != keystoneLevel ||
        keyRecord.IsDepleted || keyRecord.ActiveRunId)
        {

        KeystoneDebugLog("controller", "Start rejected at line %d", __LINE__);
        return false;
        }

    if (!KeystoneRunRepository::LoadDungeonObjectives(mapId, difficultyMask, _objectives))
        {

        KeystoneDebugLog("controller", "Start rejected at line %d", __LINE__);
        return false;
        }

    if (!_instance || _instance->IsKeystoneEncounterInProgress())
        {

        KeystoneDebugLog("controller", "Start rejected at line %d", __LINE__);
        return false;
        }

    for (std::map<uint8, uint32>::const_iterator itr = _objectives.BossEntries.begin();
        itr != _objectives.BossEntries.end(); ++itr)
        if (_instance->IsKeystoneBossCompleted(itr->first))
        {

            KeystoneDebugLog("controller", "Start rejected at line %d", __LINE__);
        return false;
        }

    uint8 const bossCount = uint8(_objectives.BossEntries.size());
    _progress = KeystoneRunProgress(bossCount, _config.RequiredForces);
    if (!_progress.IsValid())
        {

        KeystoneDebugLog("controller", "Start rejected at line %d", __LINE__);
        return false;
        }

    uint32 const timeLimitMs = uint32(_config.TimeLimitSeconds) * 1000;

    uint64 createdRunId = 0;
    if (!KeystoneRunRepository::CreateRun(mapId, instanceId, difficulty,
        keystoneLevel, timeLimitMs, _config.RequiredForces,
        keyOwnerGuid, keyItemGuid, roster, createdRunId))
        {

        KeystoneDebugLog("controller", "Start rejected at line %d", __LINE__);
        return false;
        }

    if (!_state.StartCountdown(10000, timeLimitMs))
    {
        KeystoneRunRepository::TerminalizeRun(createdRunId, KEYSTONE_RUN_INTERRUPTED, false, 0);
        KeystoneDebugLog("controller", "Start rejected at line %d", __LINE__);
        return false;
    }

    _roster = roster;
    _runId = createdRunId;
    _keystoneLevel = keystoneLevel;
    _activeAffixList = GetKeystoneAffixList(keystoneLevel);
    KeystoneDebugLog("affix", "Run affix selection map=%u level=%u tier=%u active=%s",
        mapId, uint32(keystoneLevel), uint32(KeystoneGetAffixTier(keystoneLevel)),
        _activeAffixList.c_str());
    _volcanicTimer = HasAffix("INFERNAL") ? 15000 : 10000;
    _scalingMultiplier = KeystoneCalculateScalingMultiplier(
        _config.HealthDamageMultiplierPerLevel, _keystoneLevel);
    _keyOwnerGuid = keyOwnerGuid;
    _keyItemGuid = keyItemGuid;
    // Lock reward tier to the key level at activation (not the upgraded result).
    _rewardLootId = KeystoneGetRewardLootTemplateId(mapId, keystoneLevel);
    _checkpointTimer = 0;
    _completionRetryTimer = 0;
    _completionAttemptPending = false;
    _started = true;

    // Keep temporary binds in memory while the challenge is running so the
    // original group can route back into the same instance after a disconnect.
    // Their database rows are removed, so they cannot become persistent
    // Heroic lockouts. Existing permanent binds are never modified.
    if (_instance && _instance->instance)
    {
        Difficulty const bindDifficulty = Difficulty(difficulty);

        for (uint8 memberIndex = 0; memberIndex < roster.GetMemberCount(); ++memberIndex)
        {
            uint32 memberGuid = 0;
            if (!_roster.GetMemberGuid(memberIndex, memberGuid))
                continue;

            Player* member = ObjectAccessor::FindPlayer(
                MAKE_NEW_GUID(memberGuid, 0, HIGHGUID_PLAYER));
            if (!member)
                continue;

            // This entry is now a repeatable Keystone challenge, not a
            // normal dungeon lockout/instance-limit consumption.
            member->RemoveInstanceEnterTime(instanceId);

            InstancePlayerBind* playerBind =
                member->GetBoundInstance(mapId, bindDifficulty);
            if (playerBind && !playerBind->perm &&
                playerBind->save && playerBind->save->GetInstanceId() == instanceId)
                KeystoneDebugLog("lockout",
                    "Keeping ephemeral player route player=%u map=%u instance=%u",
                    memberGuid, mapId, instanceId);

            Group* memberGroup = member->GetGroup();
            if (memberGroup)
            {
                InstanceGroupBind* groupBind =
                    memberGroup->GetBoundInstance(_instance->instance);
                if (groupBind && !groupBind->perm &&
                    groupBind->save && groupBind->save->GetInstanceId() == instanceId)
                    KeystoneDebugLog("lockout",
                        "Keeping ephemeral group route leader=%u map=%u instance=%u",
                        GUID_LOPART(memberGroup->GetLeaderGUID()), mapId, instanceId);
            }
        }

        // Remove only the database representation of temporary binds. The
        // live Player/Group binds stay in memory until the run becomes terminal.
        CharacterDatabase.DirectPExecute(
            "DELETE FROM character_instance WHERE instance = %u AND permanent = 0",
            instanceId);
        CharacterDatabase.DirectPExecute(
            "DELETE FROM group_instance WHERE instance = %u AND permanent = 0",
            instanceId);

        // Delete the instance save row unless a permanent bind that existed
        // before activation still references it.
        CharacterDatabase.DirectPExecute(
            "DELETE FROM instance WHERE id = %u "
            "AND NOT EXISTS (SELECT 1 FROM character_instance WHERE instance = %u) "
            "AND NOT EXISTS (SELECT 1 FROM group_instance WHERE instance = %u)",
            instanceId, instanceId, instanceId);

        KeystoneDebugLog("lockout",
            "Keystone transient persistence cleared; in-memory routing retained map=%u instance=%u",
            mapId, instanceId);
    }

    if (_instance && _instance->instance)
    {
        _instance->DoSendKeystoneMessage("[Keystone] %s +%u has started!",
            _instance->instance->GetMapName(), _keystoneLevel);
        _instance->DoSendKeystoneMessage("[Keystone] START %s %u %u",
            _instance->instance->GetMapName(), _keystoneLevel, _config.TimeLimitSeconds);
        _instance->DoSendKeystoneMessage("[Keystone] AFFIX_TIER %u", KeystoneGetAffixTier(_keystoneLevel));
        _instance->DoSendKeystoneMessage("[Keystone] AFFIXES %s",
            _activeAffixList.c_str());
        SendProgress();
    }
    KeystoneDebugLog("controller", "Start succeeded runId=%llu map=%u instance=%u level=%u", (unsigned long long)_runId, mapId, instanceId, keystoneLevel);
    return true;
}

void KeystoneRunController::ReleaseTemporaryInstanceBinds()
{
    if (!_instance || !_instance->instance)
        return;

    uint16 const mapId = uint16(_instance->instance->GetId());
    uint32 const instanceId = _instance->instance->GetInstanceId();
    Difficulty const bindDifficulty = Difficulty(_instance->instance->GetSpawnMode());
    Group* releasedGroup = NULL;

    for (uint8 memberIndex = 0; memberIndex < _roster.GetMemberCount(); ++memberIndex)
    {
        uint32 memberGuid = 0;
        if (!_roster.GetMemberGuid(memberIndex, memberGuid))
            continue;

        Player* member = ObjectAccessor::FindPlayer(
            MAKE_NEW_GUID(memberGuid, 0, HIGHGUID_PLAYER));
        if (!member)
            continue;

        InstancePlayerBind* playerBind =
            member->GetBoundInstance(mapId, bindDifficulty);
        if (playerBind && !playerBind->perm && playerBind->save &&
            playerBind->save->GetInstanceId() == instanceId)
        {
            KeystoneDebugLog("lockout",
                "Releasing ephemeral player route player=%u map=%u instance=%u",
                memberGuid, mapId, instanceId);
            member->UnbindInstance(mapId, bindDifficulty, false);
        }

        Group* memberGroup = member->GetGroup();
        if (memberGroup && memberGroup != releasedGroup)
        {
            InstanceGroupBind* groupBind =
                memberGroup->GetBoundInstance(_instance->instance);
            if (groupBind && !groupBind->perm && groupBind->save &&
                groupBind->save->GetInstanceId() == instanceId)
            {
                KeystoneDebugLog("lockout",
                    "Releasing ephemeral group route leader=%u map=%u instance=%u",
                    GUID_LOPART(memberGroup->GetLeaderGUID()), mapId, instanceId);
                memberGroup->UnbindInstance(mapId, uint8(bindDifficulty), false);
            }
            releasedGroup = memberGroup;
        }
    }

    // Also remove temporary rows for roster members who are currently offline.
    // Permanent binds and their instance records are intentionally preserved.
    CharacterDatabase.DirectPExecute(
        "DELETE FROM character_instance WHERE instance = %u AND permanent = 0",
        instanceId);
    CharacterDatabase.DirectPExecute(
        "DELETE FROM group_instance WHERE instance = %u AND permanent = 0",
        instanceId);
    CharacterDatabase.DirectPExecute(
        "DELETE FROM instance WHERE id = %u "
        "AND NOT EXISTS (SELECT 1 FROM character_instance WHERE instance = %u) "
        "AND NOT EXISTS (SELECT 1 FROM group_instance WHERE instance = %u)",
        instanceId, instanceId, instanceId);

    KeystoneDebugLog("lockout",
        "Released temporary Keystone binds and instance save map=%u instance=%u",
        mapId, instanceId);
}

bool KeystoneRunController::Update(uint32 diff)
{
    if (!IsActive() || !diff)
        return false;

    // Count original roster members who are still physically inside this
    // exact instance. Do not use IsAlive() or GetGroup() here: dead players
    // remain part of the run, and some core paths temporarily clear/rebuild
    // group state while players are dead or releasing their spirit.
    // Only an actual departure from this instance or a disconnect reduces
    // the presence count.
    uint8 const memberCount = _roster.GetMemberCount();
    uint8 presentMembers = 0;

    if (!_instance || !_instance->instance)
        return Interrupt(true);

    for (uint8 memberIndex = 0; memberIndex < memberCount && memberIndex < 5; ++memberIndex)
    {
        uint32 memberGuid = 0;
        if (!_roster.GetMemberGuid(memberIndex, memberGuid))
            continue;

        Player* member = ObjectAccessor::FindPlayer(
            MAKE_NEW_GUID(memberGuid, 0, HIGHGUID_PLAYER));

        if (member && member->GetMap() == _instance->instance)
            ++presentMembers;
    }

    uint8 const missingMembers = memberCount > presentMembers ?
        memberCount - presentMembers : 0;

    KeystoneDebugLog("controller",
        "Roster presence run=%llu total=%u presentInInstance=%u missingOrDisconnected=%u",
        (unsigned long long)_runId, memberCount, presentMembers, missingMembers);

    // Keep the existing tolerance: losing three or more original players
    // interrupts/depletes the run. Death alone never counts as leaving.
    if (missingMembers >= 3)
    {
        KeystoneDebugLog("controller",
            "Run depleted: %u of %u original members are outside the instance or disconnected",
            missingMembers, memberCount);
        return Interrupt(true);
    }

    KeystoneRunStatus const previousStatus = _state.GetStatus();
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

    if (_state.GetStatus() == KEYSTONE_RUN_RUNNING || _state.GetStatus() == KEYSTONE_RUN_OVERTIME)
    {
        UpdateRagingAffix(diff);
        UpdateSanguineAffix(diff);
        UpdateBurstingAffix(diff);
        UpdateVolcanicAffix(diff);
        UpdateQuakingAffix(diff);
        UpdateGrievousAffix(diff);
        UpdateInspiringAffix(diff);
        UpdateStormingAffix(diff);
        UpdateExplosiveAffix(diff);
        UpdateThunderingAffix(diff);
        UpdatePridefulAffix();
    }

    if (_instance && stateChanged)
    {
        if (previousStatus == KEYSTONE_RUN_COUNTDOWN && _state.GetStatus() == KEYSTONE_RUN_RUNNING)
            _instance->DoSendKeystoneMessage("[Keystone] STATE RUNNING");
        else if (_state.GetStatus() == KEYSTONE_RUN_OVERTIME)
            _instance->DoSendKeystoneMessage("[Keystone] STATE OVERTIME");
    }


    bool completionRetryDue = false;
    if (_progress.IsComplete())
    {
        // Objective callbacks can occur during Map::Update. Defer the first
        // completion decision until this controller tick has advanced the
        // timer, so a kill on the timer boundary cannot be rewarded in-time
        // using the previous tick's elapsed value.
        if (_completionAttemptPending)
        {
            _completionAttemptPending = false;
            _completionRetryTimer = 0;
            completionRetryDue = true;
        }
        else if (diff >= 5000 - _completionRetryTimer)
        {
            _completionRetryTimer = 0;
            completionRetryDue = true;
        }
        else
            _completionRetryTimer += diff;
    }
    else
    {
        _completionRetryTimer = 0;
        _completionAttemptPending = false;
    }

    return (completionRetryDue && TryComplete()) || stateChanged;
}

bool KeystoneRunController::OnCreatureKill(Creature* creature, Player* creditedPlayer)
{
    if (!IsActive())
        return false;

    KeystoneDebugLog("controller", "OnCreatureKill entry=%u guid=%llu spawnGuid=%u creditedPlayer=%u status=%u rewardCandidate=1",
        creature ? creature->GetEntry() : 0,
        (unsigned long long)(creature ? creature->GetGUID() : 0),
        creature ? creature->GetDBTableGUIDLow() : 0,
        creditedPlayer ? creditedPlayer->GetGUIDLow() : 0,
        uint32(_state.GetStatus()));

    if (!creature)
    {
        KeystoneDebugLog("forces", "Rejected kill: null creature");
        return false;
    }

    if (!creditedPlayer)
    {
        KeystoneDebugLog("forces", "Rejected kill entry=%u guid=%llu reason=no_credited_player",
            creature->GetEntry(), (unsigned long long)creature->GetGUID());
        return false;
    }

    // 39842 is an invisible Lava Spout trigger in Blackrock Caverns, not an
    // enemy. Explicitly reject it even if a stale database force row exists.
    if (_instance && _instance->instance &&
        _instance->instance->GetId() == KEYSTONE_MAP_BLACKROCK_CAVERNS &&
        creature->GetEntry() == 39842)
    {
        KeystoneDebugLog("forces", "Rejected kill entry=39842 reason=blackrock_lava_spout_trigger");
        return false;
    }

    if (_state.GetStatus() != KEYSTONE_RUN_RUNNING && _state.GetStatus() != KEYSTONE_RUN_OVERTIME)
    {
        KeystoneDebugLog("forces", "Rejected kill entry=%u guid=%llu reason=run_not_counting status=%u",
            creature->GetEntry(), (unsigned long long)creature->GetGUID(), uint32(_state.GetStatus()));
        return false;
    }

    if (!_roster.CanEnter(creditedPlayer->GetGUIDLow()))
    {
        KeystoneDebugLog("forces", "Rejected kill entry=%u guid=%llu reason=player_not_in_roster player=%u",
            creature->GetEntry(), (unsigned long long)creature->GetGUID(), creditedPlayer->GetGUIDLow());
        return false;
    }

    // Boss identity is authoritative for boss credit. Handle configured
    // bosses before the database-spawn/temporary-summon filters used by trash
    // forces: some legacy encounters (notably Hex Lord Malacrass) do not use
    // BossAI::_JustDied(), and their completion is reported through SetData.
    // MarkBossComplete is bitmask-idempotent, so SetBossState and this death
    // fallback can never credit the same encounter twice.
    for (std::map<uint8, uint32>::const_iterator bossItr = _objectives.BossEntries.begin();
        bossItr != _objectives.BossEntries.end(); ++bossItr)
    {
        if (bossItr->second != creature->GetEntry())
            continue;

        uint8 bossSlot = 0;
        for (std::map<uint8, uint32>::const_iterator itr = _objectives.BossEntries.begin();
            itr != bossItr; ++itr)
            ++bossSlot;

        if (!_progress.MarkBossComplete(bossSlot))
        {
            KeystoneDebugLog("boss", "Boss duplicate suppressed entry=%u encounter=%u slot=%u",
                creature->GetEntry(), uint32(bossItr->first), uint32(bossSlot));
            return false;
        }

        _completionAttemptPending = _progress.IsComplete();
        _completionRetryTimer = 0;
        KeystoneDebugLog("boss", "Boss credited from creature death entry=%u encounter=%u slot=%u progress=%u/%u complete=%u",
            creature->GetEntry(), uint32(bossItr->first), uint32(bossSlot),
            uint32(_progress.GetCompletedBossCount()), uint32(_progress.GetBossCount()),
            _completionAttemptPending ? 1 : 0);
        SendProgress();
        Checkpoint();
        return true;
    }

    // Enemy Forces only count audited, database-spawned dungeon creatures.
    // Temporary summons, pets, totems, critters, guards and trigger helpers
    // are not valid force targets, even when their entry matches an approved
    // creature template. Each rejection is logged so a live run can identify
    // the exact missing source of Enemy Forces credit.
    if (!creature->GetDBTableGUIDLow())
    {
        KeystoneDebugLog("forces", "Rejected kill entry=%u guid=%llu reason=not_database_spawn",
            creature->GetEntry(), (unsigned long long)creature->GetGUID());
        return false;
    }

    if (creature->isSummon() || creature->isTrigger() || creature->isTotem() ||
        creature->isPet() || creature->GetCreatureType() == CREATURE_TYPE_CRITTER ||
        creature->isSpiritService() || creature->isGuard())
    {
        KeystoneDebugLog("forces", "Rejected kill entry=%u guid=%llu spawnGuid=%u reason=excluded_creature_type summon=%u trigger=%u totem=%u pet=%u creatureType=%u spiritService=%u guard=%u",
            creature->GetEntry(), (unsigned long long)creature->GetGUID(),
            creature->GetDBTableGUIDLow(), creature->isSummon() ? 1 : 0,
            creature->isTrigger() ? 1 : 0, creature->isTotem() ? 1 : 0,
            creature->isPet() ? 1 : 0, uint32(creature->GetCreatureType()),
            creature->isSpiritService() ? 1 : 0, creature->isGuard() ? 1 : 0);
        return false;
    }

    std::map<uint32, KeystoneCreatureForceData>::const_iterator itr =
        _objectives.CreatureForces.find(creature->GetEntry());
    if (itr == _objectives.CreatureForces.end())
    {
        KeystoneDebugLog("forces", "Rejected kill entry=%u guid=%llu spawnGuid=%u reason=entry_not_configured",
            creature->GetEntry(), (unsigned long long)creature->GetGUID(),
            creature->GetDBTableGUIDLow());
        return false;
    }

    if (!_creatureCredit.Credit(creature->GetGUID(), itr->second.Value, _progress))
    {
        KeystoneDebugLog("forces", "Rejected duplicate/invalid credit entry=%u guid=%llu spawnGuid=%u value=%u current=%u required=%u",
            creature->GetEntry(), (unsigned long long)creature->GetGUID(),
            creature->GetDBTableGUIDLow(), uint32(itr->second.Value),
            _progress.GetCurrentForces(), _progress.GetRequiredForces());
        return false;
    }

    if (IsKeystoneSanguineEnabled(_keystoneLevel))
        SpawnSanguinePool(creature, creditedPlayer);

    if (HasAffix("BURSTING"))
    {
        if (_burstingStacks < 10)
            ++_burstingStacks;
        _burstingTimer = 4000;
        KeystoneDebugLog("affix", "Bursting stack queued stacks=%u sourceEntry=%u",
            uint32(_burstingStacks), creature->GetEntry());
    }

    if (HasAffix("BOLSTERING"))
        ApplyBolsteringAffix(creature);

    if (HasAffix("SHROUDED") || HasAffix("ENCRYPTED"))
        ApplyShroudedAffix();

    if (HasAffix("TEEMING"))
        SpawnTeemingEnemy(creature, creditedPlayer);

    _completionAttemptPending = _progress.IsComplete();
    _completionRetryTimer = 0;
    KeystoneDebugLog("controller", "Creature credited entry=%u force=%u total=%u/%u complete=%u", creature->GetEntry(), uint32(itr->second.Value), _progress.GetCurrentForces(), _progress.GetRequiredForces(), _completionAttemptPending ? 1 : 0);
    SendProgress();
    Checkpoint();
    return true;
}

bool KeystoneRunController::OnBossStateChange(uint32 bossId, bool isDone)
{
    if (IsActive())
        KeystoneDebugLog("controller", "OnBossStateChange bossId=%u isDone=%u status=%u", bossId, isDone ? 1 : 0, uint32(_state.GetStatus()));

    if (!IsActive() || !isDone || bossId >= 32 ||
        (_state.GetStatus() != KEYSTONE_RUN_RUNNING && _state.GetStatus() != KEYSTONE_RUN_OVERTIME))
        return false;

    std::map<uint8, uint32>::const_iterator bossItr =
        _objectives.BossEntries.find(uint8(bossId));
    if (bossItr == _objectives.BossEntries.end())
        return false;

    // Translate the InstanceScript encounter ID to a compact progress slot.
    // This supports dungeons whose state enums contain reserved/non-boss IDs.
    uint8 bossSlot = 0;
    for (std::map<uint8, uint32>::const_iterator itr = _objectives.BossEntries.begin();
        itr != bossItr; ++itr)
        ++bossSlot;

    if (!_progress.MarkBossComplete(bossSlot))
        return false;

    _completionAttemptPending = _progress.IsComplete();
    _completionRetryTimer = 0;
    KeystoneDebugLog("controller", "Boss completed encounter=%u slot=%u progress=%u/%u complete=%u",
        bossId, uint32(bossSlot), uint32(_progress.GetCompletedBossCount()),
        uint32(_progress.GetBossCount()), _completionAttemptPending ? 1 : 0);
    SendProgress();
    Checkpoint();
    return true;
}



void KeystoneRunController::OnPlayerLeave(Player* player)
{
    if (!player || !_roster.IsMember(player->GetGUIDLow()))
        return;

    // A player leaving, disconnecting, or being removed from the instance
    // during a Keystone must not retain the LFG Dungeon Deserter aura.
    player->RemoveAurasDueToSpell(LFG_SPELL_DUNGEON_DESERTER);

    if (!_instance || !_instance->instance ||
        _state.GetStatus() != KEYSTONE_RUN_COMPLETED ||
        !_rewardChestSpawned || !_rewardChestGuid || _rewardAutoLootProcessed)
        return;

    // Run this only after the final original roster member has left the
    // instance. A single player leaving must never trigger group distribution.
    Map::PlayerList const& players = _instance->instance->GetPlayers();
    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
        if (Player* remaining = itr->getSource())
            if (_roster.IsMember(remaining->GetGUIDLow()))
                return;

    GameObject* chest = _instance->instance->GetGameObject(_rewardChestGuid);
    if (!chest)
    {
        KeystoneDebugLog("reward", "Auto-loot skipped: reward chest missing run=%llu guid=%llu",
            (unsigned long long)_runId, (unsigned long long)_rewardChestGuid);
        return;
    }

    _rewardAutoLootProcessed = true;
    uint32 mailedItems = 0;
    SQLTransaction trans = CharacterDatabase.BeginTransaction();

    for (uint32 slot = 0; slot < chest->loot.items.size(); ++slot)
    {
        LootItem& lootItem = chest->loot.items[slot];
        if (lootItem.is_looted || !lootItem.itemid || !lootItem.count)
            continue;

        // Simulate a 1-100 group roll for each remaining chest item.
        // Every original roster member participates, including offline players.
        uint32 winnerGuid = 0;
        uint32 winningRoll = 0;
        for (uint8 memberIndex = 0; memberIndex < KeystoneRunRoster::MAX_MEMBERS; ++memberIndex)
        {
            uint32 memberGuid = 0;
            if (!_roster.GetMemberGuid(memberIndex, memberGuid))
                continue;

            uint32 roll = urand(1, 100);
            if (!winnerGuid || roll > winningRoll)
            {
                winnerGuid = memberGuid;
                winningRoll = roll;
            }
        }

        if (!winnerGuid)
            continue;

        Player* rewardOwner = ObjectAccessor::FindPlayer(
            MAKE_NEW_GUID(winnerGuid, 0, HIGHGUID_PLAYER));
        Item* rewardItem = Item::CreateItem(lootItem.itemid, lootItem.count, rewardOwner);
        if (!rewardItem)
        {
            KeystoneDebugLog("reward", "Auto-loot item creation failed run=%llu item=%u slot=%u",
                (unsigned long long)_runId, lootItem.itemid, slot);
            continue;
        }

        // SetItemRandomProperties updates the online owner's item queue. For
        // offline winners, write the saved random-property fields directly.
        if (lootItem.randomPropertyId)
        {
            if (rewardOwner)
                rewardItem->SetItemRandomProperties(lootItem.randomPropertyId);
            else
                rewardItem->SetInt32Value(ITEM_FIELD_RANDOM_PROPERTIES_ID, lootItem.randomPropertyId);
        }
        if (lootItem.randomSuffix)
            rewardItem->SetUInt32Value(ITEM_FIELD_PROPERTY_SEED, lootItem.randomSuffix);

        rewardItem->SaveToDB(trans);

        char body[256];
        snprintf(body, sizeof(body),
            "Congratulations! You won the group roll (%u/100) for this item from your Pars-WoW Keystone +%u reward chest. The item is attached to this mail. Run ID: %llu.",
            winningRoll, uint32(_keystoneLevel), (unsigned long long)_runId);

        MailDraft draft("Pars-WoW Keystone Reward", body);
        draft.AddItem(rewardItem).SendMailTo(
            trans, MailReceiver(winnerGuid), MailSender(MAIL_CREATURE, 900002));
        lootItem.is_looted = true;
        ++mailedItems;

        KeystoneDebugLog("reward", "Auto-loot roll run=%llu slot=%u item=%u count=%u winner=%u roll=%u",
            (unsigned long long)_runId, slot, lootItem.itemid, uint32(lootItem.count),
            winnerGuid, winningRoll);
    }

    if (mailedItems)
        CharacterDatabase.CommitTransaction(trans);

    if (mailedItems)
    {
        chest->loot.unlootedCount = 0;
        chest->loot.gold = 0;
        KeystoneDebugLog("reward", "Auto-loot completed run=%llu mailedItems=%u",
            (unsigned long long)_runId, mailedItems);
    }
    else
        KeystoneDebugLog("reward", "Auto-loot found no remaining items run=%llu",
            (unsigned long long)_runId);
}

void KeystoneRunController::OnPlayerEnter(Player* player)
{
    if (!IsRosterLocked() || !player || !_roster.CanEnter(player->GetGUIDLow()) || !_instance || !_instance->instance)
        return;

    // Clear any stale LFG Deserter aura when an original member reconnects.
    player->RemoveAurasDueToSpell(LFG_SPELL_DUNGEON_DESERTER);

    // Re-entering an active Keystone must not consume a normal Heroic
    // dungeon-entry slot for any original roster member.
    player->RemoveInstanceEnterTime(_instance->instance->GetInstanceId());

    _instance->DoSendKeystoneMessage("[Keystone] START %s %u %u",
        _instance->instance->GetMapName(), _keystoneLevel, _config.TimeLimitSeconds);
    _instance->DoSendKeystoneMessage("[Keystone] AFFIX_TIER %u", KeystoneGetAffixTier(_keystoneLevel));
    _instance->DoSendKeystoneMessage("[Keystone] AFFIXES %s",
        _activeAffixList.c_str());

    char const* stateName = "COUNTDOWN";
    if (_state.GetStatus() == KEYSTONE_RUN_RUNNING)
        stateName = "RUNNING";
    else if (_state.GetStatus() == KEYSTONE_RUN_OVERTIME)
        stateName = "OVERTIME";
    else if (_state.GetStatus() == KEYSTONE_RUN_COMPLETED)
        stateName = "COMPLETED";
    _instance->DoSendKeystoneMessage("[Keystone] STATE %s", stateName);

    SendProgress();

    if (_state.GetStatus() == KEYSTONE_RUN_COMPLETED)
        _instance->DoSendKeystoneMessage("[Keystone] END %u %s",
            _keystoneLevel, _depleted ? "DEPLETED" : "COMPLETED");
}

bool KeystoneRunController::OnPlayerDeath(Player* deadPlayer)
{
    if (IsActive())
        KeystoneDebugLog("controller", "OnPlayerDeath player=%u status=%u", deadPlayer ? deadPlayer->GetGUIDLow() : 0, uint32(_state.GetStatus()));

    if (!IsActive() || !deadPlayer ||
        (_state.GetStatus() != KEYSTONE_RUN_RUNNING && _state.GetStatus() != KEYSTONE_RUN_OVERTIME) ||
        !_roster.CanEnter(deadPlayer->GetGUIDLow()) || !_progress.AddDeath())
        return false;

    SendProgress();
    Checkpoint();
    return true;
}

bool KeystoneRunController::Fail()
{
    KeystoneDebugLog("controller", "Fail requested run=%llu status=%u", (unsigned long long)_runId, uint32(_state.GetStatus()));

    if (!IsActive() || !KeystoneRunRepository::TerminalizeRun(
        _runId, KEYSTONE_RUN_FAILED, false, 0, _state.GetElapsedMs(),
        _progress.GetCurrentForces(), _progress.GetDeaths()))
        return false;

    bool const failed = _state.Fail();
    if (failed)
    {
        ClearRagingAffix();
        ClearSanguineAffix();
        ClearWeeklyAffixes();
        ClearScaling();
        ReleaseTemporaryInstanceBinds();
    }

    if (failed && _instance)
    {
        _instance->DoSendKeystoneMessage("[Keystone] STATE FAILED");
        _instance->DoSendKeystoneMessage("[Keystone] END %u FAILED", _keystoneLevel);
    }
    return failed;
}

bool KeystoneRunController::Interrupt(bool depleteKey)
{
    KeystoneDebugLog("controller", "Interrupt requested run=%llu status=%u depleteKey=%u", (unsigned long long)_runId, uint32(_state.GetStatus()), depleteKey ? 1 : 0);

    if (!IsActive() || !KeystoneRunRepository::TerminalizeRun(
        _runId, KEYSTONE_RUN_INTERRUPTED, false, 0, _state.GetElapsedMs(),
        _progress.GetCurrentForces(), _progress.GetDeaths(), depleteKey))
        return false;

    _depleted = depleteKey;

    if (depleteKey)
    {
        uint16 const mapId = _instance && _instance->instance
            ? uint16(_instance->instance->GetId()) : 0;
        uint8 const oldLevel = _keystoneLevel;
        uint8 const depletedLevel = KeystoneGetDepletedLevel(oldLevel);
        _keystoneLevel = depletedLevel;

        if (mapId && _keyOwnerGuid)
        {
            Player* keyOwner = ObjectAccessor::FindPlayer(
                MAKE_NEW_GUID(_keyOwnerGuid, 0, HIGHGUID_PLAYER));
            if (keyOwner)
                UpdateOwnerKeystone(keyOwner, _keyOwnerGuid,
                    mapId, depletedLevel, true);
            else
                QueuePendingKeystoneReward(_keyOwnerGuid, mapId, depletedLevel, true);

            KeystoneDebugLog("controller",
                "Depleted Keystone downgraded owner=%u map=%u oldLevel=%u newLevel=%u",
                _keyOwnerGuid, mapId, uint32(oldLevel), uint32(depletedLevel));
        }
    }

    bool const interrupted = _state.Interrupt();
    if (interrupted)
    {
        ClearRagingAffix();
        ClearSanguineAffix();
        ClearWeeklyAffixes();
        ClearScaling();
        ReleaseTemporaryInstanceBinds();
    }

    if (interrupted && _instance)
    {
        if (depleteKey)
        {
            _instance->DoSendKeystoneMessage("[Keystone] Run depleted: at least three original party members left, disconnected, or split from the group.");
            _instance->DoSendKeystoneMessage("[Keystone] RUN_DEPLETED");
        }
        else
        {
            _instance->DoSendKeystoneMessage("[Keystone] STATE INTERRUPTED");
            _instance->DoSendKeystoneMessage("[Keystone] END %u INTERRUPTED", _keystoneLevel);
        }
    }
    return interrupted;
}


void KeystoneRunController::UpdateRagingAffix(uint32 diff)
{
    // Raging is enabled at +6 for the Pars-WoW pilot and applies only to
    // audited, database-spawned trash entries in this active dungeon.
    if (!_instance || !_instance->instance || !IsKeystoneRagingEnabled(_keystoneLevel) ||
        !sSpellMgr->GetSpellInfo(KEYSTONE_RAGING_SPELL))
        return;

    if (diff < KEYSTONE_RAGING_UPDATE_INTERVAL - _ragingAffixTimer)
    {
        _ragingAffixTimer += diff;
        return;
    }

    _ragingAffixTimer = 0;

    Map::PlayerList const& players = _instance->instance->GetPlayers();
    for (Map::PlayerList::const_iterator playerItr = players.begin(); playerItr != players.end(); ++playerItr)
    {
        Player* player = playerItr->getSource();
        if (!player || !_roster.CanEnter(player->GetGUIDLow()))
            continue;

        std::list<Creature*> creatures;
        KeystoneRagingCreatureCheck check(player, _objectives);
        Trinity::CreatureListSearcher<KeystoneRagingCreatureCheck> searcher(player, creatures, check);
        _instance->instance->VisitAll(player->GetPositionX(), player->GetPositionY(), 100.0f, searcher);

        for (std::list<Creature*>::const_iterator creatureItr = creatures.begin();
            creatureItr != creatures.end(); ++creatureItr)
        {
            Creature* creature = *creatureItr;
            if (!creature || !creature->isInCombat() ||
                creature->GetHealthPct() > KEYSTONE_RAGING_HEALTH_THRESHOLD)
                continue;

            ApplyRagingAffix(creature);
        }
    }
}

void KeystoneRunController::SpawnSanguinePool(Creature* creature, Player* creditedPlayer)
{
    if (!IsActive() || !IsKeystoneSanguineEnabled(_keystoneLevel) ||
        (_state.GetStatus() != KEYSTONE_RUN_RUNNING && _state.GetStatus() != KEYSTONE_RUN_OVERTIME) ||
        !_instance || !_instance->instance || !creature || !creditedPlayer ||
        !_roster.CanEnter(creditedPlayer->GetGUIDLow()))
        return;

    // OnCreatureKill is called after the creature has died, so the live-trash
    // eligibility helper used by Raging must not be reused here.
    std::map<uint32, KeystoneCreatureForceData>::const_iterator source =
        _objectives.CreatureForces.find(creature->GetEntry());
    if (source == _objectives.CreatureForces.end() || source->second.IsBoss)
        return;

    // Bound the amount of active trigger objects and per-tick searches in
    // unusually large pulls. Evict the oldest pool when the cap is reached.
    if (_sanguinePools.size() >= KEYSTONE_SANGUINE_MAX_POOLS)
    {
        if (Creature* oldest = _instance->instance->GetCreature(_sanguinePools.front().TriggerGuid))
            oldest->DespawnOrUnsummon();
        _sanguinePools.erase(_sanguinePools.begin());
    }

    // Use an invisible trigger as the world-space anchor. The visual kit is
    // sent directly; the original Onyxia spell is never cast, so its damage
    // and object-activation effects cannot leak into a Keystone run.
    Creature* trigger = creditedPlayer->SummonTrigger(
        creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(),
        creature->GetOrientation(), KEYSTONE_SANGUINE_POOL_DURATION);
    if (!trigger)
    {
        KeystoneDebugLog("affix", "Sanguine pool skipped: visual trigger summon failed entry=%u",
            creature->GetEntry());
        return;
    }

    trigger->SendPlaySpellVisualKit(KEYSTONE_SANGUINE_VISUAL_KIT, 0);

    SanguinePool pool;
    pool.TriggerGuid = trigger->GetGUID();
    pool.RemainingMs = KEYSTONE_SANGUINE_POOL_DURATION;
    _sanguinePools.push_back(pool);

    KeystoneDebugLog("affix",
        "Sanguine pool created entry=%u trigger=%llu visualKit=%u radius=%.1f durationMs=%u",
        creature->GetEntry(), (unsigned long long)pool.TriggerGuid,
        KEYSTONE_SANGUINE_VISUAL_KIT, KEYSTONE_SANGUINE_POOL_RADIUS,
        KEYSTONE_SANGUINE_POOL_DURATION);
}

void KeystoneRunController::UpdateSanguineAffix(uint32 diff)
{
    if (!IsActive() || !IsKeystoneSanguineEnabled(_keystoneLevel) ||
        !_instance || !_instance->instance || _sanguinePools.empty())
        return;

    for (std::vector<SanguinePool>::iterator itr = _sanguinePools.begin();
        itr != _sanguinePools.end();)
    {
        if (itr->RemainingMs <= diff ||
            !_instance->instance->GetCreature(itr->TriggerGuid))
        {
            if (Creature* trigger = _instance->instance->GetCreature(itr->TriggerGuid))
                trigger->DespawnOrUnsummon();
            itr = _sanguinePools.erase(itr);
        }
        else
        {
            itr->RemainingMs -= diff;
            ++itr;
        }
    }

    if (_sanguinePools.empty())
    {
        _sanguineAffixTimer = 0;
        return;
    }

    _sanguineAffixTimer += diff;
    while (_sanguineAffixTimer >= KEYSTONE_SANGUINE_TICK_INTERVAL)
    {
        _sanguineAffixTimer -= KEYSTONE_SANGUINE_TICK_INTERVAL;

        std::set<uint64> damagedPlayers;
        std::set<uint64> healedCreatures;
        Map::PlayerList const& players = _instance->instance->GetPlayers();

        for (std::vector<SanguinePool>::const_iterator poolItr = _sanguinePools.begin();
            poolItr != _sanguinePools.end(); ++poolItr)
        {
            Creature* trigger = _instance->instance->GetCreature(poolItr->TriggerGuid);
            if (!trigger)
                continue;

            for (Map::PlayerList::const_iterator playerItr = players.begin();
                playerItr != players.end(); ++playerItr)
            {
                Player* player = playerItr->getSource();
                if (!player || !player->isAlive() ||
                    !_roster.CanEnter(player->GetGUIDLow()) ||
                    !trigger->IsWithinDistInMap(player, KEYSTONE_SANGUINE_POOL_RADIUS) ||
                    !damagedPlayers.insert(player->GetGUID()).second)
                    continue;

                uint32 damage = player->GetMaxHealth() *
                    KEYSTONE_SANGUINE_PLAYER_DAMAGE_PERCENT / 100;
                if (!damage)
                    damage = 1;

                player->DealDamage(player, damage, NULL, SPELL_DIRECT_DAMAGE,
                    SPELL_SCHOOL_MASK_SHADOW, NULL, false);
            }

            std::list<Creature*> creatures;
            KeystoneSanguineCreatureCheck check(trigger, _objectives);
            Trinity::CreatureListSearcher<KeystoneSanguineCreatureCheck> searcher(
                trigger, creatures, check);
            _instance->instance->VisitAll(trigger->GetPositionX(),
                trigger->GetPositionY(), KEYSTONE_SANGUINE_POOL_RADIUS + 1.0f, searcher);

            for (std::list<Creature*>::const_iterator creatureItr = creatures.begin();
                creatureItr != creatures.end(); ++creatureItr)
            {
                Creature* creature = *creatureItr;
                if (!creature || !creature->isAlive() ||
                    !healedCreatures.insert(creature->GetGUID()).second)
                    continue;

                uint32 missingHealth = creature->GetMaxHealth() - creature->GetHealth();
                if (!missingHealth)
                    continue;

                uint32 heal = creature->GetMaxHealth() *
                    KEYSTONE_SANGUINE_CREATURE_HEAL_PERCENT / 100;
                if (!heal)
                    heal = 1;
                if (heal > missingHealth)
                    heal = missingHealth;

                creature->ModifyHealth(heal);
            }
        }
    }
}

void KeystoneRunController::ApplyBolsteringAffix(Creature* deadCreature)
{
    if (!deadCreature || !_instance || !_instance->instance)
        return;

    std::list<Creature*> creatures;
    KeystoneRagingCreatureCheck check(deadCreature, _objectives);
    Trinity::CreatureListSearcher<KeystoneRagingCreatureCheck> searcher(
        deadCreature, creatures, check);
    _instance->instance->VisitAll(deadCreature->GetPositionX(),
        deadCreature->GetPositionY(), 30.0f, searcher);

    for (std::list<Creature*>::const_iterator itr = creatures.begin();
        itr != creatures.end(); ++itr)
    {
        Creature* creature = *itr;
        if (!creature || creature == deadCreature ||
            !creature->IsWithinDistInMap(deadCreature, 30.0f))
            continue;

        uint8& stacks = _bolsteringStacks[creature->GetGUID()];
        if (stacks < 5)
            ++stacks;

        TrackScaledCreature(creature);
        creature->ApplyKeystoneScaling(GetCreatureScalingMultiplier(creature));
        KeystoneDebugLog("affix",
            "Bolstering applied entry=%u guid=%llu stacks=%u multiplier=%.2f",
            creature->GetEntry(), (unsigned long long)creature->GetGUID(),
            uint32(stacks), GetCreatureScalingMultiplier(creature));
    }

    // Teeming reinforcements are temporary summons and are intentionally
    // excluded from Enemy Forces, but they are still nearby enemies and can
    // receive Bolstering like the original trash pack.
    for (std::set<uint64>::const_iterator itr = _teemingSummons.begin();
        itr != _teemingSummons.end(); ++itr)
    {
        Creature* creature = _instance->instance->GetCreature(*itr);
        if (!creature || !creature->isAlive() || creature == deadCreature ||
            !creature->IsWithinDistInMap(deadCreature, 30.0f))
            continue;

        uint8& stacks = _bolsteringStacks[creature->GetGUID()];
        if (stacks < 5)
            ++stacks;

        TrackScaledCreature(creature);
        creature->ApplyKeystoneScaling(GetCreatureScalingMultiplier(creature));
        KeystoneDebugLog("affix",
            "Bolstering applied to Teeming summon entry=%u guid=%llu stacks=%u",
            creature->GetEntry(), (unsigned long long)creature->GetGUID(),
            uint32(stacks));
    }
}

void KeystoneRunController::SpawnTeemingEnemy(Creature* source, Player* creditedPlayer)
{
    if (!source || !creditedPlayer || !_instance || !_instance->instance ||
        !_roster.CanEnter(creditedPlayer->GetGUIDLow()))
        return;

    for (std::set<uint64>::iterator itr = _teemingSummons.begin();
        itr != _teemingSummons.end();)
    {
        Creature* summon = _instance->instance->GetCreature(*itr);
        if (!summon || !summon->isAlive())
            itr = _teemingSummons.erase(itr);
        else
            ++itr;
    }

    if (_teemingSummons.size() >= 10 || urand(0, 3) != 0)
        return;

    // Teeming creates an additional temporary copy of a credited trash entry.
    // The summon is deliberately not a database spawn and cannot award extra
    // Enemy Forces credit, preventing recursive force inflation.
    float const angle = frand(0.0f, 6.2831853f);
    Position position(source->GetPositionX() + std::cos(angle) * 4.0f,
        source->GetPositionY() + std::sin(angle) * 4.0f,
        source->GetPositionZ(), source->GetOrientation());

    TempSummon* summon = source->SummonCreature(
        source->GetEntry(), position, TEMPSUMMON_TIMED_DESPAWN, 45000);
    if (!summon)
        return;

    _teemingSummons.insert(summon->GetGUID());
    TrackScaledCreature(summon);
    summon->ApplyKeystoneScaling(GetCreatureScalingMultiplier(summon));
    if (HasAffix("INSPIRING"))
        summon->AddAura(81707, summon);
    if (HasAffix("BEGUILING"))
        summon->AddAura(80215, summon);
    if (HasAffix("INSPIRING") || HasAffix("BEGUILING"))
        _inspiringCreatures.insert(summon->GetGUID());
    summon->SetInCombatWith(creditedPlayer);
    creditedPlayer->SetInCombatWith(summon);
    if (summon->AI())
        summon->AI()->AttackStart(creditedPlayer);

    KeystoneDebugLog("affix",
        "Teeming extra enemy spawned entry=%u summon=%llu source=%llu",
        source->GetEntry(), (unsigned long long)summon->GetGUID(),
        (unsigned long long)source->GetGUID());
}

void KeystoneRunController::ApplyShroudedAffix()
{
    if (!_instance || !_instance->instance)
        return;

    Map::PlayerList const& players = _instance->instance->GetPlayers();
    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
    {
        Player* player = itr->getSource();
        if (!player || !_roster.CanEnter(player->GetGUIDLow()))
            continue;

        // Shrouded/Encrypted reward window: short haste buff for the original
        // roster after a credited trash kill. The buff is applied through a
        // Cataclysm spell already present in the client DBC.
        player->AddAura(95233, player);
        _affixAffectedPlayers.insert(player->GetGUIDLow());
    }
}

void KeystoneRunController::UpdateStormingAffix(uint32 diff)
{
    if (!HasAffix("STORMING") || !_instance || !_instance->instance)
        return;

    for (std::vector<VolcanicHazard>::iterator itr = _stormingHazards.begin();
        itr != _stormingHazards.end();)
    {
        if (itr->RemainingMs > diff)
        {
            itr->RemainingMs -= diff;
            ++itr;
            continue;
        }

        Creature* trigger = _instance->instance->GetCreature(itr->TriggerGuid);
        if (trigger)
        {
            Map::PlayerList const& players = _instance->instance->GetPlayers();
            for (Map::PlayerList::const_iterator playerItr = players.begin();
                playerItr != players.end(); ++playerItr)
            {
                Player* player = playerItr->getSource();
                if (!player || !player->isAlive() ||
                    !_roster.CanEnter(player->GetGUIDLow()) ||
                    !trigger->IsWithinDistInMap(player, 4.0f))
                    continue;

                uint32 damage = player->GetMaxHealth() * 8 / 100;
                if (!damage)
                    damage = 1;
                player->DealDamage(player, damage, NULL, SPELL_DIRECT_DAMAGE,
                    SPELL_SCHOOL_MASK_NATURE, NULL, false);
            }
            trigger->DespawnOrUnsummon();
        }
        itr = _stormingHazards.erase(itr);
    }

    if (diff < _stormingTimer)
    {
        _stormingTimer -= diff;
        return;
    }
    _stormingTimer = 15000;

    Map::PlayerList const& players = _instance->instance->GetPlayers();
    std::vector<Player*> targets;
    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
    {
        Player* player = itr->getSource();
        if (player && player->isAlive() && player->isInCombat() &&
            _roster.CanEnter(player->GetGUIDLow()))
            targets.push_back(player);
    }
    if (targets.empty())
        return;

    Player* target = targets[urand(0, uint32(targets.size() - 1))];
    Creature* trigger = target->SummonTrigger(target->GetPositionX(),
        target->GetPositionY(), target->GetPositionZ(), target->GetOrientation(), 5000);
    if (!trigger)
        return;

    trigger->SendPlaySpellVisualKit(KEYSTONE_STORMING_VISUAL_KIT, 0);
    VolcanicHazard hazard;
    hazard.TriggerGuid = trigger->GetGUID();
    hazard.RemainingMs = 2500;
    _stormingHazards.push_back(hazard);
}

void KeystoneRunController::UpdateExplosiveAffix(uint32 diff)
{
    if (!HasAffix("EXPLOSIVE") || !_instance || !_instance->instance)
        return;

    for (std::vector<VolcanicHazard>::iterator itr = _explosiveHazards.begin();
        itr != _explosiveHazards.end();)
    {
        Creature* trigger = _instance->instance->GetCreature(itr->TriggerGuid);
        if (!trigger)
        {
            itr = _explosiveHazards.erase(itr);
            continue;
        }

        bool disarmed = false;
        Map::PlayerList const& players = _instance->instance->GetPlayers();
        for (Map::PlayerList::const_iterator playerItr = players.begin();
            playerItr != players.end(); ++playerItr)
        {
            Player* player = playerItr->getSource();
            if (player && player->isAlive() && _roster.CanEnter(player->GetGUIDLow()) &&
                trigger->IsWithinDistInMap(player, 2.5f))
            {
                disarmed = true;
                break;
            }
        }

        if (disarmed)
        {
            trigger->DespawnOrUnsummon();
            itr = _explosiveHazards.erase(itr);
            KeystoneDebugLog("affix", "Explosive orb disarmed");
            continue;
        }

        if (itr->RemainingMs > diff)
        {
            itr->RemainingMs -= diff;
            ++itr;
            continue;
        }

        for (Map::PlayerList::const_iterator playerItr = players.begin();
            playerItr != players.end(); ++playerItr)
        {
            Player* player = playerItr->getSource();
            if (!player || !player->isAlive() || !_roster.CanEnter(player->GetGUIDLow()) ||
                !trigger->IsWithinDistInMap(player, 8.0f))
                continue;

            uint32 damage = player->GetMaxHealth() * 8 / 100;
            if (!damage)
                damage = 1;
            player->DealDamage(player, damage, NULL, SPELL_DIRECT_DAMAGE,
                SPELL_SCHOOL_MASK_FIRE, NULL, false);
        }

        trigger->DespawnOrUnsummon();
        itr = _explosiveHazards.erase(itr);
    }

    if (diff < _explosiveTimer)
    {
        _explosiveTimer -= diff;
        return;
    }
    _explosiveTimer = 20000;

    std::vector<Player*> targets;
    Map::PlayerList const& players = _instance->instance->GetPlayers();
    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
    {
        Player* player = itr->getSource();
        if (player && player->isAlive() && player->isInCombat() &&
            _roster.CanEnter(player->GetGUIDLow()))
            targets.push_back(player);
    }
    if (targets.empty())
        return;

    Player* target = targets[urand(0, uint32(targets.size() - 1))];
    float const x = target->GetPositionX() + std::cos(target->GetOrientation()) * 6.0f;
    float const y = target->GetPositionY() + std::sin(target->GetOrientation()) * 6.0f;
    Creature* trigger = target->SummonTrigger(x, y, target->GetPositionZ(),
        target->GetOrientation(), 6000);
    if (!trigger)
        return;

    trigger->SendPlaySpellVisualKit(KEYSTONE_EXPLOSIVE_VISUAL_KIT, 0);
    VolcanicHazard hazard;
    hazard.TriggerGuid = trigger->GetGUID();
    hazard.RemainingMs = 5000;
    _explosiveHazards.push_back(hazard);
}

void KeystoneRunController::UpdateThunderingAffix(uint32 diff)
{
    if (!HasAffix("THUNDERING") || !_instance || !_instance->instance)
        return;

    if (_thunderingPending)
    {
        if (diff < _thunderingWarningTimer)
        {
            _thunderingWarningTimer -= diff;
            return;
        }

        _thunderingPending = false;
        _thunderingWarningTimer = 0;

        Map::PlayerList const& players = _instance->instance->GetPlayers();
        for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
        {
            Player* player = itr->getSource();
            if (!player || !player->isAlive() || !player->isInCombat() ||
                !_roster.CanEnter(player->GetGUIDLow()))
                continue;

            uint32 nearby = 0;
            for (Map::PlayerList::const_iterator otherItr = players.begin();
                otherItr != players.end(); ++otherItr)
            {
                Player* other = otherItr->getSource();
                if (other && other != player && other->isAlive() && other->isInCombat() &&
                    _roster.CanEnter(other->GetGUIDLow()) &&
                    player->IsWithinDistInMap(other, 5.0f))
                    ++nearby;
            }

            uint32 damage = uint32(uint64(player->GetMaxHealth()) * (nearby ? 10 : 4) / 100);
            if (!damage)
                damage = 1;
            player->DealDamage(player, damage, NULL, SPELL_DIRECT_DAMAGE,
                SPELL_SCHOOL_MASK_NATURE, NULL, false);
        }

        KeystoneDebugLog("affix", "Thundering pulse resolved");
        return;
    }

    if (diff < _thunderingTimer)
    {
        _thunderingTimer -= diff;
        return;
    }

    _thunderingTimer = 20000;
    _thunderingPending = true;
    _thunderingWarningTimer = 2500;
    _instance->DoSendKeystoneMessage("[Keystone] Thundering! Spread out!");
    KeystoneDebugLog("affix", "Thundering warning started");
}

void KeystoneRunController::UpdatePridefulAffix()
{
    if (!HasAffix("PRIDEFUL") && !HasAffix("ENCRYPTED"))
        return;

    uint32 required = _progress.GetRequiredForces();
    if (!required)
        return;

    uint32 percent = uint32(uint64(_progress.GetCurrentForces()) * 100 / required);
    uint8 milestone = uint8(std::min<uint32>(5, percent / 20));
    if (milestone <= _pridefulMilestone)
        return;

    _pridefulMilestone = milestone;
    if (!_instance || !_instance->instance)
        return;

    Map::PlayerList const& players = _instance->instance->GetPlayers();
    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
    {
        Player* player = itr->getSource();
        if (!player || !_roster.CanEnter(player->GetGUIDLow()))
            continue;

        if (HasAffix("PRIDEFUL"))
        {
            player->AddAura(93774, player);
            _affixAffectedPlayers.insert(player->GetGUIDLow());
        }
        if (HasAffix("ENCRYPTED"))
        {
            player->AddAura(95233, player);
            _affixAffectedPlayers.insert(player->GetGUIDLow());
        }
    }

    KeystoneDebugLog("affix", "Prideful/Encrypted milestone=%u forces=%u/%u",
        uint32(milestone), _progress.GetCurrentForces(), required);
}

void KeystoneRunController::UpdateInspiringAffix(uint32 diff)
{
    if ((!HasAffix("INSPIRING") && !HasAffix("BEGUILING")) || !_instance || !_instance->instance)
        return;

    if (diff < _inspiringTimer)
    {
        _inspiringTimer -= diff;
        return;
    }
    _inspiringTimer = 1000;

    Map::PlayerList const& players = _instance->instance->GetPlayers();
    for (Map::PlayerList::const_iterator playerItr = players.begin();
        playerItr != players.end(); ++playerItr)
    {
        Player* player = playerItr->getSource();
        if (!player || !_roster.CanEnter(player->GetGUIDLow()))
            continue;

        std::list<Creature*> creatures;
        KeystoneRagingCreatureCheck check(player, _objectives);
        Trinity::CreatureListSearcher<KeystoneRagingCreatureCheck> searcher(
            player, creatures, check);
        _instance->instance->VisitAll(player->GetPositionX(),
            player->GetPositionY(), 20.0f, searcher);

        for (std::list<Creature*>::const_iterator itr = creatures.begin();
            itr != creatures.end(); ++itr)
        {
            Creature* creature = *itr;
            if (!creature || !creature->isAlive() ||
                !creature->IsWithinDistInMap(player, 15.0f))
                continue;

            if (HasAffix("INSPIRING") && !creature->HasAura(81707))
                creature->AddAura(81707, creature); // Windfury: melee, ranged and casting speed.

            if (HasAffix("BEGUILING") && !creature->HasAura(80215))
                creature->AddAura(80215, creature); // Dustwind: attack speed.

            _inspiringCreatures.insert(creature->GetGUID());
        }
    }
}

void KeystoneRunController::UpdateGrievousAffix(uint32 diff)
{
    if (!HasAffix("GRIEVOUS") || !_instance || !_instance->instance)
        return;

    if (diff < _grievousTimer)
    {
        _grievousTimer -= diff;
        return;
    }
    _grievousTimer = 1000;

    Map::PlayerList const& players = _instance->instance->GetPlayers();
    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
    {
        Player* player = itr->getSource();
        if (!player || !player->isAlive() || !_roster.CanEnter(player->GetGUIDLow()) ||
            uint64(player->GetHealth()) * 100 >= uint64(player->GetMaxHealth()) * 90)
            continue;

        uint32 damage = player->GetMaxHealth() * 2 / 100;
        if (!damage)
            damage = 1;
        if (damage > player->GetHealth())
            damage = player->GetHealth();

        player->DealDamage(player, damage, NULL, SPELL_DIRECT_DAMAGE,
            SPELL_SCHOOL_MASK_NORMAL, NULL, false);
    }
}

void KeystoneRunController::UpdateBurstingAffix(uint32 diff)
{
    if (!HasAffix("BURSTING") || !_burstingStacks)
    {
        _burstingTimer = 0;
        _burstingStacks = 0;
        return;
    }

    if (diff < _burstingTimer)
    {
        _burstingTimer -= diff;
        return;
    }

    uint32 const stacks = _burstingStacks;
    _burstingStacks = 0;
    _burstingTimer = 0;
    if (!_instance || !_instance->instance)
        return;

    Map::PlayerList const& players = _instance->instance->GetPlayers();
    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
    {
        Player* player = itr->getSource();
        if (!player || !player->isAlive() || !_roster.CanEnter(player->GetGUIDLow()))
            continue;

        uint64 damage = uint64(player->GetMaxHealth()) * 5 * stacks / 100;
        if (!damage)
            damage = 1;
        if (damage > player->GetHealth())
            damage = player->GetHealth();

        player->DealDamage(player, uint32(damage), NULL, SPELL_DIRECT_DAMAGE,
            SPELL_SCHOOL_MASK_SHADOW, NULL, false);
    }

    KeystoneDebugLog("affix", "Bursting detonated stacks=%u", stacks);
}

void KeystoneRunController::UpdateVolcanicAffix(uint32 diff)
{
    if ((!HasAffix("VOLCANIC") && !HasAffix("INFERNAL")) || !_instance || !_instance->instance)
        return;

    for (std::vector<VolcanicHazard>::iterator itr = _volcanicHazards.begin();
        itr != _volcanicHazards.end();)
    {
        if (itr->RemainingMs > diff)
        {
            itr->RemainingMs -= diff;
            ++itr;
            continue;
        }

        Creature* trigger = _instance->instance->GetCreature(itr->TriggerGuid);
        if (trigger)
        {
            Map::PlayerList const& players = _instance->instance->GetPlayers();
            for (Map::PlayerList::const_iterator playerItr = players.begin();
                playerItr != players.end(); ++playerItr)
            {
                Player* player = playerItr->getSource();
                if (!player || !player->isAlive() ||
                    !_roster.CanEnter(player->GetGUIDLow()) ||
                    !trigger->IsWithinDistInMap(player, 3.5f))
                    continue;

                uint32 damage = player->GetMaxHealth() * (HasAffix("INFERNAL") ? 15 : 10) / 100;
                if (!damage)
                    damage = 1;
                player->DealDamage(player, damage, NULL, SPELL_DIRECT_DAMAGE,
                    SPELL_SCHOOL_MASK_FIRE, NULL, false);
            }
            trigger->DespawnOrUnsummon();
        }
        itr = _volcanicHazards.erase(itr);
    }

    if (diff < _volcanicTimer)
    {
        _volcanicTimer -= diff;
        return;
    }
    _volcanicTimer = HasAffix("INFERNAL") ? 15000 : 10000;

    std::vector<Player*> targets;
    Map::PlayerList const& players = _instance->instance->GetPlayers();
    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
    {
        Player* player = itr->getSource();
        if (player && player->isAlive() && player->isInCombat() &&
            _roster.CanEnter(player->GetGUIDLow()))
            targets.push_back(player);
    }
    if (targets.empty())
        return;

    Player* target = targets[urand(0, uint32(targets.size() - 1))];
    Creature* trigger = target->SummonTrigger(target->GetPositionX(),
        target->GetPositionY(), target->GetPositionZ(), target->GetOrientation(), 5000);
    if (!trigger)
        return;

    trigger->SendPlaySpellVisualKit(KEYSTONE_VOLCANIC_VISUAL_KIT, 0);
    VolcanicHazard hazard;
    hazard.TriggerGuid = trigger->GetGUID();
    hazard.RemainingMs = 2000;
    _volcanicHazards.push_back(hazard);
    KeystoneDebugLog("affix", "Volcanic warning created target=%u trigger=%llu",
        target->GetGUIDLow(), (unsigned long long)trigger->GetGUID());
}

void KeystoneRunController::UpdateQuakingAffix(uint32 diff)
{
    if (!HasAffix("QUAKING") || !_instance || !_instance->instance)
        return;

    // Give the roster a short, visible warning window before the pulse.
    if (_quakingPending)
    {
        if (diff < _quakingWarningTimer)
        {
            _quakingWarningTimer -= diff;
            return;
        }

        _quakingPending = false;
        _quakingWarningTimer = 0;

        std::vector<Player*> targets;
        Map::PlayerList const& players = _instance->instance->GetPlayers();
        for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
        {
            Player* player = itr->getSource();
            if (player && player->isAlive() && player->isInCombat() &&
                _roster.CanEnter(player->GetGUIDLow()))
                targets.push_back(player);
        }

        for (std::vector<Player*>::const_iterator itr = targets.begin(); itr != targets.end(); ++itr)
        {
            Player* player = *itr;
            uint32 nearby = 0;
            for (std::vector<Player*>::const_iterator other = targets.begin(); other != targets.end(); ++other)
                if (*other != player && player->IsWithinDistInMap(*other, 5.0f))
                    ++nearby;

            uint32 percent = 5 + (nearby ? 5 : 0);
            uint32 damage = uint32(uint64(player->GetMaxHealth()) * percent / 100);
            if (!damage)
                damage = 1;
            player->DealDamage(player, damage, NULL, SPELL_DIRECT_DAMAGE,
                SPELL_SCHOOL_MASK_NATURE, NULL, false);
        }

        KeystoneDebugLog("affix", "Quaking pulse hit rosterCount=%u", uint32(targets.size()));
        return;
    }

    if (diff < _quakingTimer)
    {
        _quakingTimer -= diff;
        return;
    }

    _quakingTimer = 20000;
    _quakingPending = true;
    _quakingWarningTimer = 2500;
    _instance->DoSendKeystoneMessage("[Keystone] Quaking! Spread out!");
    KeystoneDebugLog("affix", "Quaking warning started");
}

void KeystoneRunController::ClearWeeklyAffixes()
{
    _burstingTimer = 0;
    _burstingStacks = 0;
    _volcanicTimer = HasAffix("INFERNAL") ? 15000 : 10000;
    _quakingTimer = 20000;
    _quakingWarningTimer = 0;
    _quakingPending = false;
    _grievousTimer = 1000;
    _inspiringTimer = 1000;
    _stormingTimer = 15000;
    _explosiveTimer = 20000;
    _thunderingTimer = 20000;
    _thunderingWarningTimer = 0;
    _thunderingPending = false;
    _pridefulMilestone = 0;
    _bolsteringStacks.clear();

    // Remove temporary player-side affix effects from every roster member
    // who received them, including members who have already left the instance.
    for (std::set<uint32>::const_iterator playerItr = _affixAffectedPlayers.begin();
        playerItr != _affixAffectedPlayers.end(); ++playerItr)
        if (Player* player = ObjectAccessor::FindPlayer(
            MAKE_NEW_GUID(*playerItr, 0, HIGHGUID_PLAYER)))
        {
            player->RemoveAurasDueToSpell(28776); // Necrotic Poison
            player->RemoveAurasDueToSpell(93774); // Prideful critical strike
            player->RemoveAurasDueToSpell(95233); // Encrypted/Shrouded haste
        }
    _affixAffectedPlayers.clear();

    if (_instance && _instance->instance)
    {
        // Also clean current roster players as a defensive fallback.
        Map::PlayerList const& players = _instance->instance->GetPlayers();
        for (Map::PlayerList::const_iterator playerItr = players.begin();
            playerItr != players.end(); ++playerItr)
        {
            Player* player = playerItr->getSource();
            if (!player || !_roster.CanEnter(player->GetGUIDLow()))
                continue;

            player->RemoveAurasDueToSpell(28776); // Necrotic Poison
            player->RemoveAurasDueToSpell(93774); // Prideful critical strike
            player->RemoveAurasDueToSpell(95233); // Encrypted/Shrouded haste
        }

        for (std::set<uint64>::const_iterator itr = _inspiringCreatures.begin();
            itr != _inspiringCreatures.end(); ++itr)
            if (Creature* creature = _instance->instance->GetCreature(*itr))
            {
                creature->RemoveAurasDueToSpell(81707);
                creature->RemoveAurasDueToSpell(80215);
            }

        for (std::vector<VolcanicHazard>::const_iterator itr = _volcanicHazards.begin();
            itr != _volcanicHazards.end(); ++itr)
            if (Creature* trigger = _instance->instance->GetCreature(itr->TriggerGuid))
                trigger->DespawnOrUnsummon();

        for (std::vector<VolcanicHazard>::const_iterator itr = _stormingHazards.begin();
            itr != _stormingHazards.end(); ++itr)
            if (Creature* trigger = _instance->instance->GetCreature(itr->TriggerGuid))
                trigger->DespawnOrUnsummon();

        for (std::vector<VolcanicHazard>::const_iterator itr = _explosiveHazards.begin();
            itr != _explosiveHazards.end(); ++itr)
            if (Creature* trigger = _instance->instance->GetCreature(itr->TriggerGuid))
                trigger->DespawnOrUnsummon();

        for (std::set<uint64>::const_iterator itr = _teemingSummons.begin();
            itr != _teemingSummons.end(); ++itr)
            if (Creature* summon = _instance->instance->GetCreature(*itr))
                summon->DespawnOrUnsummon();
    }

    _inspiringCreatures.clear();
    _volcanicHazards.clear();
    _stormingHazards.clear();
    _explosiveHazards.clear();
    _teemingSummons.clear();
}

void KeystoneRunController::ClearSanguineAffix()
{
    KeystoneDebugLog("affix", "ClearSanguineAffix pools=%u", uint32(_sanguinePools.size()));

    if (_instance && _instance->instance)
    {
        for (std::vector<SanguinePool>::const_iterator itr = _sanguinePools.begin();
            itr != _sanguinePools.end(); ++itr)
        {
            if (Creature* trigger = _instance->instance->GetCreature(itr->TriggerGuid))
                trigger->DespawnOrUnsummon();
        }
    }

    _sanguinePools.clear();
    _sanguineAffixTimer = 0;
}

void KeystoneRunController::ClearRagingAffix()
{
    KeystoneDebugLog("affix", "ClearRagingAffix affected=%u", uint32(_ragingAffectedCreatures.size()));

    if (_instance && _instance->instance)
    {
        for (std::set<uint64>::const_iterator itr = _ragingAffectedCreatures.begin();
            itr != _ragingAffectedCreatures.end(); ++itr)
        {
            if (Creature* creature = _instance->instance->GetCreature(*itr))
                creature->RemoveAurasDueToSpell(KEYSTONE_RAGING_SPELL);
        }
    }

    _ragingAffectedCreatures.clear();
    _ragingAffixTimer = 0;
}

void KeystoneRunController::ClearScaling()
{
    KeystoneDebugLog("affix", "ClearScaling trackedCreatures=%u", uint32(_scaledCreatures.size()));

    if (_instance && _instance->instance)
    {
        for (std::set<uint64>::const_iterator itr = _scaledCreatures.begin();
            itr != _scaledCreatures.end(); ++itr)
        {
            if (Creature* creature = _instance->instance->GetCreature(*itr))
                creature->ApplyKeystoneScaling(1.0f);
        }
    }

    _scaledCreatures.clear();
}

void KeystoneRunController::SendProgress()
{
    if (!_instance)
        return;

    uint64 forcesPercent = _progress.GetRequiredForces()
        ? uint64(_progress.GetCurrentForces()) * 100 / _progress.GetRequiredForces()
        : 0;
    if (forcesPercent > 100)
        forcesPercent = 100;

    _instance->DoSendKeystoneMessage("[Keystone] PROGRESS %u %u %u %u %u",
        _state.GetElapsedMs() / 1000, uint32(forcesPercent),
        uint32(_progress.GetDeaths()), uint32(_progress.GetCompletedBossCount()),
        uint32(_progress.GetBossCount()));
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
    uint8 resultLevel = _keystoneLevel;
    uint8 bestLevel = 0;

    if (inTime)
    {
        uint32 const timeLimitMs = uint32(_config.TimeLimitSeconds) * 1000;
        resultLevel = KeystoneCalculateUpgradeLevel(_keystoneLevel,
            _state.GetTimeRemainingMs(), timeLimitMs,
            _config.TwoUpgradeRemainingPercent, _config.ThreeUpgradeRemainingPercent,
            _config.MaxKeystoneLevel);
    }
    else
        resultLevel = KeystoneGetDepletedLevel(_keystoneLevel);

    if (resultLevel > KEYSTONE_LEVEL_MAX)
        resultLevel = KEYSTONE_LEVEL_MAX;
    if (inTime)
        bestLevel = resultLevel;

    if (!KeystoneRunRepository::CompleteRunWithReward(_runId, _keyOwnerGuid, _keyItemGuid,
        resultLevel, !inTime, _state.GetElapsedMs(), _progress.GetCurrentForces(),
        _progress.GetDeaths(), bestLevel))
        return false;

    _keystoneLevel = resultLevel;
    _depleted = !inTime;

    // Every completed run (timed or overtime) rolls the next destination
    // from enabled pilot dungeons only. Exclude the current map so the next
    // Keystone always points to a different dungeon when another one is ready.
    // If no other pilot dungeon is enabled, safely keep the current destination.
    uint16 const currentMapId = _instance && _instance->instance
        ? uint16(_instance->instance->GetId()) : 0;
    uint16 nextMapId = currentMapId;
    if (currentMapId)
    {
        QueryResult nextDungeon = CharacterDatabase.PQuery(
            "SELECT map_id FROM keystone_dungeon_config "
            "WHERE enabled = 1 AND map_id IN (645, 725, 657, 33, 36, 568, 643, 644, 670, 755, 859, 938, 939, 940) "
            "AND map_id <> %u "
            "ORDER BY RAND() LIMIT 1",
            uint32(currentMapId));
        if (nextDungeon)
            nextMapId = nextDungeon->Fetch()[0].GetUInt16();
    }


    bool const completed = _state.Complete();
    if (completed)
    {
        EndKeystoneCombatAndNeutralize(_instance, _roster);

        if (nextMapId)
            CharacterDatabase.DirectPExecute(
                "UPDATE character_keystone SET map_id = %u, keystone_level = %u "
                "WHERE guid = %u AND item_guid = %u AND active_run_id IS NULL",
                uint32(nextMapId), uint32(resultLevel), _keyOwnerGuid, _keyItemGuid);

        // Keystone progression belongs exclusively to the player whose item
        // activated this run. The other four roster members keep their own
        // dungeon, level, item and depleted state unchanged.
        Player* keyOwner = ObjectAccessor::FindPlayer(
            MAKE_NEW_GUID(_keyOwnerGuid, 0, HIGHGUID_PLAYER));
        if (keyOwner)
            UpdateOwnerKeystone(keyOwner, _keyOwnerGuid,
                nextMapId, resultLevel, _depleted);
        else
        {
            QueuePendingKeystoneReward(_keyOwnerGuid, nextMapId, resultLevel, _depleted);
            KeystoneDebugLog("controller",
                "Keystone reward queued for offline key owner=%u run=%llu",
                _keyOwnerGuid, (unsigned long long)_runId);
        }

        ClearRagingAffix();
        ClearSanguineAffix();
        ClearWeeklyAffixes();
        ClearScaling();
        ReleaseTemporaryInstanceBinds();
    }

    if (completed && _instance)
    {
        // The reward pool was frozen at run start from the original map and
        // Keystone level. Never fall back to a normal Heroic boss loot table.
        bool const rewardPoolAvailable = _rewardLootId &&
            LootTemplates_Gameobject.HaveLootFor(_rewardLootId);

        if (!rewardPoolAvailable)
            KeystoneDebugLog("controller",
                "No tiered reward pool for map=%u level=%u lootId=%u; reward chest will not spawn",
                _instance->instance ? _instance->instance->GetId() : 0,
                _keystoneLevel, _rewardLootId);

        if (rewardPoolAvailable && !_rewardChestSpawned && _instance->instance)
        {
            Map::PlayerList const& players = _instance->instance->GetPlayers();
            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
            {
                Player* player = itr->getSource();
                if (!player || !_roster.CanEnter(player->GetGUIDLow()))
                    continue;

                GameObject* chest = player->SummonGameObject(900002,
                    player->GetPositionX(), player->GetPositionY(), player->GetPositionZ(),
                    player->GetOrientation(), 0.0f, 0.0f, 0.0f, 0.0f, 0);
                if (chest)
                {
                    // Keystone reward access is controlled by the frozen five-player
                    // roster and instance-entry checks, not by the temporary Group
                    // object that happened to be attached to the first player here.
                    // SetLootRecipient(player) binds the chest to that player's current
                    // group; if the group was rebuilt, dissolved, or differs from the
                    // frozen Keystone roster, every legitimate runner can receive
                    // "not the loot recipient" while a GM can still open it.
                    // Keep the loot pool shared and clear the GameObject recipient gate.
                    chest->SetLootRecipient(NULL);

                    // Generate the exact reward pool once at spawn so an unopened
                    // chest has the same frozen item rolls available for auto-mail.
                    chest->loot.FillLoot(_rewardLootId, LootTemplates_Gameobject, player, false);
                    _rewardChestGuid = chest->GetGUID();
                    chest->SetLootState(GO_READY);
                    _rewardChestSpawned = true;
                    KeystoneDebugLog("controller",
                        "Tiered reward chest spawned entry=%u map=%u level=%u lootId=%u owner=%u",
                        chest->GetEntry(), _instance->instance->GetId(), _keystoneLevel,
                        _rewardLootId, player->GetGUIDLow());
                    break;
                }
            }
        }


        _instance->DoSendKeystoneMessage("[Keystone] STATE COMPLETED");
        _instance->DoSendKeystoneMessage("[Keystone] END %u %s",
            _keystoneLevel, _depleted ? "DEPLETED" : "COMPLETED");
        if (inTime && nextMapId)
            _instance->DoSendNotifyToInstance(
                "Your next Keystone destination is %s.",
                KeystoneGetDungeonName(nextMapId));
    }
    return completed;
}
