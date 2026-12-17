/*
* WoWSource434_V10 - Rated 1v1 Arena
*
* This uses the existing Cataclysm Arena Battleground implementations
* and the same Arena rating formulas as ArenaTeam, but keeps 1v1 rating
* in its own character-database table so 2v2/3v3 teams are never touched.
*/

#include "Arena1v1Mgr.h"

#include "ArenaTeam.h"
#include "Battleground.h"
#include "BattlegroundMgr.h"
#include "Chat.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "World.h"

#include <algorithm>

Arena1v1Mgr::Arena1v1Mgr()
{
}

Arena1v1Rating Arena1v1Mgr::LoadRating(uint64 guid) const
{
	Arena1v1Rating rating;
	rating.Rating = 0;
	rating.MatchmakerRating = 0;
	rating.WeekGames = 0;
	rating.WeekWins = 0;
	rating.SeasonGames = 0;
	rating.SeasonWins = 0;

	QueryResult result = CharacterDatabase.PQuery(
		"SELECT rating, mmr, week_games, week_wins, season_games, season_wins "
		"FROM character_arena_1v1 WHERE guid = %u",
		GUID_LOPART(guid));

	if (result)
	{
		Field* fields = result->Fetch();
		rating.Rating = fields[0].GetUInt32();
		rating.MatchmakerRating = fields[1].GetUInt32();
		rating.WeekGames = fields[2].GetUInt32();
		rating.WeekWins = fields[3].GetUInt32();
		rating.SeasonGames = fields[4].GetUInt32();
		rating.SeasonWins = fields[5].GetUInt32();
		return rating;
	}

	uint32 startRating = sWorld->getIntConfig(CONFIG_ARENA_START_PERSONAL_RATING);
	uint32 startMMR = sWorld->getIntConfig(CONFIG_ARENA_START_MATCHMAKER_RATING);

	rating.Rating = startRating ? startRating : 1000;
	rating.MatchmakerRating = startMMR ? startMMR : 1000;
	return rating;
}

void Arena1v1Mgr::SaveRating(uint64 guid, Arena1v1Rating const& rating) const
{
	CharacterDatabase.PExecute(
		"INSERT INTO character_arena_1v1 "
		"(guid, rating, mmr, week_games, week_wins, season_games, season_wins) "
		"VALUES (%u, %u, %u, %u, %u, %u, %u) "
		"ON DUPLICATE KEY UPDATE "
		"rating = VALUES(rating), mmr = VALUES(mmr), "
		"week_games = VALUES(week_games), week_wins = VALUES(week_wins), "
		"season_games = VALUES(season_games), season_wins = VALUES(season_wins)",
		GUID_LOPART(guid),
		rating.Rating,
		rating.MatchmakerRating,
		rating.WeekGames,
		rating.WeekWins,
		rating.SeasonGames,
		rating.SeasonWins);
}

Arena1v1Rating Arena1v1Mgr::GetRating(uint64 guid) const
{
	return LoadRating(guid);
}

bool Arena1v1Mgr::IsQueued(uint64 guid) const
{
	for (std::vector<Arena1v1QueueEntry>::const_iterator itr = _queue.begin(); itr != _queue.end(); ++itr)
		if (itr->Guid == guid)
			return true;

	return false;
}

uint32 Arena1v1Mgr::GetQueueSize() const
{
	return uint32(_queue.size());
}

void Arena1v1Mgr::PurgeOfflineEntries()
{
	_queue.erase(
		std::remove_if(_queue.begin(), _queue.end(),
		[](Arena1v1QueueEntry const& entry)
	{
		return ObjectAccessor::FindPlayer(entry.Guid) == NULL;
	}),
		_queue.end());
}

bool Arena1v1Mgr::Join(Player* player)
{
	if (!player)
		return false;

	PurgeOfflineEntries();

	uint64 guid = player->GetGUID();

	if (IsQueued(guid))
		return false;

	if (player->InBattleground())
		return false;

	if (player->InBattlegroundQueue())
		return false;

	if (player->duel)
		return false;

	PvPDifficultyEntry const* bracket = GetBattlegroundBracketByLevel(
		sBattlegroundMgr->GetBattlegroundTemplate(BATTLEGROUND_NA)->GetMapId(),
		player->getLevel());

	if (!bracket)
		return false;

	Arena1v1Rating rating = LoadRating(guid);

	Arena1v1QueueEntry entry;
	entry.Guid = guid;
	entry.BracketId = bracket->GetBracketId();
	entry.MatchmakerRating = rating.MatchmakerRating;
	entry.JoinTime = getMSTime();

	// Find the closest MMR in the same level bracket.
	std::vector<Arena1v1QueueEntry>::iterator best = _queue.end();
	uint32 bestDistance = 0xFFFFFFFF;

	for (std::vector<Arena1v1QueueEntry>::iterator itr = _queue.begin(); itr != _queue.end(); ++itr)
	{
		if (itr->BracketId != entry.BracketId)
			continue;

		uint32 distance = (itr->MatchmakerRating > entry.MatchmakerRating)
			? itr->MatchmakerRating - entry.MatchmakerRating
			: entry.MatchmakerRating - itr->MatchmakerRating;

		if (best == _queue.end() || distance < bestDistance)
		{
			best = itr;
			bestDistance = distance;
		}
	}

	if (best == _queue.end())
	{
		_queue.push_back(entry);
		return true;
	}

	Arena1v1QueueEntry opponent = *best;
	_queue.erase(best);

	if (!CreateMatch(opponent, entry))
	{
		// Put both players back if the arena instance could not be created.
		_queue.push_back(opponent);
		_queue.push_back(entry);
		return false;
	}

	return true;
}

bool Arena1v1Mgr::Leave(Player* player)
{
	if (!player)
		return false;

	uint64 guid = player->GetGUID();

	for (std::vector<Arena1v1QueueEntry>::iterator itr = _queue.begin(); itr != _queue.end(); ++itr)
	{
		if (itr->Guid == guid)
		{
			_queue.erase(itr);
			return true;
		}
	}

	if (player->InBattleground() && player->GetBattleground() &&
		player->GetBattleground()->isArena() &&
		player->GetBattleground()->isRated() &&
		player->GetBattleground()->GetArenaType() == 1)
	{
		player->LeaveBattleground();
		return true;
	}

	return false;
}

bool Arena1v1Mgr::CreateMatch(Arena1v1QueueEntry const& first, Arena1v1QueueEntry const& second)
{
	Player* player1 = ObjectAccessor::FindPlayer(first.Guid);
	Player* player2 = ObjectAccessor::FindPlayer(second.Guid);

	if (!player1 || !player2 || player1 == player2)
		return false;

	if (player1->InBattleground() || player2->InBattleground() ||
		player1->InBattlegroundQueue() || player2->InBattlegroundQueue())
		return false;

	PvPDifficultyEntry const* bracket = GetBattlegroundBracketById(
		sBattlegroundMgr->GetBattlegroundTemplate(BATTLEGROUND_NA)->GetMapId(),
		static_cast<BattlegroundBracketId>(first.BracketId));

	if (!bracket)
		return false;

	// BATTLEGROUND_AA selects one of the existing Arena maps
	// (Nagrand, Blade's Edge, Ruins, Dalaran, Ring of Valor, etc.)
	// and therefore uses the real Arena implementations of this Core.
	Battleground* arena = sBattlegroundMgr->CreateNewBattleground(
		BATTLEGROUND_AA, bracket, 1, true);

	if (!arena)
		return false;

	arena->SetMinPlayersPerTeam(1);
	arena->SetMaxPlayersPerTeam(1);
	arena->SetMinPlayers(2);
	arena->SetMaxPlayers(2);

	arena->SetArenaMatchmakerRating(ALLIANCE, first.MatchmakerRating);
	arena->SetArenaMatchmakerRating(HORDE, second.MatchmakerRating);

	_matches[arena->GetInstanceID()] = std::make_pair(first.Guid, second.Guid);

	// Keep the instance alive until both clients have completed the world-port.
	arena->IncreaseInvitedCount(ALLIANCE);
	arena->IncreaseInvitedCount(HORDE);
	arena->StartBattleground();

	// The existing Battleground movement/teleport path is reused.
	// The players are deliberately placed on opposite temporary Arena teams,
	// even if both characters belong to the same faction.
	Player* alliancePlayer = player1;
	Player* hordePlayer = player2;

	alliancePlayer->SetBattlegroundEntryPoint();
	hordePlayer->SetBattlegroundEntryPoint();

	alliancePlayer->AddBattlegroundQueueId(BATTLEGROUND_QUEUE_2v2);
	hordePlayer->AddBattlegroundQueueId(BATTLEGROUND_QUEUE_2v2);

	alliancePlayer->SetBattlegroundId(arena->GetInstanceID(), arena->GetTypeID());
	hordePlayer->SetBattlegroundId(arena->GetInstanceID(), arena->GetTypeID());

	alliancePlayer->SetBGTeam(ALLIANCE);
	hordePlayer->SetBGTeam(HORDE);

	alliancePlayer->SetInviteForBattlegroundQueueType(BATTLEGROUND_QUEUE_2v2, arena->GetInstanceID());
	hordePlayer->SetInviteForBattlegroundQueueType(BATTLEGROUND_QUEUE_2v2, arena->GetInstanceID());

	sBattlegroundMgr->SendToBattleground(alliancePlayer, arena->GetInstanceID(), arena->GetTypeID());
	sBattlegroundMgr->SendToBattleground(hordePlayer, arena->GetInstanceID(), arena->GetTypeID());

	alliancePlayer->GetSession()->SendNotification(
		"1v1 Rated Arena: match found! Your MMR: %u", first.MatchmakerRating);
	hordePlayer->GetSession()->SendNotification(
		"1v1 Rated Arena: match found! Your MMR: %u", second.MatchmakerRating);

	return true;
}

void Arena1v1Mgr::FinishMatch(Battleground* arena, uint32 winnerTeam)
{
	if (!arena || arena->GetArenaType() != 1)
		return;

	std::map<uint32, std::pair<uint64, uint64> >::iterator matchItr =
		_matches.find(arena->GetInstanceID());

	if (matchItr == _matches.end())
		return;

	uint64 allianceGuid = matchItr->second.first;
	uint64 hordeGuid = matchItr->second.second;
	_matches.erase(matchItr);

	if (winnerTeam != ALLIANCE && winnerTeam != HORDE)
	{
		Arena1v1Rating alliance = LoadRating(allianceGuid);
		Arena1v1Rating horde = LoadRating(hordeGuid);

		alliance.Rating = alliance.Rating > 12 ? alliance.Rating - 12 : 0;
		alliance.MatchmakerRating = alliance.MatchmakerRating > 12 ? alliance.MatchmakerRating - 12 : 0;
		horde.Rating = horde.Rating > 12 ? horde.Rating - 12 : 0;
		horde.MatchmakerRating = horde.MatchmakerRating > 12 ? horde.MatchmakerRating - 12 : 0;

		alliance.WeekGames++;
		alliance.SeasonGames++;
		horde.WeekGames++;
		horde.SeasonGames++;

		SaveRating(allianceGuid, alliance);
		SaveRating(hordeGuid, horde);
		return;
	}

	uint64 winnerGuid = (winnerTeam == ALLIANCE) ? allianceGuid : hordeGuid;
	uint64 loserGuid = (winnerTeam == ALLIANCE) ? hordeGuid : allianceGuid;

	Arena1v1Rating winner = LoadRating(winnerGuid);
	Arena1v1Rating loser = LoadRating(loserGuid);

	uint32 winnerOldRating = winner.Rating;
	uint32 loserOldRating = loser.Rating;
	uint32 winnerOldMMR = winner.MatchmakerRating;
	uint32 loserOldMMR = loser.MatchmakerRating;

	int32 winnerRatingChange = ArenaTeam::GetRatingMod(winnerOldRating, loserOldMMR, true);
	int32 loserRatingChange = ArenaTeam::GetRatingMod(loserOldRating, winnerOldMMR, false);

	int32 winnerMMRChange = ArenaTeam::GetMatchmakerRatingMod(winnerOldMMR, loserOldMMR, true);
	int32 loserMMRChange = ArenaTeam::GetMatchmakerRatingMod(loserOldMMR, winnerOldMMR, false);

	winner.Rating = (winnerRatingChange < 0 && uint32(-winnerRatingChange) > winner.Rating)
		? 0 : uint32(int32(winner.Rating) + winnerRatingChange);

	loser.Rating = (loserRatingChange < 0 && uint32(-loserRatingChange) > loser.Rating)
		? 0 : uint32(int32(loser.Rating) + loserRatingChange);

	winner.MatchmakerRating = (winnerMMRChange < 0 && uint32(-winnerMMRChange) > winner.MatchmakerRating)
		? 0 : uint32(int32(winner.MatchmakerRating) + winnerMMRChange);

	loser.MatchmakerRating = (loserMMRChange < 0 && uint32(-loserMMRChange) > loser.MatchmakerRating)
		? 0 : uint32(int32(loser.MatchmakerRating) + loserMMRChange);

	winner.WeekGames++;
	winner.SeasonGames++;
	winner.WeekWins++;
	winner.SeasonWins++;

	loser.WeekGames++;
	loser.SeasonGames++;

	SaveRating(winnerGuid, winner);
	SaveRating(loserGuid, loser);

	Player* winnerPlayer = ObjectAccessor::FindPlayer(winnerGuid);
	Player* loserPlayer = ObjectAccessor::FindPlayer(loserGuid);

	if (winnerPlayer)
	{
		winnerPlayer->ModifyCurrency(
			CURRENCY_TYPE_CONQUEST_META_ARENA,
			sWorld->getIntConfig(CONFIG_CURRENCY_CONQUEST_POINTS_ARENA_REWARD),
			true, true);

		winnerPlayer->UpdateAchievementCriteria(
			ACHIEVEMENT_CRITERIA_TYPE_WIN_ARENA, arena->GetMapId());

		winnerPlayer->UpdateAchievementCriteria(
			ACHIEVEMENT_CRITERIA_TYPE_WIN_RATED_ARENA,
			winner.Rating ? winner.Rating : 1);

		winnerPlayer->GetSession()->SendNotification(
			"1v1 Rated Arena: VICTORY! Rating: %u (+%d), MMR: %u, Conquest awarded.",
			winner.Rating, winnerRatingChange, winner.MatchmakerRating);
	}

	if (loserPlayer)
	{
		loserPlayer->ResetAchievementCriteria(
			ACHIEVEMENT_CRITERIA_TYPE_WIN_RATED_ARENA,
			ACHIEVEMENT_CRITERIA_CONDITION_NO_LOSE);

		loserPlayer->GetSession()->SendNotification(
			"1v1 Rated Arena: DEFEAT. Rating: %u (%d), MMR: %u.",
			loser.Rating, loserRatingChange, loser.MatchmakerRating);
	}

	sLog->outInfo(LOG_FILTER_ARENAS,
		"1v1 Rated Arena finished. Winner %u: %u -> %u (%+d), MMR %u -> %u (%+d). "
		"Loser %u: %u -> %u (%+d), MMR %u -> %u (%+d).",
		GUID_LOPART(winnerGuid), winnerOldRating, winner.Rating, winnerRatingChange,
		winnerOldMMR, winner.MatchmakerRating, winnerMMRChange,
		GUID_LOPART(loserGuid), loserOldRating, loser.Rating, loserRatingChange,
		loserOldMMR, loser.MatchmakerRating, loserMMRChange);
}

