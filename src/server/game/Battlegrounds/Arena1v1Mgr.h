/*
 * WoWSource434_V10 - Rated 1v1 Arena
 */
#ifndef ARENA_1V1_MGR_H
#define ARENA_1V1_MGR_H

#include "Common.h"
#include "SharedDefines.h"
#include <ace/Singleton.h>
#include <map>
#include <utility>
#include <vector>

class Battleground;
class Player;

struct Arena1v1Rating
{
    uint32 Rating;
    uint32 MatchmakerRating;
    uint32 WeekGames;
    uint32 WeekWins;
    uint32 SeasonGames;
    uint32 SeasonWins;
};

struct Arena1v1QueueEntry
{
    uint64 Guid;
    uint32 BracketId;
    uint32 MatchmakerRating;
    uint32 JoinTime;
};

class Arena1v1Mgr
{
    friend class ACE_Singleton<Arena1v1Mgr, ACE_Null_Mutex>;

    Arena1v1Mgr();

public:
    bool Join(Player* player);
    bool Leave(Player* player);
    bool IsQueued(uint64 guid) const;
    uint32 GetQueueSize() const;

    Arena1v1Rating GetRating(uint64 guid) const;

    // Called by Battleground::EndBattleground for arenaType == 1.
    void FinishMatch(Battleground* arena, uint32 winnerTeam);

private:
    Arena1v1Rating LoadRating(uint64 guid) const;
    void SaveRating(uint64 guid, Arena1v1Rating const& rating) const;
    void PurgeOfflineEntries();

    bool CreateMatch(Arena1v1QueueEntry const& first, Arena1v1QueueEntry const& second);

    std::vector<Arena1v1QueueEntry> _queue;
    std::map<uint32, std::pair<uint64, uint64> > _matches;
};

#define sArena1v1Mgr ACE_Singleton<Arena1v1Mgr, ACE_Null_Mutex>::instance()

#endif
