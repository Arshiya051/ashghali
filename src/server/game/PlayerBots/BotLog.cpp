#include "BotLog.h"
#include "Timer.h"
#include <cstdio>
#include <cstdarg>
#include <ctime>
#include <string>

namespace
{
    int          s_level = 0;
    std::string  s_file;
    FILE*        s_fp = NULL;
    uint32       s_snapMs = 10000;
    uint32       s_bytes = 0;
    uint32       s_start = 0;

    void OpenFile()
    {
        if (s_fp)
            return;
        s_fp = fopen(s_file.c_str(), "ab");
        if (s_fp)
        {
            fseek(s_fp, 0, SEEK_END);
            long pos = ftell(s_fp);
            s_bytes = pos > 0 ? uint32(pos) : 0;
        }
    }
}

namespace BotLog
{
    void Init(int level, std::string const& file, uint32 snapshotSeconds)
    {
        s_level = level;
        s_file = file.empty() ? "PlayerBots_BG.log" : file;
        s_snapMs = (snapshotSeconds < 2 ? 2 : snapshotSeconds) * 1000;
        s_start = getMSTime();
        if (s_fp)
        {
            fclose(s_fp);
            s_fp = NULL;
        }
        if (s_level > 0)
        {
            OpenFile();
            if (s_fp)
            {
                time_t t = time(NULL);
                char tb[40];
                strftime(tb, sizeof(tb), "%Y-%m-%d %H:%M:%S", localtime(&t));
                fprintf(s_fp, "\n===== PlayerBots report started %s (level %d, snapshot every %u s) =====\n", tb, s_level, s_snapMs / 1000);
                fflush(s_fp);
            }
        }
    }

    bool On(int level)
    {
        return s_level >= level && s_level > 0;
    }

    uint32 SnapshotMs()
    {
        return s_snapMs;
    }

    void Write(int level, char const* category, char const* fmt, ...)
    {
        if (!On(level))
            return;
        OpenFile();
        if (!s_fp)
            return;
        char body[1400];
        va_list ap;
        va_start(ap, fmt);
        vsnprintf(body, sizeof(body), fmt, ap);
        va_end(ap);
        body[sizeof(body) - 1] = 0;

        time_t t = time(NULL);
        char tb[16];
        strftime(tb, sizeof(tb), "%H:%M:%S", localtime(&t));
        int n = fprintf(s_fp, "%s [%s] %s\n", tb, category, body);
        if (n > 0)
            s_bytes += uint32(n);
        fflush(s_fp);
        if (s_bytes > 40u * 1024u * 1024u)
        {
            // the report is cut at 40 MB: the old file is kept as .old
            fclose(s_fp);
            s_fp = NULL;
            std::string old = s_file + ".old";
            remove(old.c_str());
            rename(s_file.c_str(), old.c_str());
            s_bytes = 0;
            OpenFile();
        }
    }
}
