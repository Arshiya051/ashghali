#ifndef WOE_DEBUGLOG_H
#define WOE_DEBUGLOG_H

// ---------------------------------------------------------------------------------------------
//  Well of Eternity - debug log
//  Every boss / add / escort NPC / crystal / the instance reports what it does into ONE file:
//      Logs/WellOfEternity.log   (falls back to WellOfEternity.log in the worldserver folder)
//  Lines look like:
//      2026-12-08 21:14:03 [t=1234567] Peroth'arn [55085/254679] hp=100% pos=(3335.4 -4891.7 181.1) combat | EVENT 3
//  Send that file after a run.  Delete it before a new test to keep it small.
//  Set WOE_DEBUG_LOG to 0 to compile ALL logging out again (the macros then become the plain calls).
// ---------------------------------------------------------------------------------------------
#define WOE_DEBUG_LOG 1

#if WOE_DEBUG_LOG

#include <cstdio>
#include <cstdarg>
#include <ctime>
#include <string>

#ifdef _MSC_VER
#define woe_vsnprintf _vsnprintf
#if _MSC_VER < 1900
#define woe_snprintf _snprintf
#else
#define woe_snprintf snprintf
#endif
#else
#define woe_vsnprintf vsnprintf
#define woe_snprintf snprintf
#endif

// GetName() returns a std::string on some cores and a const char* on others: both work with WoeStr()
inline const char* WoeStr(const char* s) { return s ? s : ""; }
inline const char* WoeStr(const std::string& s) { return s.c_str(); }

inline void WoeLogWrite(const char* who, const char* text)
{
    char stamp[32];
    time_t now = time(NULL);
    struct tm* lt = localtime(&now);
    if (lt)
        strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", lt);
    else
        stamp[0] = '\0';

    char line[1800];
    woe_snprintf(line, sizeof(line), "%s [t=%u] %s | %s\n", stamp, (unsigned)getMSTime(), who, text);

    // one fputs per line: the C runtime locks the stream, so lines of different map threads never mix
    FILE* f = fopen("Logs/WellOfEternity.log", "a");
    if (!f)
        f = fopen("WellOfEternity.log", "a");
    if (f)
    {
        fputs(line, f);
        fclose(f);
    }
}

inline void WoeLogMsg(const char* who, const char* fmt, ...)
{
    char text[1200];
    va_list args;
    va_start(args, fmt);
    woe_vsnprintf(text, sizeof(text) - 1, fmt, args);
    va_end(args);
    text[sizeof(text) - 1] = '\0';
    WoeLogWrite(who, text);
}

inline void WoeLogC(Creature* c, const char* fmt, ...)
{
    char text[1200];
    va_list args;
    va_start(args, fmt);
    woe_vsnprintf(text, sizeof(text) - 1, fmt, args);
    va_end(args);
    text[sizeof(text) - 1] = '\0';

    char who[300];
    if (c)
    {
        uint32 maxHp = c->GetMaxHealth();
        uint32 pct = maxHp ? (uint32)(100.0f * c->GetHealth() / maxHp) : 0;
        woe_snprintf(who, sizeof(who), "%s [%u/%u] hp=%u%% pos=(%.1f %.1f %.1f)%s%s", WoeStr(c->GetName()), c->GetEntry(), c->GetGUIDLow(),
            pct, c->GetPositionX(), c->GetPositionY(), c->GetPositionZ(),
            c->isInCombat() ? " combat" : "", c->isAlive() ? "" : " DEAD");
    }
    else
        woe_snprintf(who, sizeof(who), "(null creature)");

    WoeLogWrite(who, text);
}

inline void WoeLogG(GameObject* go, const char* fmt, ...)
{
    char text[1200];
    va_list args;
    va_start(args, fmt);
    woe_vsnprintf(text, sizeof(text) - 1, fmt, args);
    va_end(args);
    text[sizeof(text) - 1] = '\0';

    char who[300];
    if (go)
        woe_snprintf(who, sizeof(who), "GO %s [%u/%u] phase=%u pos=(%.1f %.1f %.1f)", WoeStr(go->GetName()), go->GetEntry(), go->GetGUIDLow(),
            go->GetPhaseMask(), go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
    else
        woe_snprintf(who, sizeof(who), "(null gameobject)");

    WoeLogWrite(who, text);
}

#define WOE_LOG(c, ...)         WoeLogC((c), __VA_ARGS__)
#define WOE_LOGG(go, ...)       WoeLogG((go), __VA_ARGS__)
#define WOE_LOGI(...)           WoeLogMsg("INSTANCE", __VA_ARGS__)

// speech and casts of the AI itself (the arguments are logged as written in the script)
#define WOE_TALK(id)            do { uint32 woeTalkId_ = (id); WOE_LOG(me, "TALK group=%u", woeTalkId_); Talk(woeTalkId_); } while (0)
#define WOE_TALK_TO(ptr, id)    do { uint32 woeTalkId_ = (id); WOE_LOG((ptr), "TALK group=%u", woeTalkId_); (ptr)->AI()->Talk(woeTalkId_); } while (0)
#define WOE_DOCAST(...)         do { WOE_LOG(me, "CAST %s", #__VA_ARGS__); DoCast(__VA_ARGS__); } while (0)
#define WOE_DOCASTAOE(...)      do { WOE_LOG(me, "CASTAOE %s", #__VA_ARGS__); DoCastAOE(__VA_ARGS__); } while (0)
#define WOE_DOCASTVICTIM(...)   do { WOE_LOG(me, "CASTVICTIM %s", #__VA_ARGS__); DoCastVictim(__VA_ARGS__); } while (0)

#else // logging compiled out

#include <string>
inline const char* WoeStr(const char* s) { return s ? s : ""; }
inline const char* WoeStr(const std::string& s) { return s.c_str(); }

#define WOE_LOG(c, ...)         do { } while (0)
#define WOE_LOGG(go, ...)       do { } while (0)
#define WOE_LOGI(...)           do { } while (0)
#define WOE_TALK(id)            Talk(id)
#define WOE_TALK_TO(ptr, id)    (ptr)->AI()->Talk(id)
#define WOE_DOCAST(...)         DoCast(__VA_ARGS__)
#define WOE_DOCASTAOE(...)      DoCastAOE(__VA_ARGS__)
#define WOE_DOCASTVICTIM(...)   DoCastVictim(__VA_ARGS__)

#endif

#endif
