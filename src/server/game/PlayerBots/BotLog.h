/*
 * PlayerBots - report file of the battlegrounds and arenas.
 *
 * Everything the bots and the on-demand system do is written to one text file (default: PlayerBots_BG.log in the working
 * directory of the worldserver, see PlayerBots.Log.* in worldserver.conf). Send this file to the developer to see exactly what the
 * bots did: queues, bot creation, match start / end, deaths, orders, stuck / idle watchdog, and (level 2) a snapshot of the
 * decision of every bot every few seconds.
 *
 *   level 0 = off, 1 = events, 2 = events + snapshots of the bots, 3 = + every target change and movement decision
 */
#ifndef PLAYERBOTS_BOTLOG_H
#define PLAYERBOTS_BOTLOG_H

#include "Common.h"
#include "Log.h"
#include <string>

namespace BotLog
{
    void Init(int level, std::string const& file, uint32 snapshotSeconds);
    bool On(int level);
    uint32 SnapshotMs();
    void Write(int level, char const* category, char const* fmt, ...);
}

// existing server log lines of the module are mirrored into the report
#define BOTLOG_INFO(...)  do { sLog->outInfo(LOG_FILTER_GENERAL, __VA_ARGS__);  BotLog::Write(1, "INFO ", __VA_ARGS__); } while (0)
#define BOTLOG_ERROR(...) do { sLog->outError(LOG_FILTER_GENERAL, __VA_ARGS__); BotLog::Write(1, "ERROR", __VA_ARGS__); } while (0)

#endif
