#ifndef KEYSTONE_DEBUG_LOG_H
#define KEYSTONE_DEBUG_LOG_H

#include <stdio.h>
#include <stdarg.h>
#include <time.h>
#include <mutex>

// Temporary per-component diagnostics. Uses logs/ when available and falls
// back to the worldserver working directory if the logs folder is absent.
inline void KeystoneDebugLog(char const* component, char const* format, ...)
{
    static std::mutex logMutex;
    std::lock_guard<std::mutex> guard(logMutex);
    if (!component || !format)
        return;

    char fileName[128];
    snprintf(fileName, sizeof(fileName), "logs/keystone_%s.log", component);
    FILE* file = fopen(fileName, "ab");
    if (!file)
    {
        snprintf(fileName, sizeof(fileName), "keystone_%s.log", component);
        file = fopen(fileName, "ab");
    }
    if (!file)
        return;

    time_t now = time(NULL);
    struct tm timeInfo = {};
    struct tm* local = localtime(&now);
    if (local)
        timeInfo = *local;

    char timestamp[32];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", &timeInfo);
    fprintf(file, "[%s] ", timestamp);

    va_list args;
    va_start(args, format);
    vfprintf(file, format, args);
    va_end(args);

    fputc('\n', file);
    fflush(file);
    fclose(file);
}

#endif
