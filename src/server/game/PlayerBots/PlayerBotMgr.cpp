/*
* PlayerBots (Cataclysm 4.3.4) - bot manager.
* GPL v2+, see PlayerBotMgr.h
*/

#include "BotLog.h"
#include "PlayerBotMgr.h"
#include "LFGMgr.h"
#include "PlayerBotAI.h"
#include "PartyBotAI.h"
#include "BossTactics.h"
#include "BattleBotAI.h"
#include "AccountMgr.h"
#include "Config.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "World.h"
#include "WorldSession.h"
#include "DatabaseEnv.h"
#include "Util.h"
#include <algorithm>
#include <set>

static char const* BOT_ACCOUNT_PREFIX = "PBOT";

PlayerBotMgr::PlayerBotMgr() : m_bsClock(0), m_bsSpawnTimer(0), m_bsIdleTimer(0), m_bsActStart(0), m_bsIndex(0), m_bsMatches(0), m_bsBgType(0), m_bsLaunched(0), m_bsLastLaunch(0), m_arClock(0), m_lfgClock(0), m_lfrClock(0), m_arSpawnTimer(0), m_arLastLog(0), m_nextAccountNum(1), m_tick(0), m_loaded(false)
{
}

PlayerBotMgr::~PlayerBotMgr()
{
}

// --------------------------------------------------------------------------------------------
// Config
// --------------------------------------------------------------------------------------------

void PlayerBotMgr::LoadConfig()
{
	m_config.Reset();
	m_config.enabled = ConfigMgr::GetBoolDefault("PlayerBots.Enable", true);
	m_config.maxPerPlayer = uint32(ConfigMgr::GetIntDefault("PlayerBots.MaxPerPlayer", 9));
	m_config.maxTotal = uint32(ConfigMgr::GetIntDefault("PlayerBots.MaxTotal", 200));
	m_config.autoGear = ConfigMgr::GetBoolDefault("PlayerBots.AutoGear", true);
	m_config.gearMaxQuality = uint32(ConfigMgr::GetIntDefault("PlayerBots.Gear.MaxQuality", 4));
	m_config.gearMaxIlvl = uint32(ConfigMgr::GetIntDefault("PlayerBots.Gear.MaxItemLevel", 0));
	m_config.autoTalents = ConfigMgr::GetBoolDefault("PlayerBots.AutoTalents", true);
	m_config.cheatRestore = ConfigMgr::GetBoolDefault("PlayerBots.RestoreOutOfCombat", true);
	m_config.gearPvp = ConfigMgr::GetBoolDefault("PlayerBots.Gear.PvPForBattleBots", true);
	m_config.gearPvpSeason = ConfigMgr::GetStringDefault("PlayerBots.Gear.PvPSeasonName", "Cataclysmic Gladiator's");
	m_config.repairOnResurrect = ConfigMgr::GetBoolDefault("PlayerBots.RepairOnResurrect", true);
	m_config.combatManaCheat = ConfigMgr::GetBoolDefault("PlayerBots.CombatManaCheat", true);
	m_config.restoreDelaySec = uint32(ConfigMgr::GetIntDefault("PlayerBots.RestoreDelaySeconds", 8));
	m_config.reviveDelaySec = uint32(ConfigMgr::GetIntDefault("PlayerBots.ReviveDelaySeconds", 6));
	m_config.followMinDist = ConfigMgr::GetFloatDefault("PlayerBots.FollowMinDistance", 3.0f);
	m_config.followMaxDist = ConfigMgr::GetFloatDefault("PlayerBots.FollowMaxDistance", 6.0f);
	m_config.teleportDist = ConfigMgr::GetFloatDefault("PlayerBots.TeleportDistance", 55.0f);
	m_config.debug = ConfigMgr::GetBoolDefault("PlayerBots.Debug", false);
	m_config.battleBotsEnable = ConfigMgr::GetBoolDefault("PlayerBots.BattleBots.Enable", true);
	m_config.battlePermanent = ConfigMgr::GetBoolDefault("PlayerBots.Battle.Permanent", true);
	m_config.battlePerTeam = uint32(ConfigMgr::GetIntDefault("PlayerBots.Battle.PerTeam", 5));
	m_config.battleLevel = uint32(ConfigMgr::GetIntDefault("PlayerBots.Battle.Level", 85));
	m_config.battleStartDelaySec = uint32(ConfigMgr::GetIntDefault("PlayerBots.Battle.StartDelaySeconds", 60));
	m_config.battleIdleSec = uint32(ConfigMgr::GetIntDefault("PlayerBots.Battle.PauseSeconds", 20));
	m_config.battleQueueTimeoutSec = uint32(ConfigMgr::GetIntDefault("PlayerBots.Battle.QueueTimeoutSeconds", 300));
	m_config.battleActivities = ConfigMgr::GetStringDefault("PlayerBots.Battle.Activities", "RBG");
	m_config.arenaEnable = ConfigMgr::GetBoolDefault("PlayerBots.Arena.Enable", true);
	m_config.arenaPerTeam = uint32(ConfigMgr::GetIntDefault("PlayerBots.Arena.PerTeam", 5));
	m_config.arenaConvertRated = ConfigMgr::GetBoolDefault("PlayerBots.Arena.ConvertRated", true);
	m_config.odEnable = ConfigMgr::GetBoolDefault("PlayerBots.OnDemand.Enable", true);
	m_config.odBgWaitSec = uint32(ConfigMgr::GetIntDefault("PlayerBots.OnDemand.BattlegroundWaitSeconds", 15));
	m_config.odArenaSpawnSec = uint32(ConfigMgr::GetIntDefault("PlayerBots.OnDemand.ArenaSpawnSeconds", 0));
	m_config.odArenaJoinMs = uint32(ConfigMgr::GetIntDefault("PlayerBots.OnDemand.ArenaJoinDelayMs", 2500));
	m_config.lfgEnable = ConfigMgr::GetBoolDefault("PlayerBots.LFG.Enable", true);
	m_config.lfgWaitSec = uint32(ConfigMgr::GetIntDefault("PlayerBots.LFG.WaitSeconds", 30));
	m_config.lfrEnable = ConfigMgr::GetBoolDefault("PlayerBots.LFR.Enable", true);
	m_config.lfrWaitSec = uint32(ConfigMgr::GetIntDefault("PlayerBots.LFR.WaitSeconds", 1));
	m_config.lfrRaidSize = uint32(ConfigMgr::GetIntDefault("PlayerBots.LFR.RaidSize", 10));
	m_config.lfrGatherSec = uint32(ConfigMgr::GetIntDefault("PlayerBots.LFR.GatherTimeoutSeconds", 60));
	m_config.lfrTeleportDelaySec = uint32(ConfigMgr::GetIntDefault("PlayerBots.LFR.TeleportDelaySeconds", 3));
	m_config.lfrDifficulty = int32(ConfigMgr::GetIntDefault("PlayerBots.LFR.Difficulty", -1));
	m_config.lfrDismissSec = uint32(ConfigMgr::GetIntDefault("PlayerBots.LFR.DismissSeconds", 300));
	BotLog::Init(int(ConfigMgr::GetIntDefault("PlayerBots.Log.Level", 2)), ConfigMgr::GetStringDefault("PlayerBots.Log.File", "PlayerBots_BG.log"),
		uint32(ConfigMgr::GetIntDefault("PlayerBots.Log.SnapshotSeconds", 10)));
	m_config.odCmdWaitSec = uint32(ConfigMgr::GetIntDefault("PlayerBots.OnDemand.CommandWaitSeconds", 20));
	m_config.odMaxBotsPerTeam = uint32(ConfigMgr::GetIntDefault("PlayerBots.OnDemand.MaxBotsPerTeam", 20));
	m_config.arenaWaitSec = uint32(ConfigMgr::GetIntDefault("PlayerBots.Arena.WaitSeconds", 15));
	if (m_config.arenaPerTeam > 10) m_config.arenaPerTeam = 10;
	// the raid finder uses the party composition of FillParty: only 10 and 25 are defined; the wait has a floor so that the
	// core has finished processing the queue entry and a re-queue has time to dismiss the old bots
	m_config.lfrRaidSize = m_config.lfrRaidSize > 10 ? 25 : 10;
	if (m_config.lfrWaitSec < 1)
		m_config.lfrWaitSec = 1;
	if (m_config.lfrGatherSec < 10)
		m_config.lfrGatherSec = 10;
	if (m_config.lfrDifficulty > 3)
		m_config.lfrDifficulty = -1;
	if (m_config.lfrEnable && m_config.maxPerPlayer + 1 < m_config.lfrRaidSize)
		BOTLOG_ERROR("PlayerBots: LFR raid size %u needs PlayerBots.MaxPerPlayer >= %u (is %u): the raid will stay incomplete",
		m_config.lfrRaidSize, m_config.lfrRaidSize - 1, m_config.maxPerPlayer);
	if (m_config.battlePerTeam > 15)
		m_config.battlePerTeam = 15;
	if (m_config.battlePerTeam < 1)
		m_config.battlePerTeam = 1;
}

// --------------------------------------------------------------------------------------------
// Startup / orphan cleanup
// --------------------------------------------------------------------------------------------

void PlayerBotMgr::Load()
{
	LoadConfig();
	m_loaded = true;

	// Collect existing bot accounts
	QueryResult result = LoginDatabase.PQuery("SELECT id, username FROM account WHERE username LIKE '%s%%'", BOT_ACCOUNT_PREFIX);
	if (result)
	{
		do
		{
			Field* fields = result->Fetch();
			uint32 id = fields[0].GetUInt32();
			std::string name = fields[1].GetString();
			m_botAccounts.insert(id);
			m_freeAccounts.push_back(id);
			if (name.size() > 4)
			{
				uint32 num = uint32(atoi(name.c_str() + 4));
				if (num >= m_nextAccountNum)
					m_nextAccountNum = num + 1;
			}
		} while (result->NextRow());
	}

	CleanupOrphans();

	if (m_config.autoGear)
		PlayerBotSetup::BuildGearCache();

	BotClassData::Validate();
	BossTactics::Load();

	sLog->outInfo(LOG_FILTER_SERVER_LOADING, ">> PlayerBots: %u bot accounts known (enabled: %s)", uint32(m_botAccounts.size()), m_config.enabled ? "yes" : "no");
}

void PlayerBotMgr::CleanupOrphans()
{
	// Bot characters are temporary: whatever is left from a previous run (crash / hard stop) is deleted now.
	for (std::set<uint32>::const_iterator itr = m_botAccounts.begin(); itr != m_botAccounts.end(); ++itr)
	{
		QueryResult chars = CharacterDatabase.PQuery("SELECT guid FROM characters WHERE account = %u", *itr);
		if (!chars)
			continue;
		do
		{
			uint32 guid = (*chars)[0].GetUInt32();
			Player::DeleteFromDB(MAKE_NEW_GUID(guid, 0, HIGHGUID_PLAYER), *itr, true, true);
		} while (chars->NextRow());
	}
}

void PlayerBotMgr::Shutdown()
{
	for (std::map<uint32, PlayerBotEntry>::iterator itr = m_bots.begin(); itr != m_bots.end(); ++itr)
		DestroyEntry(itr->second);
	m_bots.clear();
}

// --------------------------------------------------------------------------------------------
// Accounts
// --------------------------------------------------------------------------------------------

uint32 PlayerBotMgr::AcquireAccount()
{
	// reuse a released account, but only once its old (expired) session has really left the world's session map
	for (size_t i = m_freeAccounts.size(); i > 0; --i)
	{
		uint32 id = m_freeAccounts[i - 1];
		if (!sWorld->FindSession(id))
		{
			m_freeAccounts.erase(m_freeAccounts.begin() + (i - 1));
			return id;
		}
	}

	// create a new dedicated account with a random password nobody knows.
	// The insert is executed synchronously: AccountMgr::CreateAccount queues it, so an immediate GetId() could return 0.
	for (int attempt = 0; attempt < 20; ++attempt)
	{
		char name[32];
		snprintf(name, sizeof(name), "%s%u", BOT_ACCOUNT_PREFIX, m_nextAccountNum++);
		if (uint32 existing = AccountMgr::GetId(name))
		{
			// left over from an earlier run / not tracked: adopt it if nobody uses it
			if (m_botAccounts.find(existing) == m_botAccounts.end() && !sWorld->FindSession(existing))
			{
				m_botAccounts.insert(existing);
				return existing;
			}
			continue;
		}

		std::string password;
		for (int i = 0; i < 24; ++i)
			password += char('a' + urand(0, 25));

		PreparedStatement* stmt = LoginDatabase.GetPreparedStatement(LOGIN_INS_ACCOUNT);
		stmt->setString(0, name);
		stmt->setString(1, AccountMgr::CalculateShaPassHash(name, password));
		LoginDatabase.DirectExecute(stmt);
		stmt = LoginDatabase.GetPreparedStatement(LOGIN_INS_REALM_CHARACTERS_INIT);
		LoginDatabase.DirectExecute(stmt);

		uint32 id = AccountMgr::GetId(name);
		if (id)
		{
			m_botAccounts.insert(id);
			return id;
		}
		BOTLOG_ERROR("PlayerBots: cannot create bot account %s", name);
	}
	return 0;
}

void PlayerBotMgr::ReleaseAccount(uint32 accountId)
{
	if (accountId && std::find(m_freeAccounts.begin(), m_freeAccounts.end(), accountId) == m_freeAccounts.end())
		m_freeAccounts.push_back(accountId);
}

// --------------------------------------------------------------------------------------------
// Names / classes / races
// --------------------------------------------------------------------------------------------

std::string PlayerBotMgr::GenerateName() const
{
	static char const* starts[] = { "Ka", "Mor", "Thal", "Bren", "Sil", "Dor", "Ran", "Vel", "Gor", "Ash", "Lor", "Fen", "Zan", "Tor", "Mal", "Ner", "Kel", "Dar", "Hal", "Jar", "Ol", "Eld", "Ur", "Ys", "Ven", "Cor", "Bal", "Rav" };
	static char const* mids[] = { "a", "e", "i", "o", "u", "an", "en", "ar", "or", "el", "in", "ra", "lo", "ve", "th", "ri" };
	static char const* ends[] = { "dor", "nis", "rin", "mar", "gar", "wen", "las", "dan", "tir", "lor", "vyn", "ros", "mus", "kar", "len", "nor", "ith", "oth", "ax", "ion" };

	for (int attempt = 0; attempt < 50; ++attempt)
	{
		std::string name = starts[urand(0, 27)];
		name += mids[urand(0, 15)];
		name += ends[urand(0, 19)];
		if (name.size() > 12)
			name.resize(12);
		if (!normalizePlayerName(name))
			continue;
		if (ObjectMgr::CheckPlayerName(name, true) != CHAR_NAME_SUCCESS)
			continue;
		if (sObjectMgr->GetPlayerGUIDByName(name))
			continue;
		if (sObjectMgr->IsReservedName(name))
			continue;
		return name;
	}
	return "";
}

uint8 PlayerBotMgr::ClassFromString(std::string const& str)
{
	std::string s = str;
	std::transform(s.begin(), s.end(), s.begin(), ::tolower);
	if (s == "warrior" || s == "war")                           return CLASS_WARRIOR;
	if (s == "paladin" || s == "pal")                           return CLASS_PALADIN;
	if (s == "hunter" || s == "hun")                            return CLASS_HUNTER;
	if (s == "rogue" || s == "rog")                             return CLASS_ROGUE;
	if (s == "priest" || s == "pri")                            return CLASS_PRIEST;
	if (s == "deathknight" || s == "dk" || s == "death_knight") return CLASS_DEATH_KNIGHT;
	if (s == "shaman" || s == "sham")                           return CLASS_SHAMAN;
	if (s == "mage")                                            return CLASS_MAGE;
	if (s == "warlock" || s == "lock")                          return CLASS_WARLOCK;
	if (s == "druid" || s == "dru")                             return CLASS_DRUID;
	return 0;
}

BotRole PlayerBotMgr::RoleFromString(std::string const& str)
{
	std::string s = str;
	std::transform(s.begin(), s.end(), s.begin(), ::tolower);
	if (s == "tank")                                            return BOT_ROLE_TANK;
	if (s == "heal" || s == "healer")                           return BOT_ROLE_HEALER;
	if (s == "melee" || s == "mdps" || s == "meleedps")         return BOT_ROLE_MELEE_DPS;
	if (s == "range" || s == "ranged" || s == "rdps" || s == "caster") return BOT_ROLE_RANGE_DPS;
	if (s == "dps")                                             return BOT_ROLE_AUTO;       // resolved per class
	if (s == "auto")                                            return BOT_ROLE_AUTO;
	return BOT_ROLE_INVALID;
}

char const* PlayerBotMgr::RoleName(BotRole role)
{
	switch (role)
	{
	case BOT_ROLE_TANK:      return "tank";
	case BOT_ROLE_HEALER:    return "healer";
	case BOT_ROLE_MELEE_DPS: return "melee dps";
	case BOT_ROLE_RANGE_DPS: return "ranged dps";
	default:                 return "auto";
	}
}

char const* PlayerBotMgr::ClassName(uint8 classId)
{
	switch (classId)
	{
	case CLASS_WARRIOR:      return "Warrior";
	case CLASS_PALADIN:      return "Paladin";
	case CLASS_HUNTER:       return "Hunter";
	case CLASS_ROGUE:        return "Rogue";
	case CLASS_PRIEST:       return "Priest";
	case CLASS_DEATH_KNIGHT: return "Death Knight";
	case CLASS_SHAMAN:       return "Shaman";
	case CLASS_MAGE:         return "Mage";
	case CLASS_WARLOCK:      return "Warlock";
	case CLASS_DRUID:        return "Druid";
	default:                 return "Unknown";
	}
}

uint8 PlayerBotMgr::RandomRaceFor(uint8 classId, uint32 team)
{
	static uint8 const races[] = { RACE_HUMAN, RACE_ORC, RACE_DWARF, RACE_NIGHTELF, RACE_UNDEAD_PLAYER, RACE_TAUREN, RACE_GNOME, RACE_TROLL,
		RACE_GOBLIN, RACE_BLOODELF, RACE_DRAENEI, RACE_WORGEN };
	std::vector<uint8> valid;
	for (size_t i = 0; i < sizeof(races) / sizeof(races[0]); ++i)
	{
		uint8 race = races[i];
		if (Player::TeamForRace(race) != team)
			continue;
		if (!sObjectMgr->GetPlayerInfo(race, classId))
			continue;
		valid.push_back(race);
	}
	if (valid.empty())
		return 0;
	return valid[urand(0, uint32(valid.size()) - 1)];
}

// --------------------------------------------------------------------------------------------
// Entries
// --------------------------------------------------------------------------------------------

PlayerBotEntry* PlayerBotMgr::FindEntry(uint32 guidLow)
{
	std::map<uint32, PlayerBotEntry>::iterator itr = m_bots.find(guidLow);
	return itr == m_bots.end() ? NULL : &itr->second;
}

PlayerBotEntry const* PlayerBotMgr::FindEntry(uint32 guidLow) const
{
	std::map<uint32, PlayerBotEntry>::const_iterator itr = m_bots.find(guidLow);
	return itr == m_bots.end() ? NULL : &itr->second;
}

bool PlayerBotMgr::IsBot(Player const* player) const
{
	return player && FindEntry(player->GetGUIDLow()) != NULL;
}

PlayerBotAI* PlayerBotMgr::GetAI(Player const* player) const
{
	if (!player)
		return NULL;
	PlayerBotEntry const* e = FindEntry(player->GetGUIDLow());
	return e ? e->ai : NULL;
}

uint32 PlayerBotMgr::CountBots(uint64 ownerGuid) const
{
	uint32 n = 0;
	for (std::map<uint32, PlayerBotEntry>::const_iterator itr = m_bots.begin(); itr != m_bots.end(); ++itr)
		if (itr->second.ownerGuid == ownerGuid && itr->second.state != BOT_STATE_REMOVING)
			++n;
	return n;
}

void PlayerBotMgr::GetOwnedBots(uint64 ownerGuid, std::vector<Player*>& out) const
{
	for (std::map<uint32, PlayerBotEntry>::const_iterator itr = m_bots.begin(); itr != m_bots.end(); ++itr)
	{
		PlayerBotEntry const& e = itr->second;
		if (e.ownerGuid != ownerGuid || e.state != BOT_STATE_ACTIVE || !e.session)
			continue;
		if (Player* p = e.session->GetPlayer())
			out.push_back(p);
	}
}

void PlayerBotMgr::GetAllBots(std::vector<Player*>& out) const
{
	for (std::map<uint32, PlayerBotEntry>::const_iterator itr = m_bots.begin(); itr != m_bots.end(); ++itr)
		if (itr->second.state == BOT_STATE_ACTIVE && itr->second.session)
			if (Player* p = itr->second.session->GetPlayer())
				out.push_back(p);
}

BotMarks PlayerBotMgr::GetMarks(uint64 ownerGuid) const
{
	std::map<uint64, BotMarks>::const_iterator itr = m_marks.find(ownerGuid);
	return itr == m_marks.end() ? BotMarks() : itr->second;
}

void PlayerBotMgr::SetCcMark(uint64 ownerGuid, int8 icon)    { m_marks[ownerGuid].cc = icon; }
void PlayerBotMgr::SetFocusMark(uint64 ownerGuid, int8 icon) { m_marks[ownerGuid].focus = icon; }

// --------------------------------------------------------------------------------------------
// Creating bots
// --------------------------------------------------------------------------------------------

std::string PlayerBotMgr::AddPartyBot(Player* owner, uint8 classId, uint8 race, uint8 level, BotRole role, int8 specIndex)
{
	if (!m_config.enabled)
		return "PlayerBots are disabled on this server (PlayerBots.Enable = 0).";
	if (!owner || !owner->IsInWorld())
		return "You must be in the world.";
	if (classId == 0 || classId >= MAX_CLASSES)
		return "Unknown class.";
	if (CountBots(owner->GetGUID()) >= m_config.maxPerPlayer)
		return "You reached the maximum number of bots for one player.";
	if (m_bots.size() >= m_config.maxTotal)
		return "The server reached the maximum number of bots.";

	uint8 maxLevel = uint8(sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL));
	if (level == 0)
		level = owner->getLevel();
	if (level > maxLevel)
		level = maxLevel;
	if (classId == CLASS_DEATH_KNIGHT && level < 55)
		level = 55;     // DKs below 55 have no usable kit in the default data

	if (race == 0)
		race = RandomRaceFor(classId, owner->GetTeam());
	else if (Player::TeamForRace(race) != owner->GetTeam() || !sObjectMgr->GetPlayerInfo(race, classId))
		return "That race/class combination is not available for your faction.";
	if (!race)
		return "No valid race found for that class.";

	if (role == BOT_ROLE_AUTO || role == BOT_ROLE_INVALID)
	{
		if (specIndex >= 0)
			role = PlayerBotSetup::RoleForSpec(classId, uint8(specIndex));
		else
			role = PlayerBotSetup::DefaultRoleForClass(classId);
	}

	uint32 accountId = AcquireAccount();
	if (!accountId)
		return "Could not allocate a bot account.";

	std::string name = GenerateName();
	if (name.empty())
	{
		ReleaseAccount(accountId);
		return "Could not generate a bot name.";
	}

	WorldSession* session = new WorldSession(accountId, NULL, SEC_PLAYER, 3, 0, LOCALE_enUS, 0, false);
	session->SetBot(true);
	sWorld->AddBotSession(session);

	uint8 gender = uint8(urand(0, 1));
	uint32 guidLow = session->BotCreateCharacter(name, race, classId, gender, 0, 0, uint8(urand(0, 3)), uint8(urand(0, 3)), 0);
	if (!guidLow)
	{
		session->ExpireBotSession();
		ReleaseAccount(accountId);
		return "Character creation failed (check the server log).";
	}

	PlayerBotEntry entry;
	entry.accountId = accountId;
	entry.guidLow = guidLow;
	entry.ownerGuid = owner->GetGUID();
	entry.ownerAccount = owner->GetSession()->GetAccountId();
	entry.session = session;
	entry.kind = BOT_KIND_PARTY;
	entry.state = BOT_STATE_LOGIN;
	if (m_lfgNext.active)
	{
		entry.lfgBot = true;
		entry.lfgDungeons = m_lfgNext.dungeons;
		entry.lfgRoles = m_lfgNext.roles;
		entry.odKey = m_lfgNext.key;
		m_lfgNext.active = false;
	}
	entry.classId = classId;
	entry.level = level;
	entry.role = role;
	entry.specIndex = specIndex;
	m_bots[guidLow] = entry;

	if (!session->BotLogin(guidLow))
	{
		DestroyEntry(m_bots[guidLow]);
		m_bots.erase(guidLow);
		return "Could not start the bot login.";
	}
	return "";
}

std::string PlayerBotMgr::CloneBot(Player* owner, Player* source)
{
	if (!source)
		return "No target selected.";
	// The clone has the source's class and level; role and spec derive from the source's current primary tree.
	uint8 spec = 0;
	uint32 tree = source->GetPrimaryTalentTree(source->GetActiveSpec());
	for (uint8 i = 0; i < PlayerBotSetup::SPEC_COUNT; ++i)
		if (PlayerBotSetup::GetTalentTab(source->getClass(), i) == tree)
			spec = i;

	BotRole role = PlayerBotSetup::RoleForSpec(source->getClass(), spec);
	if (PlayerBotAI* ai = GetAI(source))
		role = ai->GetRole();

	std::string err = AddPartyBot(owner, source->getClass(), 0, source->getLevel(), role, int8(spec));
	if (!err.empty())
		return err;

	// flag the newest entry of this owner as "clone of source": copied gear is applied in FinishLogin
	for (std::map<uint32, PlayerBotEntry>::reverse_iterator itr = m_bots.rbegin(); itr != m_bots.rend(); ++itr)
		if (itr->second.ownerGuid == owner->GetGUID())
		{
			// the source guid is remembered in the age field's upper range is not an option; use a side channel instead
			m_cloneSource[itr->first] = source->GetGUID();
			break;
		}
	return "";
}

namespace
{
	// role a (human) player fills, taken from the primary talent tree
	BotRole HumanRole(Player* p)
	{
		uint32 tree = p->GetPrimaryTalentTree(p->GetActiveSpec());
		for (uint8 i = 0; i < PlayerBotSetup::SPEC_COUNT; ++i)
			if (tree && PlayerBotSetup::GetTalentTab(p->getClass(), i) == tree)
				return PlayerBotSetup::RoleForSpec(p->getClass(), i);
		return PlayerBotSetup::DefaultRoleForClass(p->getClass());
	}

	struct FillChoice { uint8 cls; BotRole role; };

	FillChoice PickChoice(FillChoice const* list, size_t n, std::set<uint8>& seenClasses)
	{
		std::vector<FillChoice> fresh;
		for (size_t i = 0; i < n; ++i)
			if (seenClasses.find(list[i].cls) == seenClasses.end())
				fresh.push_back(list[i]);
		FillChoice c;
		if (!fresh.empty())
			c = fresh[urand(0, uint32(fresh.size()) - 1)];
		else
			c = list[urand(0, uint32(n) - 1)];
		seenClasses.insert(c.cls);
		return c;
	}
}

std::string PlayerBotMgr::FillParty(Player* owner, uint8 size, uint32& added, std::string& summary, std::map<uint32, BotRole> const* humanRoles)
{
	added = 0;
	summary.clear();
	if (!owner || !owner->IsInWorld())
		return "You must be in the world.";

	uint32 wantT, wantH, wantD;
	if (size <= 5)       { size = 5;  wantT = 1; wantH = 1; wantD = 3; }
	else if (size <= 10) { size = 10; wantT = 2; wantH = 2; wantD = 6; }
	else                 { size = 25; wantT = 2; wantH = 5; wantD = 18; }

	// who is already there: group members (humans by talent tree, bots by their role) plus bots that are still logging in
	uint32 haveT = 0, haveH = 0, haveD = 0;
	std::set<uint8> seenClasses;
	std::set<uint32> counted;
	std::vector<Player*> members;
	if (Group* grp = owner->GetGroup())
	{
		for (GroupReference* itr = grp->GetFirstMember(); itr != NULL; itr = itr->next())
			if (Player* m = itr->getSource())
				members.push_back(m);
	}
	else
		members.push_back(owner);

	for (size_t i = 0; i < members.size(); ++i)
	{
		Player* m = members[i];
		BotRole role;
		if (PlayerBotEntry const* e = FindEntry(m->GetGUIDLow()))
		{
			if (e->state == BOT_STATE_REMOVING)
				continue;
			role = e->role;
			counted.insert(m->GetGUIDLow());
		}
		else
		{
			role = HumanRole(m);
			if (humanRoles)
			{
				std::map<uint32, BotRole>::const_iterator hr = humanRoles->find(m->GetGUIDLow());
				if (hr != humanRoles->end())
					role = hr->second;
			}
		}
		seenClasses.insert(m->getClass());
		if (role == BOT_ROLE_TANK)        ++haveT;
		else if (role == BOT_ROLE_HEALER) ++haveH;
		else                              ++haveD;
	}
	for (std::map<uint32, PlayerBotEntry>::const_iterator itr = m_bots.begin(); itr != m_bots.end(); ++itr)
	{
		PlayerBotEntry const& e = itr->second;
		if (e.ownerGuid != owner->GetGUID() || e.state != BOT_STATE_LOGIN || counted.find(e.guidLow) != counted.end())
			continue;
		seenClasses.insert(e.classId);
		if (e.role == BOT_ROLE_TANK)        ++haveT;
		else if (e.role == BOT_ROLE_HEALER) ++haveH;
		else                                ++haveD;
	}

	uint32 total = haveT + haveH + haveD;
	if (total >= size)
	{
		summary = "Your group already has enough members.";
		return "";
	}

	// the owner's own role is part of the composition; surplus of a role is paid for by the others
	uint32 needT = wantT > haveT ? wantT - haveT : 0;
	uint32 needH = wantH > haveH ? wantH - haveH : 0;
	uint32 needD = wantD > haveD ? wantD - haveD : 0;
	uint32 missing = size - total;
	// never create more than the free slots (e.g. a group with two tanks already)
	while (needT + needH + needD > missing)
	{
		if (needD)      --needD;
		else if (needH) --needH;
		else            --needT;
	}
	while (needT + needH + needD < missing)
		++needD;

	static FillChoice const tanks[] = { { CLASS_WARRIOR, BOT_ROLE_TANK }, { CLASS_PALADIN, BOT_ROLE_TANK }, { CLASS_DEATH_KNIGHT, BOT_ROLE_TANK }, { CLASS_DRUID, BOT_ROLE_TANK } };
	static FillChoice const healers[] = { { CLASS_PRIEST, BOT_ROLE_HEALER }, { CLASS_PALADIN, BOT_ROLE_HEALER }, { CLASS_SHAMAN, BOT_ROLE_HEALER }, { CLASS_DRUID, BOT_ROLE_HEALER } };
	static FillChoice const dps[] = { { CLASS_MAGE, BOT_ROLE_AUTO }, { CLASS_WARLOCK, BOT_ROLE_AUTO }, { CLASS_HUNTER, BOT_ROLE_AUTO }, { CLASS_ROGUE, BOT_ROLE_AUTO },
	{ CLASS_DEATH_KNIGHT, BOT_ROLE_MELEE_DPS }, { CLASS_WARRIOR, BOT_ROLE_MELEE_DPS }, { CLASS_PALADIN, BOT_ROLE_MELEE_DPS },
	{ CLASS_SHAMAN, BOT_ROLE_RANGE_DPS }, { CLASS_DRUID, BOT_ROLE_RANGE_DPS }, { CLASS_PRIEST, BOT_ROLE_RANGE_DPS } };

	std::string firstError;
	char buf[96];
	for (uint32 pass = 0; pass < 3; ++pass)
	{
		uint32 n = pass == 0 ? needT : (pass == 1 ? needH : needD);
		for (uint32 i = 0; i < n; ++i)
		{
			FillChoice c = pass == 0 ? PickChoice(tanks, 4, seenClasses) : (pass == 1 ? PickChoice(healers, 4, seenClasses) : PickChoice(dps, 10, seenClasses));
			std::string err = AddPartyBot(owner, c.cls, 0, 0, c.role, -1);
			if (!err.empty())
			{
				if (firstError.empty())
					firstError = err;
				// the limit applies to everything that follows as well
				pass = 3;
				break;
			}
			++added;
		}
	}
	snprintf(buf, sizeof(buf), "Added %u bot(s) (tank %u, healer %u, dps %u wanted).", added, needT, needH, needD);
	summary = buf;
	return firstError;
}

std::string PlayerBotMgr::AddBattleBot(uint32 team, uint8 classId, uint8 level, BotRole role, uint32 bgTypeId, uint8 slot, bool permanent, uint8 pool, uint32 odKey)
{
	if (!m_config.enabled || !m_config.battleBotsEnable)
		return "Battle bots are disabled.";
	if (m_bots.size() >= m_config.maxTotal)
		return "The server reached the maximum number of bots.";

	uint8 race = RandomRaceFor(classId, team);
	if (!race)
		return "No valid race found.";
	if (role == BOT_ROLE_AUTO || role == BOT_ROLE_INVALID)
		role = PlayerBotSetup::DefaultRoleForClass(classId);

	uint32 accountId = AcquireAccount();
	if (!accountId)
		return "Could not allocate a bot account.";
	std::string name = GenerateName();
	if (name.empty())
	{
		ReleaseAccount(accountId);
		return "Could not generate a bot name.";
	}

	WorldSession* session = new WorldSession(accountId, NULL, SEC_PLAYER, 3, 0, LOCALE_enUS, 0, false);
	session->SetBot(true);
	sWorld->AddBotSession(session);

	uint32 guidLow = session->BotCreateCharacter(name, race, classId, uint8(urand(0, 1)), 0, 0, uint8(urand(0, 3)), uint8(urand(0, 3)), 0);
	if (!guidLow)
	{
		session->ExpireBotSession();
		ReleaseAccount(accountId);
		return "Character creation failed.";
	}

	PlayerBotEntry entry;
	entry.accountId = accountId;
	entry.guidLow = guidLow;
	entry.ownerGuid = 0;
	entry.session = session;
	entry.kind = BOT_KIND_BATTLE;
	entry.team = team;
	entry.slot = slot;
	entry.permanent = permanent;
	entry.pool = pool;
	entry.odKey = odKey;
	entry.state = BOT_STATE_LOGIN;
	entry.classId = classId;
	entry.level = level;
	entry.role = role;
	m_bots[guidLow] = entry;
	if (bgTypeId)
		m_pendingBg[guidLow] = bgTypeId;
	BotLog::Write(1, "BOT  ", "created battle bot %s guid %u: %s class %u role %u level %u slot %u pool %u permanent %u key 0x%08X bg %u (bots now %u)",
		name.c_str(), guidLow, team == ALLIANCE ? "Alliance" : "Horde", uint32(classId), uint32(role), uint32(level), uint32(slot), uint32(pool), uint32(permanent), odKey, bgTypeId, uint32(m_bots.size()));

	if (!session->BotLogin(guidLow))
	{
		DestroyEntry(m_bots[guidLow]);
		m_bots.erase(guidLow);
		m_pendingBg.erase(guidLow);
		return "Could not start the bot login.";
	}
	return "";
}

// --------------------------------------------------------------------------------------------
// Removing bots
// --------------------------------------------------------------------------------------------

bool PlayerBotMgr::RemoveBot(Player* bot)
{
	if (!bot)
		return false;
	PlayerBotEntry* e = FindEntry(bot->GetGUIDLow());
	if (!e || e->state == BOT_STATE_REMOVING)
		return false;
	e->state = BOT_STATE_REMOVING;      // actually destroyed on the next Update, never inside a handler
	return true;
}

uint32 PlayerBotMgr::RemoveAllBots(Player* owner)
{
	uint32 n = 0;
	for (std::map<uint32, PlayerBotEntry>::iterator itr = m_bots.begin(); itr != m_bots.end(); ++itr)
		if (itr->second.ownerGuid == owner->GetGUID() && itr->second.state != BOT_STATE_REMOVING)
		{
			itr->second.state = BOT_STATE_REMOVING;
			++n;
		}
	return n;
}

void PlayerBotMgr::DestroyEntry(PlayerBotEntry& entry)
{
	if (BotLog::On(1) && entry.session && entry.session->GetPlayer())
	{
		Player* lp = entry.session->GetPlayer();
		BotLog::Write(1, "BOT  ", "removed bot %s guid %u (kind %u pool %u key 0x%08X age %u s) map %u inBG %u",
			lp->GetName().c_str(), entry.guidLow, uint32(entry.kind), uint32(entry.pool), entry.odKey, entry.age / 1000, lp->GetMapId(), uint32(lp->InBattleground()));
	}
	if (entry.ai)
	{
		delete entry.ai;
		entry.ai = NULL;
	}

	if (entry.session)
	{
		if (entry.session->GetPlayer())
			entry.session->LogoutPlayer(false);         // bots are temporary, nothing to save
		entry.session->ExpireBotSession();
		entry.session = NULL;
	}

	Player::DeleteFromDB(MAKE_NEW_GUID(entry.guidLow, 0, HIGHGUID_PLAYER), entry.accountId, true, true);
	if (entry.pool == 2)
		CharacterDatabase.PExecute("DELETE FROM character_arena_1v1 WHERE guid = %u", entry.guidLow);
	ReleaseAccount(entry.accountId);
	m_cloneSource.erase(entry.guidLow);
}

// --------------------------------------------------------------------------------------------
// Update
// --------------------------------------------------------------------------------------------

Player* PlayerBotMgr::GetOwner(PlayerBotEntry const& entry, bool& ownerGone) const
{
	ownerGone = false;
	if (!entry.ownerGuid)
		return NULL;

	WorldSession* ownerSession = sWorld->FindSession(entry.ownerAccount);
	if (!ownerSession || ownerSession->IsBot())
	{
		ownerGone = true;
		return NULL;
	}
	Player* owner = ownerSession->GetPlayer();
	if (!owner)
	{
		// character select screen / logging out
		ownerGone = !ownerSession->PlayerLoading();
		return NULL;
	}
	if (owner->GetGUID() != entry.ownerGuid)
	{
		ownerGone = true;                    // owner switched character
		return NULL;
	}
	return owner;
}

void PlayerBotMgr::FinishLogin(PlayerBotEntry& entry)
{
	Player* bot = entry.session->GetPlayer();
	bool ownerGone = false;
	Player* owner = GetOwner(entry, ownerGone);

	if (entry.kind == BOT_KIND_PARTY)
	{
		if (!owner)
		{
			entry.state = BOT_STATE_REMOVING;
			return;
		}
		entry.ai = new PartyBotAI(bot, entry.ownerGuid, entry.role, entry.specIndex);
	}
	else
	{
		BattleBotAI* bai = new BattleBotAI(bot, entry.role, entry.specIndex);
		bai->SetSlot(entry.slot);
		std::map<uint32, uint32>::iterator pb = m_pendingBg.find(entry.guidLow);
		if (pb != m_pendingBg.end())
		{
			bai->SetPendingBattleground(pb->second);
			m_pendingBg.erase(pb);
		}
		entry.ai = bai;
	}

	// Character preparation (level, spells, talents, gear) - the AI knows the final role
	entry.ai->SetTargetLevel(entry.level);
	entry.ai->OnEnterWorld();

	// optional clone of an existing character's gear / talents
	std::map<uint32, uint64>::iterator cs = m_cloneSource.find(entry.guidLow);
	if (cs != m_cloneSource.end())
	{
		if (Player* src = ObjectAccessor::FindPlayer(cs->second))
			PlayerBotSetup::CopyGearAndSpec(src, bot);
		m_cloneSource.erase(cs);
	}
	PlayerBotSetup::FullRestore(bot);

	if (entry.kind == BOT_KIND_PARTY && entry.lfgBot)
	{
		// dungeon finder bot: alone in the queue like a player, the core forms the group and teleports everybody
		lfg::LfgDungeonSet dungeons(entry.lfgDungeons.begin(), entry.lfgDungeons.end());
		sLFGMgr->JoinLfg(bot, entry.lfgRoles, dungeons, "");
		++entry.lfgTries;
	}
	else if (entry.kind == BOT_KIND_PARTY && owner)
	{
		// join the owner's group (create one if needed)
		Group* group = owner->GetGroup();
		if (!group)
		{
			group = new Group;
			if (!group->Create(owner))
			{
				delete group;
				group = NULL;
			}
			else
				sGroupMgr->AddGroup(group);
		}
		if (group)
		{
			if (group->IsFull() && !group->isRaidGroup())
				group->ConvertToRaid();
			if (!group->IsFull())
				group->AddMember(bot);
		}

		// put the bot next to the owner
		float x, y, z;
		owner->GetClosePoint(x, y, z, bot->GetObjectSize(), 3.0f, frand(0.0f, 6.28f));
		bot->TeleportTo(owner->GetMapId(), x, y, z, owner->GetOrientation());
	}

	entry.state = BOT_STATE_ACTIVE;
}

void PlayerBotMgr::Update(uint32 diff)
{
	UpdateBattleSystem(diff);
	UpdateLfgAssist(diff);
	UpdateLfrAssist(diff);

	if (m_bots.empty())
		return;

	++m_tick;

	for (std::map<uint32, PlayerBotEntry>::iterator itr = m_bots.begin(); itr != m_bots.end();)
	{
		PlayerBotEntry& e = itr->second;
		e.age += diff;

		switch (e.state)
		{
		case BOT_STATE_LOGIN:
		{
			Player* p = e.session ? e.session->GetPlayer() : NULL;
			if (p && p->IsInWorld())
			{
				if (e.lfrDismiss)
					e.state = BOT_STATE_REMOVING;       // raid finder run ended while it was logging in: no group, no AI
				else
					FinishLogin(e);
			}
			else if (e.age > 60000)        // never came online
				e.state = BOT_STATE_REMOVING;
			break;
		}
		case BOT_STATE_ACTIVE:
		{
			Player* p = e.session ? e.session->GetPlayer() : NULL;
			if (!p)
			{
				e.state = BOT_STATE_REMOVING;
				break;
			}
			if (e.kind == BOT_KIND_PARTY)
			{
				bool ownerGone = false;
				GetOwner(e, ownerGone);
				if (ownerGone)
				{
					e.state = BOT_STATE_REMOVING;
					break;
				}
			}
			// A far teleport removes the player from the map (IsInWorld() == false) until the client acknowledges it,
			// and a bot has to send that acknowledgement itself - so the AI must keep running while teleporting.
			if (e.ai && (p->IsInWorld() || p->IsBeingTeleported()))
				e.ai->Update(diff);
			break;
		}
		default:
			break;
		}

		if (e.state == BOT_STATE_REMOVING)
		{
			DestroyEntry(e);
			m_bots.erase(itr++);
		}
		else
			++itr;
	}
}


// ------------------------------------------------------------------------------------------------
// Dungeon finder: real players queue; when nobody joined for lfgWaitSec seconds (the clock restarts with every new real player of
// the same dungeon selection) bots with the missing roles are created, queue alone and the core forms the group.
// ------------------------------------------------------------------------------------------------
namespace
{
	std::map<uint64, uint32> s_lfgSeen;         // real player -> clock of the moment he was first seen queued
	std::map<uint64, uint32> s_lfgAlone;        // dungeon finder bot -> ms without a real player of his group in the dungeon

	uint32 HashKey(std::string const& s)
	{
		uint32 h = 2166136261u;
		for (size_t i = 0; i < s.size(); ++i)
			h = (h ^ uint8(s[i])) * 16777619u;
		return h | 0x80000000u;
	}

	uint8 RoleBit(BotRole r)
	{
		if (r == BOT_ROLE_TANK)
			return lfg::PLAYER_ROLE_TANK;
		if (r == BOT_ROLE_HEALER)
			return lfg::PLAYER_ROLE_HEALER;
		return lfg::PLAYER_ROLE_DAMAGE;
	}

	// Is a raid in the selection of the queue (= "Join Raid Finder")? Gives the first raid of the selection (LFGDungeons.dbc id / map).
	bool RaidSelection(lfg::LfgDungeonSet const& ds, uint32& dungeonId, uint32& mapId)
	{
		std::vector<uint32> ids;
		for (lfg::LfgDungeonSet::const_iterator it = ds.begin(); it != ds.end(); ++it)
			ids.push_back(uint32(*it));
		return PlayerBotSetup::FindRaidDungeon(ids, dungeonId, mapId);
	}
}

void PlayerBotMgr::UpdateLfgAssist(uint32 diff)
{
	static uint32 s_acc = 0;
	s_acc += diff;
	if (s_acc < 1000)
		return;
	uint32 elapsed = s_acc;
	s_acc = 0;
	m_lfgClock += elapsed;
	if (!m_config.enabled || !m_config.lfgEnable)
		return;

	// ---- real players waiting in the queue ----
	std::map<uint32, std::vector<Player*> > byKey;       // key hash -> players
	std::map<uint32, std::vector<uint32> > keyDungeons;
	std::set<uint64> queuedNow;
	SessionMap const& sessions = sWorld->GetAllSessions();
	for (SessionMap::const_iterator it = sessions.begin(); it != sessions.end(); ++it)
	{
		WorldSession* s = it->second;
		if (!s || s->IsBot())
			continue;
		Player* p = s->GetPlayer();
		if (!p || !p->IsInWorld())
			continue;
		uint64 guid = p->GetGUID();
		if (sLFGMgr->GetState(guid) != lfg::LFG_STATE_QUEUED)
			continue;
		lfg::LfgDungeonSet const& ds = sLFGMgr->GetSelectedDungeons(guid);
		if (ds.empty())
			continue;
		{
			// a raid selection belongs to the raid finder (UpdateLfrAssist), not to the five player dungeon finder
			uint32 rd = 0, rm = 0;
			if (m_config.lfrEnable && RaidSelection(ds, rd, rm))
				continue;
		}
		queuedNow.insert(guid);
		if (s_lfgSeen.find(guid) == s_lfgSeen.end())
			s_lfgSeen[guid] = m_lfgClock;
		std::string key;
		char nb[16];
		for (lfg::LfgDungeonSet::const_iterator d = ds.begin(); d != ds.end(); ++d)
		{
			snprintf(nb, sizeof(nb), "%u,", *d);
			key += nb;
		}
		uint32 kh = HashKey(key);
		byKey[kh].push_back(p);
		if (keyDungeons.find(kh) == keyDungeons.end())
			keyDungeons[kh] = std::vector<uint32>(ds.begin(), ds.end());
	}
	for (std::map<uint64, uint32>::iterator it = s_lfgSeen.begin(); it != s_lfgSeen.end();)
	{
		if (queuedNow.find(it->first) == queuedNow.end())
			s_lfgSeen.erase(it++);
		else
			++it;
	}

	// ---- bots that exist per key ----
	std::map<uint32, std::vector<PlayerBotEntry*> > botsOfKey;
	for (std::map<uint32, PlayerBotEntry>::iterator it = m_bots.begin(); it != m_bots.end(); ++it)
		if (it->second.lfgBot && it->second.state != BOT_STATE_REMOVING)
			botsOfKey[it->second.odKey].push_back(&it->second);

	// ---- create missing bots ----
	for (std::map<uint32, std::vector<Player*> >::iterator ki = byKey.begin(); ki != byKey.end(); ++ki)
	{
		uint32 key = ki->first;
		std::vector<Player*>& all = ki->second;
		// the longest waiting player is the owner of the bots, only his faction counts
		Player* owner = all[0];
		for (size_t i = 1; i < all.size(); ++i)
			if (s_lfgSeen[all[i]->GetGUID()] < s_lfgSeen[owner->GetGUID()])
				owner = all[i];
		std::vector<Player*> same;
		uint32 lastJoin = 0;
		for (size_t i = 0; i < all.size(); ++i)
			if (all[i]->GetTeam() == owner->GetTeam())
			{
				same.push_back(all[i]);
				lastJoin = std::max(lastJoin, s_lfgSeen[all[i]->GetGUID()]);
			}
		if (same.size() >= 5)
			continue;
		if (m_lfgClock - lastJoin < m_config.lfgWaitSec * 1000)
			continue;

		// roles already covered (real players by their chosen roles, bots by their own)
		uint32 openT = 1, openH = 1, openD = 3;
		std::set<uint8> seenClasses;
		std::vector<std::pair<uint32, uint8> > realRoles;      // popcount, bits
		for (size_t i = 0; i < same.size(); ++i)
		{
			uint8 bits = sLFGMgr->GetRoles(same[i]->GetGUID()) & (lfg::PLAYER_ROLE_TANK | lfg::PLAYER_ROLE_HEALER | lfg::PLAYER_ROLE_DAMAGE);
			uint32 pc = ((bits & 2) ? 1 : 0) + ((bits & 4) ? 1 : 0) + ((bits & 8) ? 1 : 0);
			realRoles.push_back(std::make_pair(pc, bits));
			seenClasses.insert(same[i]->getClass());
		}
		std::sort(realRoles.begin(), realRoles.end());
		for (size_t i = 0; i < realRoles.size(); ++i)
		{
			uint8 bits = realRoles[i].second;
			if ((bits & lfg::PLAYER_ROLE_TANK) && openT)        --openT;
			else if ((bits & lfg::PLAYER_ROLE_HEALER) && openH) --openH;
			else if ((bits & lfg::PLAYER_ROLE_DAMAGE) && openD) --openD;
		}
		std::vector<PlayerBotEntry*>& have = botsOfKey[key];
		for (size_t i = 0; i < have.size(); ++i)
		{
			seenClasses.insert(have[i]->classId);
			if (have[i]->role == BOT_ROLE_TANK && openT)        --openT;
			else if (have[i]->role == BOT_ROLE_HEALER && openH) --openH;
			else if (openD)                                     --openD;
		}
		uint32 missing = openT + openH + openD;
		// never more than the free places of the group of five
		uint32 present = uint32(same.size() + have.size());
		if (present >= 5 || !missing)
			continue;
		while (openT + openH + openD > 5 - present)
		{
			if (openD)      --openD;
			else if (openH) --openH;
			else            --openT;
		}

		static FillChoice const tanks[] = { { CLASS_WARRIOR, BOT_ROLE_TANK }, { CLASS_PALADIN, BOT_ROLE_TANK }, { CLASS_DEATH_KNIGHT, BOT_ROLE_TANK }, { CLASS_DRUID, BOT_ROLE_TANK } };
		static FillChoice const healers[] = { { CLASS_PRIEST, BOT_ROLE_HEALER }, { CLASS_PALADIN, BOT_ROLE_HEALER }, { CLASS_SHAMAN, BOT_ROLE_HEALER }, { CLASS_DRUID, BOT_ROLE_HEALER } };
		static FillChoice const dps[] = { { CLASS_MAGE, BOT_ROLE_AUTO }, { CLASS_WARLOCK, BOT_ROLE_AUTO }, { CLASS_HUNTER, BOT_ROLE_AUTO }, { CLASS_ROGUE, BOT_ROLE_AUTO },
		{ CLASS_DEATH_KNIGHT, BOT_ROLE_MELEE_DPS }, { CLASS_WARRIOR, BOT_ROLE_MELEE_DPS }, { CLASS_PALADIN, BOT_ROLE_MELEE_DPS },
		{ CLASS_SHAMAN, BOT_ROLE_RANGE_DPS }, { CLASS_DRUID, BOT_ROLE_RANGE_DPS }, { CLASS_PRIEST, BOT_ROLE_RANGE_DPS } };
		BOTLOG_INFO("PlayerBots: dungeon finder: %u real player(s) waited %u s, creating bots (tank %u, healer %u, dps %u)",
			uint32(same.size()), m_config.lfgWaitSec, openT, openH, openD);
		for (uint32 pass = 0; pass < 3; ++pass)
		{
			uint32 n = pass == 0 ? openT : (pass == 1 ? openH : openD);
			for (uint32 i = 0; i < n; ++i)
			{
				FillChoice c = pass == 0 ? PickChoice(tanks, 4, seenClasses) : (pass == 1 ? PickChoice(healers, 4, seenClasses) : PickChoice(dps, 10, seenClasses));
				BotRole roleOfBot = c.role;
				if (pass == 2 && (roleOfBot == BOT_ROLE_AUTO || roleOfBot == BOT_ROLE_MELEE_DPS || roleOfBot == BOT_ROLE_RANGE_DPS))
					roleOfBot = c.role;
				m_lfgNext = LfgNext();
				m_lfgNext.active = true;
				m_lfgNext.dungeons = keyDungeons[key];
				m_lfgNext.roles = pass == 0 ? uint8(lfg::PLAYER_ROLE_TANK) : (pass == 1 ? uint8(lfg::PLAYER_ROLE_HEALER) : uint8(lfg::PLAYER_ROLE_DAMAGE));
				m_lfgNext.key = key;
				std::string err = AddPartyBot(owner, c.cls, 0, 0, c.role, -1);
				m_lfgNext = LfgNext();
				if (!err.empty())
				{
					BOTLOG_ERROR("PlayerBots: dungeon finder bot failed: %s", err.c_str());
					pass = 3;
					break;
				}
			}
		}
	}

	// ---- bookkeeping of the dungeon finder bots ----
	for (std::map<uint32, std::vector<PlayerBotEntry*> >::iterator bi = botsOfKey.begin(); bi != botsOfKey.end(); ++bi)
	{
		for (size_t i = 0; i < bi->second.size(); ++i)
		{
			PlayerBotEntry& e = *bi->second[i];
			if (e.state != BOT_STATE_ACTIVE)
				continue;
			Player* b = e.session ? e.session->GetPlayer() : NULL;
			if (!b)
				continue;
			// the real players left the dungeon / the group: the bots are removed completely
			if (e.lfgUsed && !b->IsBeingTeleported())
			{
				bool realAny = false, realHere = false;
				if (Group* g = b->GetGroup())
					for (GroupReference* gr = g->GetFirstMember(); gr != NULL; gr = gr->next())
					{
						Player* m = gr->getSource();
						if (!m || !m->GetSession() || m->GetSession()->IsBot())
							continue;
						realAny = true;
						if (!m->isAlive() || (m->IsInWorld() && m->GetMapId() == b->GetMapId() && m->GetInstanceId() == b->GetInstanceId()))
							realHere = true;        // a ghost may stand at the graveyard: still counts as in the dungeon
					}
				bool inDungeon = b->GetMap() && b->GetMap()->IsDungeon();
				bool alone = !realAny || (inDungeon && !realHere);
				if (alone)
				{
					uint32& t = s_lfgAlone[b->GetGUID()];
					t += elapsed;
					if (t >= 12000)
					{
						s_lfgAlone.erase(b->GetGUID());
						sLFGMgr->LeaveLfg(b->GetGUID());
						e.state = BOT_STATE_REMOVING;
						continue;
					}
				}
				else
					s_lfgAlone.erase(b->GetGUID());
			}
			lfg::LfgState st = sLFGMgr->GetState(b->GetGUID());
			if (st == lfg::LFG_STATE_PROPOSAL || st == lfg::LFG_STATE_DUNGEON || st == lfg::LFG_STATE_FINISHED_DUNGEON)
			{
				e.lfgUsed = true;
				e.odIdle = 0;
			}
			else if (st == lfg::LFG_STATE_QUEUED)
			{
				e.odIdle = 0;
				// nobody real waits for this selection any more, or it takes too long: the bot leaves the queue
				if (byKey.find(e.odKey) == byKey.end() || e.age > 25 * 60 * 1000)
				{
					sLFGMgr->LeaveLfg(b->GetGUID());
					e.state = BOT_STATE_REMOVING;
				}
			}
			else if (st == lfg::LFG_STATE_NONE)
			{
				e.odIdle += elapsed;
				if (e.lfgUsed)
				{
					// the dungeon is over / the group is gone
					if (e.odIdle >= 10000 && !b->GetGroup())
						e.state = BOT_STATE_REMOVING;
				}
				else if (e.odIdle >= 6000)
				{
					// the queue did not take the bot: try again, then give up
					e.odIdle = 0;
					if (e.lfgTries < 3 && byKey.find(e.odKey) != byKey.end())
					{
						lfg::LfgDungeonSet dungeons(e.lfgDungeons.begin(), e.lfgDungeons.end());
						sLFGMgr->JoinLfg(b, e.lfgRoles, dungeons, "");
						++e.lfgTries;
					}
					else
						e.state = BOT_STATE_REMOVING;
				}
			}
		}
	}
}


// ------------------------------------------------------------------------------------------------
// Raid finder
//
// "Join Raid Finder" of a real player (or of the leader of his group) does not depend on the matchmaking of the core:
//   1. the player is taken out of the core's queue and his group is turned into a raid (a group is created if he is alone)
//   2. the missing places are filled with bots (2 tanks, 2 healers, 6 damage dealers for a raid of 10; the role the player
//      chose in the raid finder window is counted as his own), the bots join the group as soon as they are online
//   3. when everybody is in the raid, the player and all bots are teleported together to the entrance of the raid
//   4. the bots follow / fight / heal like every party bot (PartyBotAI + boss tactics); they are dismissed when the raid is
//      disbanded, when the player logs out or stays out of the raid map for lfrDismissSec seconds, or when he queues again.
// ------------------------------------------------------------------------------------------------
namespace
{
	enum LfrStage
	{
		LFR_STAGE_GATHER = 0,     // bots are logging in / joining the raid group
		LFR_STAGE_TELEPORT = 1,     // raid complete, teleporting everybody to the entrance
		LFR_STAGE_INSIDE = 2      // teleport done, the bots stay as long as the player does
	};

	struct LfrRequest
	{
		Player* owner;
		uint32  dungeon;
		uint32  map;
	};

	std::map<uint64, uint32> s_lfrSeen;         // real player / group leader -> clock of the moment he was first seen queued
	std::map<uint64, uint32> s_lfrDiag;         // real player -> last logged LFG state + 1

	// role a real player fills in the raid: the talent role when he offered it in the raid finder window, else what he offered
	BotRole RoleFromLfgBits(Player* p, uint8 bits)
	{
		BotRole talent = HumanRole(p);
		if (!bits || (RoleBit(talent) & bits))
			return talent;
		if (bits & lfg::PLAYER_ROLE_TANK)
			return BOT_ROLE_TANK;
		if (bits & lfg::PLAYER_ROLE_HEALER)
			return BOT_ROLE_HEALER;
		return BOT_ROLE_RANGE_DPS;
	}

	// system message for every real player of the group (or for 'fallback' when the group has none / does not exist)
	void TellGroup(Group* grp, Player* fallback, char const* text)
	{
		bool any = false;
		if (grp)
			for (GroupReference* itr = grp->GetFirstMember(); itr != NULL; itr = itr->next())
			{
				Player* m = itr->getSource();
				if (m && m->GetSession() && !m->GetSession()->IsBot())
				{
					PlayerBotSetup::TellPlayer(m, text);
					any = true;
				}
			}
		if (!any && fallback && fallback->GetSession() && !fallback->GetSession()->IsBot())
			PlayerBotSetup::TellPlayer(fallback, text);
	}
}

uint32 PlayerBotMgr::RemoveRaidFinderBots(uint64 ownerGuid)
{
	uint32 n = 0;
	for (std::map<uint32, PlayerBotEntry>::iterator itr = m_bots.begin(); itr != m_bots.end(); ++itr)
	{
		PlayerBotEntry& e = itr->second;
		if (!e.lfrBot || e.ownerGuid != ownerGuid || e.state == BOT_STATE_REMOVING || e.lfrDismiss)
			continue;
		if (e.state == BOT_STATE_LOGIN)
			e.lfrDismiss = true;        // the character is still being loaded by the login queries: destroying the session now crashes the server
		else
			e.state = BOT_STATE_REMOVING;                   // destroyed in the next Update, never inside a handler
		++n;
	}
	return n;
}

// Takes the player out of the queue, builds the raid group and creates the missing bots. Returns an error text ("" = ok).
std::string PlayerBotMgr::StartRaidFinder(Player* owner, uint32 dungeonId, uint32 mapId)
{
	uint32 size = m_config.lfrRaidSize;
	Group* grp = owner->GetGroup();

	// the real players of the group and the role each of them chose in the raid finder window (read before the queue is left)
	std::vector<Player*> reals;
	std::map<uint32, BotRole> humanRoles;
	uint32 members = 1;
	if (grp)
	{
		members = 0;
		for (GroupReference* itr = grp->GetFirstMember(); itr != NULL; itr = itr->next())
		{
			Player* m = itr->getSource();
			if (!m)
				continue;
			++members;
			if (!IsBot(m))
				reals.push_back(m);
		}
	}
	else
		reals.push_back(owner);
	if (reals.empty())
		reals.push_back(owner);

	for (size_t i = 0; i < reals.size(); ++i)
	{
		uint8 bits = sLFGMgr->GetRoles(reals[i]->GetGUID()) & (lfg::PLAYER_ROLE_TANK | lfg::PLAYER_ROLE_HEALER | lfg::PLAYER_ROLE_DAMAGE);
		humanRoles[reals[i]->GetGUIDLow()] = RoleFromLfgBits(reals[i], bits);
	}
	// the core's queue is left: the raid finder is handled here from now on
	for (size_t i = 0; i < reals.size(); ++i)
		sLFGMgr->LeaveLfg(reals[i]->GetGUID());

	if (owner->InBattleground() || owner->InArena())
		return "You cannot use the raid finder inside a battleground or an arena.";
	if (members > size)
		return "Your group is larger than the raid.";

	// ---- the party becomes a raid ----
	if (!grp)
	{
		grp = new Group;
		if (!grp->Create(owner))
		{
			delete grp;
			return "Could not create a group.";
		}
		sGroupMgr->AddGroup(grp);
	}
	if (!grp->isRaidGroup())
		grp->ConvertToRaid();

	// raid difficulty: the group's one is handed to the members that join later, the present members get it now
	uint8 diff = m_config.lfrDifficulty >= 0 ? uint8(m_config.lfrDifficulty) : uint8(size > 10 ? 1 : 0);
	grp->SetRaidDifficulty(Difficulty(diff));
	for (GroupReference* itr = grp->GetFirstMember(); itr != NULL; itr = itr->next())
		if (Player* m = itr->getSource())
			m->SetRaidDifficulty(Difficulty(diff));

	// ---- the missing members are created as bots ----
	std::set<uint32> before;
	for (std::map<uint32, PlayerBotEntry>::const_iterator itr = m_bots.begin(); itr != m_bots.end(); ++itr)
		before.insert(itr->first);

	uint32 added = 0;
	std::string summary;
	std::string err = FillParty(owner, uint8(size), added, summary, &humanRoles);

	for (std::map<uint32, PlayerBotEntry>::iterator itr = m_bots.begin(); itr != m_bots.end(); ++itr)
		if (before.find(itr->first) == before.end() && itr->second.ownerGuid == owner->GetGUID() && itr->second.kind == BOT_KIND_PARTY)
			itr->second.lfrBot = true;

	if (!err.empty())
	{
		BOTLOG_ERROR("PlayerBots: raid finder: bot creation stopped: %s (%u created)", err.c_str(), added);
		if (!added && members < 2)
			return err;
	}

	LfrSession s;
	s.owner = owner->GetGUID();
	s.ownerAccount = owner->GetSession()->GetAccountId();
	s.dungeon = dungeonId;
	s.map = mapId;
	s.size = size;
	s.difficulty = diff;
	s.stage = LFR_STAGE_GATHER;
	m_lfr[s.owner] = s;

	BOTLOG_INFO("PlayerBots: raid finder: %s queued for dungeon %u (map %u), raid of %u, %u bot(s) created, difficulty %u",
		owner->GetName().c_str(), dungeonId, mapId, size, added, uint32(diff));

	char buf[160];
	snprintf(buf, sizeof(buf), "Raid Finder: %u bot(s) are joining your group to form a raid of %u. You will be teleported together.", added, size);
	TellGroup(grp, owner, buf);
	return "";
}

void PlayerBotMgr::UpdateLfrAssist(uint32 diff)
{
	static uint32 s_acc = 0;
	s_acc += diff;
	if (s_acc < 1000)
		return;
	uint32 elapsed = s_acc;
	s_acc = 0;
	m_lfrClock += elapsed;
	if (!m_config.enabled || !m_config.lfrEnable)
		return;

	// ---- real players waiting in the raid finder (a group queues through its leader) ----
	std::map<uint64, LfrRequest> requests;
	SessionMap const& sessions = sWorld->GetAllSessions();
	for (SessionMap::const_iterator it = sessions.begin(); it != sessions.end(); ++it)
	{
		WorldSession* s = it->second;
		if (!s || s->IsBot())
			continue;
		Player* p = s->GetPlayer();
		if (!p || !p->IsInWorld())
			continue;
		uint64 guid = p->GetGUID();
		// the core works on the queue entry in the states role check, queued and proposal: in all of them the raid finder
		// takes over (a raid proposal of the core would need the full 25 real characters and falls apart)
		lfg::LfgState lstate = sLFGMgr->GetState(guid);
		if (lstate != lfg::LFG_STATE_QUEUED && lstate != lfg::LFG_STATE_PROPOSAL && lstate != lfg::LFG_STATE_ROLECHECK)
		{
			s_lfrDiag.erase(guid);
			continue;
		}
		lfg::LfgDungeonSet const& ds = sLFGMgr->GetSelectedDungeons(guid);
		if (ds.empty())
			continue;
		uint32 dungeonId = 0, mapId = 0;
		bool isRaid = RaidSelection(ds, dungeonId, mapId);
		{
			// one log line per change of the state: shows what the player's queue contains and how it was judged
			uint32& last = s_lfrDiag[guid];
			if (last != uint32(lstate) + 1)
			{
				last = uint32(lstate) + 1;
				std::vector<uint32> ids(ds.begin(), ds.end());
				BOTLOG_INFO("PlayerBots: raid finder: %s is in the dungeon finder, state %u, selection: %u dungeon(s)-> %s",
					p->GetName().c_str(), uint32(lstate), uint32(ids.size()),
					isRaid ? "raid finder (bots take over)" : "no raid (dungeon finder)");
			}
		}
		if (!isRaid)
			continue;

		Player* owner = p;
		if (Group* g = p->GetGroup())
		{
			Player* leader = ObjectAccessor::FindPlayer(g->GetLeaderGUID());
			if (leader && leader->IsInWorld() && leader->GetSession() && !leader->GetSession()->IsBot())
				owner = leader;
		}
		uint64 og = owner->GetGUID();
		if (requests.find(og) != requests.end())
			continue;
		LfrRequest rq;
		rq.owner = owner;
		rq.dungeon = dungeonId;
		rq.map = mapId;
		requests[og] = rq;
	}
	for (std::map<uint64, uint32>::iterator it = s_lfrSeen.begin(); it != s_lfrSeen.end();)
	{
		if (requests.find(it->first) == requests.end())
			s_lfrSeen.erase(it++);
		else
			++it;
	}

	// ---- start (or restart) raid finder runs ----
	for (std::map<uint64, LfrRequest>::iterator ri = requests.begin(); ri != requests.end(); ++ri)
	{
		uint64 og = ri->first;
		LfrRequest& rq = ri->second;
		if (s_lfrSeen.find(og) == s_lfrSeen.end())
			s_lfrSeen[og] = m_lfrClock;

		std::map<uint64, LfrSession>::iterator si = m_lfr.find(og);
		if (si != m_lfr.end())
		{
			// still shown as queued although a run is going on: make sure the core's queue is left
			sLFGMgr->LeaveLfg(og);
			if (si->second.stage == LFR_STAGE_INSIDE && m_lfrClock - si->second.insideSince >= 20000)
			{
				// the player joined the raid finder again while the old raid still exists: new raid, new bots
				RemoveRaidFinderBots(og);
				m_lfr.erase(si);
				s_lfrSeen[og] = m_lfrClock;
				BOTLOG_INFO("PlayerBots: raid finder: %s queued again, the old raid bots are dismissed", rq.owner->GetName().c_str());
			}
			continue;
		}
		if (m_lfrClock - s_lfrSeen[og] < m_config.lfrWaitSec * 1000)
			continue;

		std::string err = StartRaidFinder(rq.owner, rq.dungeon, rq.map);
		s_lfrSeen.erase(og);
		if (!err.empty())
		{
			BOTLOG_ERROR("PlayerBots: raid finder for %s failed: %s", rq.owner->GetName().c_str(), err.c_str());
			std::string msg = "Raid Finder: " + err;
			TellGroup(rq.owner->GetGroup(), rq.owner, msg.c_str());
		}
	}

	// ---- running raid finder runs ----
	for (std::map<uint64, LfrSession>::iterator si = m_lfr.begin(); si != m_lfr.end();)
	{
		LfrSession& s = si->second;

		// the session, not ObjectAccessor::FindPlayer: a player in the middle of a far teleport is not "in world" for a moment
		WorldSession* ownerSession = sWorld->FindSession(s.ownerAccount);
		Player* owner = (ownerSession && !ownerSession->IsBot()) ? ownerSession->GetPlayer() : NULL;
		if (owner && owner->GetGUID() != s.owner)
			owner = NULL;                                   // switched character
		if (owner && (!owner->IsInWorld() || owner->IsBeingTeleported()))
		{
			++si;
			continue;
		}

		Group* grp = owner ? owner->GetGroup() : NULL;
		bool dismiss = false;
		char const* why = NULL;

		if (!owner)
			dismiss = true;                                 // logged out: PlayerBotMgr::Update removes the bots anyway
		else if (!grp)
		{
			dismiss = true;
			why = "Raid Finder: the raid was disbanded, the bots were dismissed.";
		}
		else if (s.stage != LFR_STAGE_GATHER && grp->GetMembersCount() < 2)
		{
			// only after the gathering: while the bots are logging in the raid consists of the owner alone
			dismiss = true;
			why = "Raid Finder: the raid was disbanded, the bots were dismissed.";
		}
		else
		{
			s.stageMs += elapsed;
			switch (s.stage)
			{
			case LFR_STAGE_GATHER:
			{
				uint32 pending = 0, living = 0;
				for (std::map<uint32, PlayerBotEntry>::iterator itr = m_bots.begin(); itr != m_bots.end(); ++itr)
				{
					PlayerBotEntry& e = itr->second;
					if (!e.lfrBot || e.ownerGuid != s.owner || e.state == BOT_STATE_REMOVING || e.lfrDismiss)
						continue;
					++living;
					if (e.state != BOT_STATE_ACTIVE)
					{
						++pending;
						continue;
					}
					Player* b = e.session ? e.session->GetPlayer() : NULL;
					if (!b || !grp->IsMember(b->GetGUID()))
						++pending;
				}
				if (living == 0 && grp->GetMembersCount() < 2)
				{
					// every bot failed to come online (bot limit, account / character creation error)
					dismiss = true;
					why = "Raid Finder: no bots could be created, the raid was cancelled.";
					break;
				}
				if (pending == 0 || s.stageMs >= m_config.lfrGatherSec * 1000)
				{
					s.stage = LFR_STAGE_TELEPORT;
					s.stageMs = 0;
					char buf[160];
					snprintf(buf, sizeof(buf), "Raid Finder: the raid is formed (%u of %u). Teleporting in %u seconds.",
						grp->GetMembersCount(), s.size, m_config.lfrTeleportDelaySec);
					TellGroup(grp, owner, buf);
					BOTLOG_INFO("PlayerBots: raid finder: %s raid formed, %u of %u members, %u bot(s) still missing",
						owner->GetName().c_str(), grp->GetMembersCount(), s.size, pending);
				}
				break;
			}
			case LFR_STAGE_TELEPORT:
			{
				if (s.stageMs < m_config.lfrTeleportDelaySec * 1000)
					break;
				// entrance: the areatrigger of the map, else the entrance position of the core's own dungeon finder
				uint32 tMap = s.map;
				float tX = 0.0f, tY = 0.0f, tZ = 0.0f, tO = 0.0f;
				bool haveEntrance = false;
				if (AreaTriggerStruct const* at = sObjectMgr->GetMapEntranceTrigger(s.map))
				{
					tMap = at->target_mapId;
					tX = at->target_X;
					tY = at->target_Y;
					tZ = at->target_Z;
					tO = at->target_Orientation;
					haveEntrance = true;
				}
				else
					haveEntrance = false; // This core version has no PlayerBotSetup::GetLfgEntrance fallback.
				if (!haveEntrance)
				{
					// the raid stays together: the player walks in, the bots follow him (PartyBotAI)
					BOTLOG_ERROR("PlayerBots: raid finder: no entrance known for map %u (areatrigger_teleport / lfg entrance position)", s.map);
					s.stage = LFR_STAGE_INSIDE;
					s.stageMs = 0;
					s.insideSince = m_lfrClock;
					s.awayMs = 0;
					TellGroup(grp, owner, "Raid Finder: the entrance of this raid is not known to the server, no teleport. Walk to the raid, the bots follow you.");
					break;
				}

				uint32 waiting = 0;
				for (GroupReference* itr = grp->GetFirstMember(); itr != NULL; itr = itr->next())
				{
					Player* m = itr->getSource();
					if (!m)
						continue;
					uint64 mg = m->GetGUID();
					if (s.teleported.find(mg) != s.teleported.end())
						continue;
					if (!m->IsInWorld() || m->IsBeingTeleported() || m->isInFlight())
					{
						++waiting;                      // try again in a second
						continue;
					}
					if (m->GetMapId() == tMap)
					{
						s.teleported.insert(mg);        // already there
						continue;
					}
					if (!m->isAlive())
					{
						// a dead bot revives and follows its owner by itself, a dead player has to do it himself
						s.teleported.insert(mg);
						continue;
					}
					if (m->TeleportTo(tMap, tX, tY, tZ, tO))
						s.teleported.insert(mg);
					else
						++waiting;
				}
				if (waiting == 0 || s.stageMs >= m_config.lfrTeleportDelaySec * 1000 + 30000)
				{
					s.stage = LFR_STAGE_INSIDE;
					s.stageMs = 0;
					s.insideSince = m_lfrClock;
					s.awayMs = 0;
					BOTLOG_INFO("PlayerBots: raid finder: %s and %u other member(s) teleported to map %u", owner->GetName().c_str(),
						uint32(s.teleported.size() ? s.teleported.size() - 1 : 0), tMap);
				}
				break;
			}
			default:
			{
				// inside: the bots stay while the player is in the raid; a visit outside (graveyard, repair) is tolerated
				if (owner->GetMapId() == s.map)
					s.awayMs = 0;
				else
					s.awayMs += elapsed;
				if (m_config.lfrDismissSec && s.awayMs >= m_config.lfrDismissSec * 1000)
				{
					dismiss = true;
					why = "Raid Finder: you left the raid, the bots were dismissed.";
				}
				break;
			}
			}
		}

		if (dismiss)
		{
			uint32 n = RemoveRaidFinderBots(s.owner);
			BOTLOG_INFO("PlayerBots: raid finder: run of guid %u ended, %u bot(s) dismissed", uint32(GUID_LOPART(s.owner)), n);
			if (owner && why)
				TellGroup(grp, owner, why);
			m_lfr.erase(si++);
		}
		else
			++si;
	}
}
