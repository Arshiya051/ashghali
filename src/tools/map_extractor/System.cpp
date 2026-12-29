/*
 * Copyright (C) 2013-2015 DeathCore <http://www.noffearrdeathproject.net/>
 * Copyright (C) 2005-2011 MaNGOS <http://getmangos.com/>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#define _CRT_SECURE_NO_DEPRECATE

#include <stdio.h>
#include <string>
#include <vector>
#include <deque>
#include <list>
#include <cerrno>
#include <stdarg.h>
#include <map>
#include <set>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <cstdio>

#ifdef _WIN32
#include "direct.h"
#else
#include <sys/stat.h>
#include <unistd.h>
#ifndef ERROR_PATH_NOT_FOUND
#define ERROR_PATH_NOT_FOUND ERROR_FILE_NOT_FOUND
#endif
#ifndef ERROR_HANDLE_EOF
#define ERROR_HANDLE_EOF 38
#endif
#endif

#include "StormLib.h"
#include "dbcfile.h"

#include "adt.h"
#include "wdt.h"
#include <fcntl.h>

#if defined( __GNUC__ )
    #define _open   open
    #define _close close
    #ifndef O_BINARY
        #define O_BINARY 0
    #endif
#else
    #include <io.h>
#endif

#ifdef O_LARGEFILE
    #define OPEN_FLAGS (O_RDONLY | O_BINARY | O_LARGEFILE)
#else
    #define OPEN_FLAGS (O_RDONLY | O_BINARY)
#endif

HANDLE WorldMpq = NULL;
HANDLE LocaleMpq = NULL;

// ---- diagnostics shared by the whole tool ----
std::vector<std::string> g_report;          // everything important, also written to extract_report.txt
std::vector<std::string> g_localeSources;   // locale archives that were loaded (base + patches), used to enumerate DBCs
std::vector<std::string> g_dbcExtraSources; // optional extra locale archives (expansionN-locale-xxXX.MPQ) searched for DBCs
std::vector<std::string> g_missingRequired; // required archives that could not be loaded
bool   g_lastLoadIncomplete = false;
bool   CONF_ignoreMissing   = false;        // -I : continue even if required patch archives are missing
uint32 g_dbcInvalid         = 0;
uint32 g_mapVerifyFailures  = 0;

// snprintf exists only in VS2015+ (and as _snprintf elsewhere); this works with every compiler and always terminates the string
static int PortableSnprintf(char* buf, size_t size, char const* fmt, ...)
{
    if (!buf || !size)
        return -1;
    va_list ap;
    va_start(ap, fmt);
#if defined(_MSC_VER) && _MSC_VER < 1900
    int r = _vsnprintf(buf, size, fmt, ap);
#else
    int r = vsnprintf(buf, size, fmt, ap);
#endif
    va_end(ap);
    buf[size - 1] = '\0';
    return r;
}

// print AND remember a line for the report file
static void ReportF(char const* fmt, ...)
{
    char line[2048];
    va_list ap;
    va_start(ap, fmt);
#if defined(_MSC_VER) && _MSC_VER < 1900
    _vsnprintf(line, sizeof(line), fmt, ap);
#else
    vsnprintf(line, sizeof(line), fmt, ap);
#endif
    va_end(ap);
    line[sizeof(line) - 1] = '\0';
    printf("%s\n", line);
    g_report.push_back(line);
}

static bool DiskFileExists(char const* path)
{
    FILE* f = fopen(path, "rb");
    if (!f)
        return false;
    fclose(f);
    return true;
}

static std::string LowerStr(std::string s)
{
    for (size_t i = 0; i < s.size(); ++i)
        if (s[i] >= 'A' && s[i] <= 'Z')
            s[i] = (char)(s[i] - 'A' + 'a');
    return s;
}

typedef struct
{
    char name[64];
    uint32 id;
} map_id;

map_id *map_ids;
uint16 *areas;
uint16 *LiqType;
char output_path[1024] = ".";
char input_path[1024] = ".";
uint32 g_extractErrors = 0;     // anything that makes the output incomplete
uint32 g_extractWarnings = 0;   // harmless oddities (e.g. ADT listed in WDT but absent from client)
uint32 maxAreaId = 0;
uint32 maxLiqTypeId = 0;
std::vector<uint32> CONF_mapFilter;   // -m: extract only these map ids (empty = all)

// **************************************************
// Extractor options
// **************************************************
enum Extract
{
    EXTRACT_MAP = 1,
    EXTRACT_DBC = 2
};

// Select data for extract
int   CONF_extract = EXTRACT_MAP | EXTRACT_DBC;

// This option allow limit minimum height to some value (Allow save some memory)
bool  CONF_allow_height_limit = true;
float CONF_use_minHeight = -2000.0f;

// This option allow use float to int conversion
bool  CONF_allow_float_to_int   = true;
float CONF_float_to_int8_limit  = 2.0f;      // Max accuracy = val/256
float CONF_float_to_int16_limit = 2048.0f;   // Max accuracy = val/65536
float CONF_flat_height_delta_limit = 0.005f; // If max - min less this value - surface is flat
float CONF_flat_liquid_delta_limit = 0.001f; // If max - min less this value - liquid surface is flat

uint32 CONF_TargetBuild = 15595;              // 4.3.4.15595

// List MPQ for extract maps from
char const* CONF_mpq_list[]=
{
    "world.MPQ",
    "art.MPQ",
    "expansion1.MPQ",
    "expansion2.MPQ",
    "expansion3.MPQ",
    "world2.MPQ",       // 4.3.2+ - newest base content, must override the expansion archives
};

uint32 const Builds[] = {13164, 13205, 13287, 13329, 13596, 13623, 13914, 14007, 14333, 14480, 14545, 15005, 15050, 15211, 15354, 15595, 0};
#define LAST_DBC_IN_DATA_BUILD 13623    // after this build mpqs with dbc are back to locale folder
#define NEW_BASE_SET_BUILD  15211

// Extra patch archives that sit ON TOP of the official 4.3.4.15595 chain (e.g. Data/wow-update-base-15601.MPQ).
// They are always applied last (highest priority), are never required, and are loaded no matter what the
// target build is. Disable them with -X if the output looks wrong. Add more build numbers here if needed.
uint32 const ExtraBuilds[] = {15601, 0};
bool CONF_useExtraPatches = true;

char const* Locales[] =
{
    "enGB", "enUS",
    "deDE", "esES",
    "frFR", "koKR",
    "zhCN", "zhTW",
    "enCN", "enTW",
    "esMX", "ruRU"
};

TCHAR const* LocalesT[] =
{
    _T("enGB"), _T("enUS"),
    _T("deDE"), _T("esES"),
    _T("frFR"), _T("koKR"),
    _T("zhCN"), _T("zhTW"),
    _T("enCN"), _T("enTW"),
    _T("esMX"), _T("ruRU"),
};

#define LOCALES_COUNT 12

static void MakeOneDir(std::string const& p)
{
    if (p.empty())
        return;
#ifdef _WIN32
    _mkdir(p.c_str());
#else
    mkdir(p.c_str(), S_IRWXU | S_IRWXG | S_IRWXO); // 0777, EEXIST is fine
#endif
}

// Creates every missing component of the path ("a/b/c/" works even if "a" does not exist yet)
void CreateDir(std::string const& path)
{
    std::string cur;
    for (size_t i = 0; i < path.size(); ++i)
    {
        char c = path[i];
        if ((c == '/' || c == '\\') && !cur.empty() && cur[cur.size() - 1] != ':')
            MakeOneDir(cur);
        cur += c;
    }
    MakeOneDir(cur);
}

bool FileExists(TCHAR const* fileName)
{
    int fp = _open(fileName, OPEN_FLAGS);
    if(fp != -1)
    {
        _close(fp);
        return true;
    }

    return false;
}

void Usage(char const* prg)
{
    printf(
        "Usage:\n"\
        "%s -[var] [value]\n"\
        "-i set input path\n"\
        "-o set output path\n"\
        "-e extract only MAP(1)/DBC(2) - standard: both(3)\n"\
        "-f height stored as int (less map size but lost some accuracy) 1 by default\n"\
        "-b target build (default %u)\n"\
        "-m comma separated map ids to extract, e.g. -m 0,1,530 (default: all maps)\n"\
        "-I ignore missing/unusable patch archives (NOT recommended: output will be old/incomplete)\n"\
        "-X do NOT load the extra patch archives (wow-update-base-15601.MPQ)\n"\
        "Example: %s -f 0 -i \"c:\\games\\game\"\n", prg, CONF_TargetBuild, prg);
    exit(1);
}

void HandleArgs(int argc, char* arg[])
{
    for (int c = 1; c < argc; ++c)
    {
        // i - input path
        // o - output path
        // e - extract only MAP(1)/DBC(2) - standard both(3)
        // f - use float to int conversion
        // h - limit minimum height
        // b - target client build
        if (arg[c][0] != '-')
            Usage(arg[0]);

        switch (arg[c][1])
        {
            case 'i':
                if (c + 1 < argc)                            // all ok
                    { strncpy(input_path, arg[c++ + 1], sizeof(input_path) - 1); input_path[sizeof(input_path) - 1] = 0; }
                else
                    Usage(arg[0]);
                break;
            case 'o':
                if (c + 1 < argc)                            // all ok
                    { strncpy(output_path, arg[c++ + 1], sizeof(output_path) - 1); output_path[sizeof(output_path) - 1] = 0; }
                else
                    Usage(arg[0]);
                break;
            case 'f':
                if (c + 1 < argc)                            // all ok
                    CONF_allow_float_to_int = atoi(arg[c++ + 1])!=0;
                else
                    Usage(arg[0]);
                break;
            case 'e':
                if (c + 1 < argc)                            // all ok
                {
                    CONF_extract = atoi(arg[c++ + 1]);
                    if (!(CONF_extract > 0 && CONF_extract < 4))
                        Usage(arg[0]);
                }
                else
                    Usage(arg[0]);
                break;
            case 'b':
                if (c + 1 < argc)                            // all ok
                    CONF_TargetBuild = atoi(arg[c++ + 1]);
                else
                    Usage(arg[0]);
                break;
            case 'X':
                CONF_useExtraPatches = false;
                break;
            case 'm':
                if (c + 1 < argc)
                {
                    char const* list = arg[c++ + 1];
                    while (*list)
                    {
                        char* endp = NULL;
                        unsigned long v = strtoul(list, &endp, 10);
                        if (endp == list)
                            Usage(arg[0]);
                        CONF_mapFilter.push_back((uint32)v);
                        list = endp;
                        if (*list == ',')
                            ++list;
                        else if (*list)
                            Usage(arg[0]);
                    }
                }
                else
                    Usage(arg[0]);
                break;
            case 'I':
                CONF_ignoreMissing = true;
                break;
            case 'h':
            case '?':
                Usage(arg[0]);
                break;
            default:
                break;
        }
    }
}

// no real client table has ids anywhere near this; a bigger value means a corrupt DBC (would allocate GBs)
#define MAX_SANE_DBC_ID 1000000u

uint32 ReadBuild(int locale)
{
    // include build info file also
    std::string filename  = std::string("component.wow-") + Locales[locale] + ".txt";
    //printf("Read %s file... ", filename.c_str());

    HANDLE dbcFile;
    if (!SFileOpenFileEx(LocaleMpq, filename.c_str(), SFILE_OPEN_PATCHED_FILE, &dbcFile))
    {
        printf("Fatal error: Not found %s file!\n", filename.c_str());
        exit(1);
    }

    char buff[512];
    DWORD readBytes = 0;
    SFileReadFile(dbcFile, buff, sizeof(buff) - 1, &readBytes, NULL);   // short read (EOF) is normal here
    SFileCloseFile(dbcFile);
    if (!readBytes)
    {
        printf("Fatal error: Not found %s file!\n", filename.c_str());
        exit(1);
    }

    // buff is NOT guaranteed to be NUL terminated: bound the string by the bytes actually read
    std::string text(buff, readBytes);

    // The file may contain several version="..." attributes (e.g. the XML declaration version="1.0").
    // The client build is the last dotted number of the biggest plausible value, so "4.3.4.15595" and "15595" both work.
    int build = 0;
    size_t searchPos = 0;
    for (;;)
    {
        size_t pos = text.find("version=\"", searchPos);
        if (pos == text.npos)
            break;
        size_t pos1 = pos + strlen("version=\"");
        size_t pos2 = text.find("\"", pos1);
        if (pos2 == text.npos)
            break;
        std::string value = text.substr(pos1, pos2 - pos1);
        size_t dot = value.rfind('.');
        int candidate = atoi(dot == value.npos ? value.c_str() : value.c_str() + dot + 1);
        if (candidate > build)
            build = candidate;
        searchPos = pos2 + 1;
    }

    if (build < 1000)
    {
        printf("Fatal error: Invalid  %s file format!\n", filename.c_str());
        exit(1);
    }

    return build;
}

uint32 ReadMapDBC()
{
    printf("Read Map.dbc file... ");

    HANDLE dbcFile;
    if (!SFileOpenFileEx(LocaleMpq, "DBFilesClient\\Map.dbc", SFILE_OPEN_PATCHED_FILE, &dbcFile))
    {
        printf("Fatal error: Cannot find Map.dbc in archive!\n");
        exit(1);
    }

    DBCFile dbc(dbcFile);
    if (!dbc.open())
    {
        printf("Fatal error: Invalid Map.dbc file format!\n");
        exit(1);
    }

    size_t map_count = dbc.getRecordCount();
    map_ids = new map_id[map_count];
    for(uint32 x = 0; x < map_count; ++x)
    {
        map_ids[x].id = dbc.getRecord(x).getUInt(0);
        PortableSnprintf(map_ids[x].name, sizeof(map_ids[x].name), "%s", dbc.getRecord(x).getString(1));
    }

    SFileCloseFile(dbcFile);
    printf("Done! (%u maps loaded)\n", uint32(map_count));
    return map_count;
}

void ReadAreaTableDBC()
{
    printf("Read AreaTable.dbc file...");
    HANDLE dbcFile;
    if (!SFileOpenFileEx(LocaleMpq, "DBFilesClient\\AreaTable.dbc", SFILE_OPEN_PATCHED_FILE, &dbcFile))
    {
        printf("Fatal error: Cannot find AreaTable.dbc in archive!\n");
        exit(1);
    }

    DBCFile dbc(dbcFile);
    if(!dbc.open())
    {
        printf("Fatal error: Invalid AreaTable.dbc file format!\n");
        exit(1);
    }

    size_t area_count = dbc.getRecordCount();
    maxAreaId = dbc.getMaxId();
    if (maxAreaId > MAX_SANE_DBC_ID)
    {
        printf("Fatal error: AreaTable.dbc is corrupt (max id %u)!\n", maxAreaId);
        exit(1);
    }
    areas = new uint16[maxAreaId + 1];
    memset(areas, 0xff, (maxAreaId + 1) * sizeof(uint16));   // 0xFFFF = "no area flag"

    for (uint32 x = 0; x < area_count; ++x)
        areas[dbc.getRecord(x).getUInt(0)] = dbc.getRecord(x).getUInt(3);

    SFileCloseFile(dbcFile);
    printf("Done! (%u areas loaded)\n", uint32(area_count));
}

void ReadLiquidTypeTableDBC()
{
    printf("Read LiquidType.dbc file...");
    HANDLE dbcFile;
    if (!SFileOpenFileEx(LocaleMpq, "DBFilesClient\\LiquidType.dbc", SFILE_OPEN_PATCHED_FILE, &dbcFile))
    {
        printf("Fatal error: Cannot find LiquidType.dbc in archive!\n");
        exit(1);
    }

    DBCFile dbc(dbcFile);
    if(!dbc.open())
    {
        printf("Fatal error: Invalid LiquidType.dbc file format!\n");
        exit(1);
    }

    size_t liqTypeCount = dbc.getRecordCount();
    size_t liqTypeMaxId = dbc.getMaxId();
    if (liqTypeMaxId > MAX_SANE_DBC_ID)
    {
        printf("Fatal error: LiquidType.dbc is corrupt (max id %u)!\n", (uint32)liqTypeMaxId);
        exit(1);
    }
    maxLiqTypeId = (uint32)liqTypeMaxId;
    LiqType = new uint16[liqTypeMaxId + 1];
    memset(LiqType, 0xff, (liqTypeMaxId + 1) * sizeof(uint16));

    for(uint32 x = 0; x < liqTypeCount; ++x)
        LiqType[dbc.getRecord(x).getUInt(0)] = dbc.getRecord(x).getUInt(3);

    SFileCloseFile(dbcFile);
    printf("Done! (%u LiqTypes loaded)\n", (uint32)liqTypeCount);
}

//
// Adt file convertor function and data
//

// Map file format data
static char const* MAP_MAGIC         = "MAPS";
static char const* MAP_VERSION_MAGIC = "v1.3";
static char const* MAP_AREA_MAGIC    = "AREA";
static char const* MAP_HEIGHT_MAGIC  = "MHGT";
static char const* MAP_LIQUID_MAGIC  = "MLIQ";

struct map_fileheader
{
    uint32 mapMagic;
    uint32 versionMagic;
    uint32 buildMagic;
    uint32 areaMapOffset;
    uint32 areaMapSize;
    uint32 heightMapOffset;
    uint32 heightMapSize;
    uint32 liquidMapOffset;
    uint32 liquidMapSize;
    uint32 holesOffset;
    uint32 holesSize;
};

#define MAP_AREA_NO_AREA      0x0001

struct map_areaHeader
{
    uint32 fourcc;
    uint16 flags;
    uint16 gridArea;
};

#define MAP_HEIGHT_NO_HEIGHT  0x0001
#define MAP_HEIGHT_AS_INT16   0x0002
#define MAP_HEIGHT_AS_INT8    0x0004

struct map_heightHeader
{
    uint32 fourcc;
    uint32 flags;
    float  gridHeight;
    float  gridMaxHeight;
};

#define MAP_LIQUID_TYPE_NO_WATER    0x00
#define MAP_LIQUID_TYPE_WATER       0x01
#define MAP_LIQUID_TYPE_OCEAN       0x02
#define MAP_LIQUID_TYPE_MAGMA       0x04
#define MAP_LIQUID_TYPE_SLIME       0x08

#define MAP_LIQUID_TYPE_DARK_WATER  0x10
#define MAP_LIQUID_TYPE_WMO_WATER   0x20


#define MAP_LIQUID_NO_TYPE    0x0001
#define MAP_LIQUID_NO_HEIGHT  0x0002

struct map_liquidHeader
{
    uint32 fourcc;
    uint16 flags;
    uint16 liquidType;
    uint8  offsetX;
    uint8  offsetY;
    uint8  width;
    uint8  height;
    float  liquidLevel;
};

float selectUInt8StepStore(float maxDiff)
{
    return 255 / maxDiff;
}

float selectUInt16StepStore(float maxDiff)
{
    return 65535 / maxDiff;
}
// Temporary grid data store
uint16 area_flags[ADT_CELLS_PER_GRID][ADT_CELLS_PER_GRID];

float V8[ADT_GRID_SIZE][ADT_GRID_SIZE];
float V9[ADT_GRID_SIZE+1][ADT_GRID_SIZE+1];
uint16 uint16_V8[ADT_GRID_SIZE][ADT_GRID_SIZE];
uint16 uint16_V9[ADT_GRID_SIZE+1][ADT_GRID_SIZE+1];
uint8  uint8_V8[ADT_GRID_SIZE][ADT_GRID_SIZE];
uint8  uint8_V9[ADT_GRID_SIZE+1][ADT_GRID_SIZE+1];

uint16 liquid_entry[ADT_CELLS_PER_GRID][ADT_CELLS_PER_GRID];
uint8 liquid_flags[ADT_CELLS_PER_GRID][ADT_CELLS_PER_GRID];
bool  liquid_show[ADT_GRID_SIZE][ADT_GRID_SIZE];
float liquid_height[ADT_GRID_SIZE+1][ADT_GRID_SIZE+1];

// A NaN/inf/absurd height would poison min/max and the int16 packing of the whole tile (=> falling through the world).
static inline float SaneHeight(float v, uint32& bad)
{
    if (!(v == v) || v > 100000.0f || v < -100000.0f)
    {
        ++bad;
        return 0.0f;
    }
    return v;
}

bool ConvertADT(char *filename, char *filename2, int /*cell_y*/, int /*cell_x*/, uint32 build)
{
    uint32 badHeights = 0;
    ADT_file adt;

    if (!adt.loadFile(WorldMpq, filename))
        return false;

    memset(liquid_show, 0, sizeof(liquid_show));
    memset(liquid_flags, 0, sizeof(liquid_flags));
    memset(liquid_entry, 0, sizeof(liquid_entry));
    for (int y = 0; y <= ADT_GRID_SIZE; ++y)
        for (int x = 0; x <= ADT_GRID_SIZE; ++x)
            liquid_height[y][x] = CONF_use_minHeight;

    // Prepare map header
    map_fileheader map;
    map.mapMagic = *(uint32 const*)MAP_MAGIC;
    map.versionMagic = *(uint32 const*)MAP_VERSION_MAGIC;
    map.buildMagic = build;

    // Get area flags data
    for (int i = 0; i < ADT_CELLS_PER_GRID; ++i)
    {
        for (int j = 0; j < ADT_CELLS_PER_GRID; ++j)
        {
            adt_MCNK* cell = adt.cells[i][j];
            if (!cell)
            {
                area_flags[i][j] = 0xffff;
                continue;
            }
            uint32 areaid = cell->areaid;
            if (areaid && areaid <= maxAreaId)
            {
                if (areas[areaid] != 0xFFFF)
                {
                    area_flags[i][j] = areas[areaid];
                    continue;
                }

                printf("File: %s\nCan't find area flag for areaid %u [%d, %d].\n", filename, areaid, cell->ix, cell->iy);
            }

            area_flags[i][j] = 0xffff;
        }
    }

    //============================================
    // Try pack area data
    //============================================
    bool fullAreaData = false;
    uint32 areaflag = area_flags[0][0];
    for (int y=0;y<ADT_CELLS_PER_GRID;y++)
    {
        for(int x=0;x<ADT_CELLS_PER_GRID;x++)
        {
            if(area_flags[y][x]!=areaflag)
            {
                fullAreaData = true;
                break;
            }
        }
    }

    map.areaMapOffset = sizeof(map);
    map.areaMapSize   = sizeof(map_areaHeader);

    map_areaHeader areaHeader;
    areaHeader.fourcc = *(uint32 const*)MAP_AREA_MAGIC;
    areaHeader.flags = 0;
    if (fullAreaData)
    {
        areaHeader.gridArea = 0;
        map.areaMapSize+=sizeof(area_flags);
    }
    else
    {
        areaHeader.flags |= MAP_AREA_NO_AREA;
        areaHeader.gridArea = (uint16)areaflag;
    }

    //
    // Get Height map from grid
    //
    for (int i=0;i<ADT_CELLS_PER_GRID;i++)
    {
        for(int j=0;j<ADT_CELLS_PER_GRID;j++)
        {
            adt_MCNK * cell = adt.cells[i][j];
            if (!cell)
                continue;
            // Height values for triangles stored in order:
            // 1     2     3     4     5     6     7     8     9
            //    10    11    12    13    14    15    16    17
            // 18    19    20    21    22    23    24    25    26
            //    27    28    29    30    31    32    33    34
            // . . . . . . . .
            // For better get height values merge it to V9 and V8 map
            // V9 height map:
            // 1     2     3     4     5     6     7     8     9
            // 18    19    20    21    22    23    24    25    26
            // . . . . . . . .
            // V8 height map:
            //    10    11    12    13    14    15    16    17
            //    27    28    29    30    31    32    33    34
            // . . . . . . . .

            // Set map height as grid height
            for (int y=0; y <= ADT_CELL_SIZE; y++)
            {
                int cy = i*ADT_CELL_SIZE + y;
                for (int x=0; x <= ADT_CELL_SIZE; x++)
                {
                    int cx = j*ADT_CELL_SIZE + x;
                    V9[cy][cx]=SaneHeight(cell->ypos, badHeights);
                }
            }
            for (int y=0; y < ADT_CELL_SIZE; y++)
            {
                int cy = i*ADT_CELL_SIZE + y;
                for (int x=0; x < ADT_CELL_SIZE; x++)
                {
                    int cx = j*ADT_CELL_SIZE + x;
                    V8[cy][cx]=SaneHeight(cell->ypos, badHeights);
                }
            }
            // Get custom height
            adt_MCVT *v = cell->getMCVT();
            if (!v)
                continue;
            // get V9 height map
            for (int y=0; y <= ADT_CELL_SIZE; y++)
            {
                int cy = i*ADT_CELL_SIZE + y;
                for (int x=0; x <= ADT_CELL_SIZE; x++)
                {
                    int cx = j*ADT_CELL_SIZE + x;
                    V9[cy][cx]+=SaneHeight(v->height_map[y*(ADT_CELL_SIZE*2+1)+x], badHeights);
                }
            }
            // get V8 height map
            for (int y=0; y < ADT_CELL_SIZE; y++)
            {
                int cy = i*ADT_CELL_SIZE + y;
                for (int x=0; x < ADT_CELL_SIZE; x++)
                {
                    int cx = j*ADT_CELL_SIZE + x;
                    V8[cy][cx]+=SaneHeight(v->height_map[y*(ADT_CELL_SIZE*2+1)+ADT_CELL_SIZE+1+x], badHeights);
                }
            }
        }
    }
    if (badHeights)
    {
        printf("\nWARNING: %s contains %u invalid (NaN/inf) height values, replaced by the cell base height.\n", filename, badHeights);
        ++g_extractWarnings;
    }
    //============================================
    // Try pack height data
    //============================================
    float maxHeight = -20000;
    float minHeight =  20000;
    for (int y=0; y<ADT_GRID_SIZE; y++)
    {
        for(int x=0;x<ADT_GRID_SIZE;x++)
        {
            float h = V8[y][x];
            if (maxHeight < h) maxHeight = h;
            if (minHeight > h) minHeight = h;
        }
    }
    for (int y=0; y<=ADT_GRID_SIZE; y++)
    {
        for(int x=0;x<=ADT_GRID_SIZE;x++)
        {
            float h = V9[y][x];
            if (maxHeight < h) maxHeight = h;
            if (minHeight > h) minHeight = h;
        }
    }

    // Check for allow limit minimum height (not store height in deep ochean - allow save some memory)
    if (CONF_allow_height_limit && minHeight < CONF_use_minHeight)
    {
        for (int y=0; y<ADT_GRID_SIZE; y++)
            for(int x=0;x<ADT_GRID_SIZE;x++)
                if (V8[y][x] < CONF_use_minHeight)
                    V8[y][x] = CONF_use_minHeight;
        for (int y=0; y<=ADT_GRID_SIZE; y++)
            for(int x=0;x<=ADT_GRID_SIZE;x++)
                if (V9[y][x] < CONF_use_minHeight)
                    V9[y][x] = CONF_use_minHeight;
        if (minHeight < CONF_use_minHeight)
            minHeight = CONF_use_minHeight;
        if (maxHeight < CONF_use_minHeight)
            maxHeight = CONF_use_minHeight;
    }

    map.heightMapOffset = map.areaMapOffset + map.areaMapSize;
    map.heightMapSize = sizeof(map_heightHeader);

    map_heightHeader heightHeader;
    heightHeader.fourcc = *(uint32 const*)MAP_HEIGHT_MAGIC;
    heightHeader.flags = 0;
    heightHeader.gridHeight    = minHeight;
    heightHeader.gridMaxHeight = maxHeight;

    if (maxHeight == minHeight)
        heightHeader.flags |= MAP_HEIGHT_NO_HEIGHT;

    // Not need store if flat surface
    if (CONF_allow_float_to_int && (maxHeight - minHeight) < CONF_flat_height_delta_limit)
        heightHeader.flags |= MAP_HEIGHT_NO_HEIGHT;

    // Try store as packed in uint16 or uint8 values
    if (!(heightHeader.flags & MAP_HEIGHT_NO_HEIGHT))
    {
        float step = 0;
        // Try Store as uint values
        if (CONF_allow_float_to_int)
        {
            float diff = maxHeight - minHeight;
            if (diff < CONF_float_to_int8_limit)      // As uint8 (max accuracy = CONF_float_to_int8_limit/256)
            {
                heightHeader.flags|=MAP_HEIGHT_AS_INT8;
                step = selectUInt8StepStore(diff);
            }
            else if (diff<CONF_float_to_int16_limit)  // As uint16 (max accuracy = CONF_float_to_int16_limit/65536)
            {
                heightHeader.flags|=MAP_HEIGHT_AS_INT16;
                step = selectUInt16StepStore(diff);
            }
        }

        // Pack it to int values if need
        if (heightHeader.flags&MAP_HEIGHT_AS_INT8)
        {
            for (int y=0; y<ADT_GRID_SIZE; y++)
                for(int x=0;x<ADT_GRID_SIZE;x++)
                    uint8_V8[y][x] = uint8((V8[y][x] - minHeight) * step + 0.5f);
            for (int y=0; y<=ADT_GRID_SIZE; y++)
                for(int x=0;x<=ADT_GRID_SIZE;x++)
                    uint8_V9[y][x] = uint8((V9[y][x] - minHeight) * step + 0.5f);
            map.heightMapSize+= sizeof(uint8_V9) + sizeof(uint8_V8);
        }
        else if (heightHeader.flags&MAP_HEIGHT_AS_INT16)
        {
            for (int y=0; y<ADT_GRID_SIZE; y++)
                for(int x=0;x<ADT_GRID_SIZE;x++)
                    uint16_V8[y][x] = uint16((V8[y][x] - minHeight) * step + 0.5f);
            for (int y=0; y<=ADT_GRID_SIZE; y++)
                for(int x=0;x<=ADT_GRID_SIZE;x++)
                    uint16_V9[y][x] = uint16((V9[y][x] - minHeight) * step + 0.5f);
            map.heightMapSize+= sizeof(uint16_V9) + sizeof(uint16_V8);
        }
        else
            map.heightMapSize+= sizeof(V9) + sizeof(V8);
    }

    // Get from MCLQ chunk (old)
    for (int i = 0; i < ADT_CELLS_PER_GRID; i++)
    {
        for(int j = 0; j < ADT_CELLS_PER_GRID; j++)
        {
            adt_MCNK *cell = adt.cells[i][j];
            if (!cell)
                continue;

            adt_MCLQ *liquid = cell->getMCLQ();
            int count = 0;
            if (!liquid || cell->sizeMCLQ <= 8)
                continue;
            if (!cell->hasValidMCLQ())
                continue;

            for (int y = 0; y < ADT_CELL_SIZE; y++)
            {
                int cy = i * ADT_CELL_SIZE + y;
                for (int x = 0; x < ADT_CELL_SIZE; x++)
                {
                    int cx = j * ADT_CELL_SIZE + x;
                    if (liquid->flags[y][x] != 0x0F)
                    {
                        liquid_show[cy][cx] = true;
                        if (liquid->flags[y][x] & (1<<7))
                            liquid_flags[i][j] |= MAP_LIQUID_TYPE_DARK_WATER;
                        ++count;
                    }
                }
            }

            uint32 c_flag = cell->flags;
            if (c_flag & (1<<2))
            {
                liquid_entry[i][j] = 1;
                liquid_flags[i][j] |= MAP_LIQUID_TYPE_WATER;            // water
            }
            if (c_flag & (1<<3))
            {
                liquid_entry[i][j] = 2;
                liquid_flags[i][j] |= MAP_LIQUID_TYPE_OCEAN;            // ocean
            }
            if (c_flag & (1<<4))
            {
                liquid_entry[i][j] = 3;
                liquid_flags[i][j] |= MAP_LIQUID_TYPE_MAGMA;            // magma/slime
            }

            if (!count && liquid_flags[i][j])
                fprintf(stderr, "Wrong liquid detect in MCLQ chunk");

            for (int y = 0; y <= ADT_CELL_SIZE; y++)
            {
                int cy = i * ADT_CELL_SIZE + y;
                for (int x = 0; x <= ADT_CELL_SIZE; x++)
                {
                    int cx = j * ADT_CELL_SIZE + x;
                    liquid_height[cy][cx] = liquid->liquid[y][x].height;
                }
            }
        }
    }

    // Get liquid map for grid (in WOTLK used MH2O chunk)
    adt_MH2O * h2o = adt.a_grid->getMH2O();
    if (h2o)
    {
        for (int i = 0; i < ADT_CELLS_PER_GRID; i++)
        {
            for(int j = 0; j < ADT_CELLS_PER_GRID; j++)
            {
                adt_liquid_header *h = h2o->getLiquidData(i,j);
                if (!h)
                    continue;

                if (!h2o->isValidLiquidHeader(h))
                {
                    printf("\nFile: %s\nInvalid MH2O liquid header in chunk [%d,%d], skipped.\n", filename, i, j);
                    ++g_extractWarnings;
                    continue;
                }

                int count = 0;
                uint64 show = h2o->getLiquidShowMap(h);
                for (int y = 0; y < h->height; y++)
                {
                    int cy = i * ADT_CELL_SIZE + y + h->yOffset;
                    for (int x = 0; x < h->width; x++)
                    {
                        int cx = j * ADT_CELL_SIZE + x + h->xOffset;
                        if (show & 1)
                        {
                            liquid_show[cy][cx] = true;
                            ++count;
                        }
                        show >>= 1;
                    }
                }

                if (h->liquidType > maxLiqTypeId)
                {
                    printf("\nCan't find Liquid type %u for map %s\nchunk %d,%d (id out of LiquidType.dbc range)\n", h->liquidType, filename, i, j);
                    ++g_extractWarnings;
                    continue;
                }

                liquid_entry[i][j] = h->liquidType;
                switch (LiqType[h->liquidType])
                {
                    case LIQUID_TYPE_WATER: liquid_flags[i][j] |= MAP_LIQUID_TYPE_WATER; break;
                    case LIQUID_TYPE_OCEAN: liquid_flags[i][j] |= MAP_LIQUID_TYPE_OCEAN; break;
                    case LIQUID_TYPE_MAGMA: liquid_flags[i][j] |= MAP_LIQUID_TYPE_MAGMA; break;
                    case LIQUID_TYPE_SLIME: liquid_flags[i][j] |= MAP_LIQUID_TYPE_SLIME; break;
                    default:
                        printf("\nCan't find Liquid type %u for map %s\nchunk %d,%d\n", h->liquidType, filename, i, j);
                        break;
                }
                // Dark water detect
                if (LiqType[h->liquidType] == LIQUID_TYPE_OCEAN)
                {
                    uint8* lm = h2o->getLiquidLightMap(h);
                    if (!lm)
                        liquid_flags[i][j] |= MAP_LIQUID_TYPE_DARK_WATER;
                }

                if (!count && liquid_flags[i][j])
                    printf("Wrong liquid detect in MH2O chunk");

                float* height = h2o->getLiquidHeightMap(h);
                float heightBuf[(ADT_CELL_SIZE + 1) * (ADT_CELL_SIZE + 1)];   // file data is not 4 byte aligned
                if (height)
                {
                    memcpy(heightBuf, height, (h->width + 1) * (h->height + 1) * sizeof(float));
                    height = heightBuf;
                }
                int pos = 0;
                for (int y = 0; y <= h->height; y++)
                {
                    int cy = i * ADT_CELL_SIZE + y + h->yOffset;
                    for (int x = 0; x <= h->width; x++)
                    {
                        int cx = j * ADT_CELL_SIZE + x + h->xOffset;

                        if (height)
                            liquid_height[cy][cx] = height[pos];
                        else
                            liquid_height[cy][cx] = h->heightLevel1;

                        pos++;
                    }
                }
            }
        }
    }

    //============================================
    // Pack liquid data
    //============================================
    uint8 type = liquid_flags[0][0];
    bool fullType = false;
    for (int y = 0; y < ADT_CELLS_PER_GRID; y++)
    {
        for (int x = 0; x < ADT_CELLS_PER_GRID; x++)
        {
            if (liquid_flags[y][x] != type)
            {
                fullType = true;
                y = ADT_CELLS_PER_GRID;
                break;
            }
        }
    }

    map_liquidHeader liquidHeader;

    // no water data (if all grid have 0 liquid type)
    bool anyLiquidShown = false;
    for (int y = 0; y < ADT_GRID_SIZE && !anyLiquidShown; ++y)
        for (int x = 0; x < ADT_GRID_SIZE; ++x)
            if (liquid_show[y][x])
            {
                anyLiquidShown = true;
                break;
            }

    if ((type == 0 && !fullType) || !anyLiquidShown)
    {
        // No liquid data
        map.liquidMapOffset = 0;
        map.liquidMapSize   = 0;
    }
    else
    {
        int minX = 255, minY = 255;
        int maxX = 0, maxY = 0;
        maxHeight = -20000;
        minHeight = 20000;
        for (int y=0; y<ADT_GRID_SIZE; y++)
        {
            for(int x=0; x<ADT_GRID_SIZE; x++)
            {
                if (liquid_show[y][x])
                {
                    if (minX > x) minX = x;
                    if (maxX < x) maxX = x;
                    if (minY > y) minY = y;
                    if (maxY < y) maxY = y;
                    float h = liquid_height[y][x];
                    if (maxHeight < h) maxHeight = h;
                    if (minHeight > h) minHeight = h;
                }
                else
                    liquid_height[y][x] = CONF_use_minHeight;
            }
        }
        map.liquidMapOffset = map.heightMapOffset + map.heightMapSize;
        map.liquidMapSize = sizeof(map_liquidHeader);
        liquidHeader.fourcc = *(uint32 const*)MAP_LIQUID_MAGIC;
        liquidHeader.flags = 0;
        liquidHeader.liquidType = 0;
        liquidHeader.offsetX = minX;
        liquidHeader.offsetY = minY;
        liquidHeader.width   = maxX - minX + 1 + 1;
        liquidHeader.height  = maxY - minY + 1 + 1;
        liquidHeader.liquidLevel = minHeight;

        if (maxHeight == minHeight)
            liquidHeader.flags |= MAP_LIQUID_NO_HEIGHT;

        // Not need store if flat surface
        if (CONF_allow_float_to_int && (maxHeight - minHeight) < CONF_flat_liquid_delta_limit)
            liquidHeader.flags |= MAP_LIQUID_NO_HEIGHT;

        if (!fullType)
            liquidHeader.flags |= MAP_LIQUID_NO_TYPE;

        if (liquidHeader.flags & MAP_LIQUID_NO_TYPE)
            liquidHeader.liquidType = type;
        else
            map.liquidMapSize += sizeof(liquid_entry) + sizeof(liquid_flags);

        if (!(liquidHeader.flags & MAP_LIQUID_NO_HEIGHT))
            map.liquidMapSize += sizeof(float)*liquidHeader.width*liquidHeader.height;
    }

    // map hole info
    uint16 holes[ADT_CELLS_PER_GRID][ADT_CELLS_PER_GRID];

    if (map.liquidMapOffset)
        map.holesOffset = map.liquidMapOffset + map.liquidMapSize;
    else
        map.holesOffset = map.heightMapOffset + map.heightMapSize;

    memset(holes, 0, sizeof(holes));
    bool hasHoles = false;

    for (int i = 0; i < ADT_CELLS_PER_GRID; ++i)
    {
        for (int j = 0; j < ADT_CELLS_PER_GRID; ++j)
        {
            adt_MCNK * cell = adt.cells[i][j];
            if (!cell)
                continue;
            holes[i][j] = cell->holes;
            if (!hasHoles && cell->holes != 0)
                hasHoles = true;
        }
    }

    if (hasHoles)
        map.holesSize = sizeof(holes);
    else
        map.holesSize = 0;

    // Ok all data prepared - store it
    FILE* output = fopen(filename2, "wb");
    if (!output)
    {
        printf("Can't create the output file '%s'\n", filename2);
        return false;
    }

    static char ioBuffer[1 << 16];
    setvbuf(output, ioBuffer, _IOFBF, sizeof(ioBuffer));

    bool writeOk = true;
#define MAP_WRITE(ptr, size, count) (writeOk = writeOk && fwrite((ptr), (size), (count), output) == (size_t)(count))

    MAP_WRITE(&map, sizeof(map), 1);
    // Store area data
    MAP_WRITE(&areaHeader, sizeof(areaHeader), 1);
    if (!(areaHeader.flags&MAP_AREA_NO_AREA))
        MAP_WRITE(area_flags, sizeof(area_flags), 1);

    // Store height data
    MAP_WRITE(&heightHeader, sizeof(heightHeader), 1);
    if (!(heightHeader.flags & MAP_HEIGHT_NO_HEIGHT))
    {
        if (heightHeader.flags & MAP_HEIGHT_AS_INT16)
        {
            MAP_WRITE(uint16_V9, sizeof(uint16_V9), 1);
            MAP_WRITE(uint16_V8, sizeof(uint16_V8), 1);
        }
        else if (heightHeader.flags & MAP_HEIGHT_AS_INT8)
        {
            MAP_WRITE(uint8_V9, sizeof(uint8_V9), 1);
            MAP_WRITE(uint8_V8, sizeof(uint8_V8), 1);
        }
        else
        {
            MAP_WRITE(V9, sizeof(V9), 1);
            MAP_WRITE(V8, sizeof(V8), 1);
        }
    }

    // Store liquid data if need
    if (map.liquidMapOffset)
    {
        MAP_WRITE(&liquidHeader, sizeof(liquidHeader), 1);
        if (!(liquidHeader.flags & MAP_LIQUID_NO_TYPE))
        {
            MAP_WRITE(liquid_entry, sizeof(liquid_entry), 1);
            MAP_WRITE(liquid_flags, sizeof(liquid_flags), 1);
        }

        if (!(liquidHeader.flags & MAP_LIQUID_NO_HEIGHT))
        {
            for (int y = 0; y < liquidHeader.height; y++)
                MAP_WRITE(&liquid_height[y + liquidHeader.offsetY][liquidHeader.offsetX], sizeof(float), liquidHeader.width);
        }
    }

    // store hole data
    if (hasHoles)
        MAP_WRITE(holes, map.holesSize, 1);
#undef MAP_WRITE

    if (fclose(output) != 0)
        writeOk = false;

    if (!writeOk)
    {
        printf("Write error while creating '%s' (disk full?)\n", filename2);
        remove(filename2);
        return false;
    }

    return true;
}

// Re-reads a finished .map and checks it the way the game server will: signatures, section layout, sane heights.
// A corrupt tile makes characters fall through the ground / creatures sink, so it must never be produced silently.
static bool VerifyMapFile(char const* path, std::string& why)
{
    FILE* f = fopen(path, "rb");
    if (!f)
    {
        why = "cannot reopen output";
        return false;
    }
    fseek(f, 0, SEEK_END);
    long total = ftell(f);
    fseek(f, 0, SEEK_SET);

    map_fileheader mh;
    if (total < (long)sizeof(mh) || fread(&mh, sizeof(mh), 1, f) != 1)
    {
        fclose(f);
        why = "file too short";
        return false;
    }
    if (mh.mapMagic != *(uint32 const*)MAP_MAGIC || mh.versionMagic != *(uint32 const*)MAP_VERSION_MAGIC)
    {
        fclose(f);
        why = "bad MAPS/version signature";
        return false;
    }

    uint64 t = (uint64)total;
    if ((uint64)mh.areaMapOffset + mh.areaMapSize > t || (uint64)mh.heightMapOffset + mh.heightMapSize > t ||
        (uint64)mh.liquidMapOffset + mh.liquidMapSize > t || (uint64)mh.holesOffset + mh.holesSize > t)
    {
        fclose(f);
        why = "section outside of file";
        return false;
    }

    bool ok = true;
    if (mh.heightMapOffset)
    {
        map_heightHeader hh;
        fseek(f, (long)mh.heightMapOffset, SEEK_SET);
        if (fread(&hh, sizeof(hh), 1, f) != 1 || hh.fourcc != *(uint32 const*)MAP_HEIGHT_MAGIC)
        {
            why = "bad height header";
            ok = false;
        }
        else if (!(hh.gridHeight == hh.gridHeight) || !(hh.gridMaxHeight == hh.gridMaxHeight) ||
                 hh.gridHeight < -100000.0f || hh.gridMaxHeight > 100000.0f || hh.gridHeight > hh.gridMaxHeight + 0.001f)
        {
            why = "height range is NaN or insane";
            ok = false;
        }
        else if (!(hh.flags & MAP_HEIGHT_NO_HEIGHT) && !(hh.flags & (MAP_HEIGHT_AS_INT16 | MAP_HEIGHT_AS_INT8)))
        {
            // float heights: every value must be a real number
            size_t values = 129 * 129 + 128 * 128;
            std::vector<float> data(values);
            if (fread(&data[0], sizeof(float), values, f) != values)
            {
                why = "height data truncated";
                ok = false;
            }
            else
                for (size_t i = 0; i < values; ++i)
                    if (!(data[i] == data[i]) || data[i] < -100000.0f || data[i] > 100000.0f)
                    {
                        why = "NaN/inf/insane height value";
                        ok = false;
                        break;
                    }
        }
    }
    else
    {
        why = "no height section";
        ok = false;
    }

    fclose(f);
    return ok;
}

static bool MapIsSelected(uint32 mapId)
{
    if (CONF_mapFilter.empty())
        return true;
    for (size_t i = 0; i < CONF_mapFilter.size(); ++i)
        if (CONF_mapFilter[i] == mapId)
            return true;
    return false;
}

void ExtractMapsFromMpq(uint32 build)
{
    char mpq_filename[1024];
    char output_filename[2048];
    char mpq_map_name[1024];

    printf("Extracting maps...\n");

    uint32 map_count = ReadMapDBC();

    ReadAreaTableDBC();
    ReadLiquidTypeTableDBC();

    std::string path = output_path;
    path += "/maps/";
    CreateDir(path);

    // Fail once, loudly, if the output folder cannot be written - not 20000 times per ADT.
    {
        std::string probe = path + "write_test.tmp";
        FILE* f = fopen(probe.c_str(), "wb");
        if (!f)
        {
            printf("Fatal error: cannot write to output folder '%s' (check -o and permissions)\n", path.c_str());
            ++g_extractErrors;
            delete [] areas;
            delete [] LiqType;
            delete [] map_ids;
            areas = NULL; LiqType = NULL; map_ids = NULL;
            return;
        }
        fclose(f);
        remove(probe.c_str());
    }

    printf("Convert map files\n");
    uint32 mapsWithWdt = 0;
    uint32 missingWdt = 0;
    uint32 invalidWdt = 0;
    uint32 adtErrors = 0;
    uint32 adtConverted = 0;
    for (uint32 z = 0; z < map_count; ++z)
    {
        if (!MapIsSelected(map_ids[z].id))
            continue;

        printf("Extract %s (%d/%u)                  \n", map_ids[z].name, z+1, map_count);
        // Loadup map grid data
        PortableSnprintf(mpq_map_name, sizeof(mpq_map_name), "World\\Maps\\%s\\%s.wdt", map_ids[z].name, map_ids[z].name);

        // One open only: tells apart "absent in client" (optional asset) from "present but invalid".
        WDT_file wdt;
        if (!wdt.loadFile(WorldMpq, mpq_map_name, false))
        {
            if (wdt.openError == ERROR_FILE_NOT_FOUND || wdt.openError == ERROR_PATH_NOT_FOUND)
            {
                ++missingWdt;
                printf("[SKIP] WDT is not present in client: %s\n", mpq_map_name);
            }
            else
            {
                ++invalidWdt;
                printf("[ERROR] WDT exists but is invalid/unreadable (%lu): %s\n", (unsigned long)wdt.openError, mpq_map_name);
            }
            continue;
        }
        ++mapsWithWdt;

        uint32 tilesInMap = 0;
        for (uint32 y = 0; y < WDT_MAP_SIZE; ++y)
        {
            for (uint32 x = 0; x < WDT_MAP_SIZE; ++x)
            {
                if (!(wdt.main->adt_list[y][x].flag & 0x1))
                    continue;

                PortableSnprintf(mpq_filename, sizeof(mpq_filename), "World\\Maps\\%s\\%s_%u_%u.adt", map_ids[z].name, map_ids[z].name, x, y);
                PortableSnprintf(output_filename, sizeof(output_filename), "%s/maps/%03u%02u%02u.map", output_path, map_ids[z].id, y, x);
                if (!ConvertADT(mpq_filename, output_filename, y, x, build))
                {
                    ++adtErrors;
                    ReportF("[MAP-ERROR] Failed to extract ADT: %s", mpq_filename);
                }
                else
                {
                    std::string why;
                    if (!VerifyMapFile(output_filename, why))
                    {
                        ++adtErrors;
                        ++g_mapVerifyFailures;
                        ReportF("[MAP-INVALID] %s -> %s: %s", mpq_filename, output_filename, why.c_str());
                        remove(output_filename);        // a broken tile is worse than a missing one
                    }
                    else
                    {
                        ++adtConverted;
                        ++tilesInMap;
                    }
                }
            }
        }
        printf("  -> %u tiles written\n", tilesInMap);
    }

    ReportF("MAP extraction summary: Map.dbc=%u, maps with WDT=%u, missing WDT=%u, invalid WDT=%u, tiles written=%u, ADT errors=%u",
           map_count, mapsWithWdt, missingWdt, invalidWdt, adtConverted, adtErrors);
    if (adtErrors)
        printf("HINT: missing/unreadable ADTs usually mean an incomplete client: check that Data/world.MPQ, world2.MPQ, expansion1-3.MPQ and\n"
               "      Data/wow-update-base-15211/15354/15595.MPQ are all present and not corrupted (re-patch the client).\n");
    g_extractErrors += invalidWdt + adtErrors;
    printf("\n");
    delete [] areas;
    delete [] LiqType;
    delete [] map_ids;
    areas = NULL;
    LiqType = NULL;
    map_ids = NULL;
}

bool ExtractFile(HANDLE fileInArchive, char const* filename)
{
    FILE* output = fopen(filename, "wb");
    if(!output)
    {
        printf("Can't create the output file '%s'\n", filename);
        return false;
    }

    static char buffer[0x10000];
    bool ok = true;
    for (;;)
    {
        DWORD readBytes = 0;
        if (!SFileReadFile(fileInArchive, buffer, sizeof(buffer), &readBytes, NULL))
        {
            DWORD err = GetLastError();
            if (err != ERROR_HANDLE_EOF)
            {
                printf("Read error %lu while extracting '%s'\n", (unsigned long)err, filename);
                ok = false;
            }
            if (readBytes > 0 && fwrite(buffer, 1, readBytes, output) != readBytes)
                ok = false;
            break;
        }
        if (readBytes == 0)
            break;
        if (fwrite(buffer, 1, readBytes, output) != readBytes)
        {
            printf("Write error while extracting '%s'\n", filename);
            ok = false;
            break;
        }
    }

    fclose(output);
    if (!ok)
        remove(filename);
    return ok;
}

// A DBC must have a valid WDBC header and the exact size the header promises. Anything else is a broken
// extraction (unapplied patch delta, truncated read, wrong archive) and would corrupt the game server.
static bool ValidateTableFile(std::string const& path, bool isDbc, std::string& why)
{
    FILE* f = fopen(path.c_str(), "rb");
    if (!f)
    {
        why = "cannot reopen the extracted file";
        return false;
    }
    unsigned char h[20];
    size_t n = fread(h, 1, sizeof(h), f);
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fclose(f);

    if (n < 4)
    {
        why = "file is empty/truncated";
        return false;
    }
    if (!memcmp(h, "PTCH", 4))
    {
        why = "contains a raw patch delta (the patch archive was not applied - StormLib too old or patch archive damaged)";
        return false;
    }
    if (!isDbc)
    {
        if (memcmp(h, "WDB2", 4) != 0)
        {
            why = "no WDB2 signature";
            return false;
        }
        return true;
    }
    if (n < 20 || memcmp(h, "WDBC", 4) != 0)
    {
        why = "no WDBC signature";
        return false;
    }
    uint32 records, fields, recordSize, stringSize;
    memcpy(&records, h + 4, 4);
    memcpy(&fields, h + 8, 4);
    memcpy(&recordSize, h + 12, 4);
    memcpy(&stringSize, h + 16, 4);
    uint64 expected = (uint64)20 + (uint64)records * recordSize + stringSize;
    if (expected != (uint64)size)
    {
        char tmp[160];
        PortableSnprintf(tmp, sizeof(tmp), "size %ld does not match header (%lu bytes expected) - truncated/corrupt", size, (unsigned long)expected);
        why = tmp;
        return false;
    }
    // NOTE: recordSize != fieldCount*4 is NORMAL in Cataclysm (byte/short fields, e.g. CharStartOutfit.dbc), do not reject it.
    (void)fields;
    return true;
}

static void CollectNamesFrom(HANDLE h, char const* mask, std::map<std::string, std::string>& out)
{
    SFILE_FIND_DATA fd;
    memset(&fd, 0, sizeof(fd));
    HANDLE f = SFileFindFirstFile(h, mask, &fd, NULL);
    if (!f)
        return;
    do
    {
        out[LowerStr(fd.cFileName)] = fd.cFileName;
    } while (SFileFindNextFile(f, &fd));
    SFileFindClose(f);
}

// Extracts every DBFilesClient\*.dbc / *.db2 file.
// The list of names comes from the patch chain AND from every individual locale archive, so a table that
// only exists in a patch archive (and that StormLib's chain enumeration may not list) is never left out.
static uint32 ExtractTableFiles(int l, bool basicLocale, char const* mask, char const* kind, bool isDbc)
{
    printf("Extracting %s files...\n", kind);

    std::map<std::string, std::string> names;     // lower case name -> real name
    std::map<std::string, std::string> sourceOf;  // lower case name -> archive that lists it (only if the chain does not)
    CollectNamesFrom(LocaleMpq, mask, names);
    size_t viaChain = names.size();

    std::vector<std::string> sources = g_localeSources;
    sources.insert(sources.end(), g_dbcExtraSources.begin(), g_dbcExtraSources.end());
    for (size_t i = 0; i < sources.size(); ++i)
    {
        HANDLE h = NULL;
        if (!SFileOpenArchive(sources[i].c_str(), 0, MPQ_OPEN_READ_ONLY, &h))
            continue;
        std::map<std::string, std::string> tmp;
        CollectNamesFrom(h, mask, tmp);
        for (std::map<std::string, std::string>::iterator it = tmp.begin(); it != tmp.end(); ++it)
            if (names.find(it->first) == names.end())
            {
                names[it->first] = it->second;
                sourceOf[it->first] = sources[i];
            }
        SFileCloseArchive(h);
    }

    uint32 count = 0, fromOther = 0;
    if (!names.empty())
    {
        std::string outputPath = output_path;
        outputPath += "/dbc/";
        CreateDir(outputPath);
        if (!basicLocale)
        {
            outputPath += Locales[l];
            outputPath += "/";
            CreateDir(outputPath);
        }

        for (std::map<std::string, std::string>::iterator it = names.begin(); it != names.end(); ++it)
        {
            std::string const& real = it->second;
            HANDLE fileHandle = NULL;
            HANDLE sideArchive = NULL;
            bool opened = SFileOpenFileEx(LocaleMpq, real.c_str(), SFILE_OPEN_PATCHED_FILE, &fileHandle);
            bool usedOther = false;
            if (!opened)
            {
                std::map<std::string, std::string>::iterator src = sourceOf.find(it->first);
                if (src != sourceOf.end() &&
                    SFileOpenArchive(src->second.c_str(), 0, MPQ_OPEN_READ_ONLY, &sideArchive) &&
                    SFileOpenFileEx(sideArchive, real.c_str(), SFILE_OPEN_FROM_MPQ, &fileHandle))
                {
                    opened = true;
                    usedOther = true;
                }
            }

            if (!opened)
            {
                ReportF("[ERROR] Unable to open %s in the archives", real.c_str());
                ++g_extractErrors;
                if (sideArchive)
                    SFileCloseArchive(sideArchive);
                continue;
            }

            std::string filename = outputPath + real.substr(real.rfind('\\') + 1);

            // always overwrite: files left over from an earlier/other extraction must never survive
            if (ExtractFile(fileHandle, filename.c_str()))
            {
                std::string why;
                if (ValidateTableFile(filename, isDbc, why))
                {
                    ++count;
                    if (usedOther)
                        ++fromOther;
                }
                else
                {
                    ReportF("[INVALID] %s: %s", real.c_str(), why.c_str());
                    remove(filename.c_str());       // never leave a broken table for the server to load
                    ++g_dbcInvalid;
                    ++g_extractErrors;
                }
            }
            else
                ++g_extractErrors;

            SFileCloseFile(fileHandle);
            if (sideArchive)
                SFileCloseArchive(sideArchive);
        }
    }

    ReportF("Extracted %u %s files (%u via the patch chain, %u found only in other archives)", count, kind, (uint32)viaChain, fromOther);
    printf("\n");
    return count;
}

void ExtractDBCFiles(int l, bool basicLocale)
{
    uint32 n = ExtractTableFiles(l, basicLocale, "DBFilesClient\\*dbc", "DBC", true);
    // Reference: an official TrinityCore run on a complete 4.3.4.15595 client extracts 328 DBC files
    if (CONF_TargetBuild >= 15595 && n < 320)
    {
        ReportF("WARNING: only %u DBC files were extracted, a complete 4.3.4.15595 client gives about 328.", n);
        ReportF("         Spells/items/creatures/objects will be incomplete - check the archive list above.");
    }
}

void ExtractDB2Files(int l, bool basicLocale)
{
    uint32 n = ExtractTableFiles(l, basicLocale, "DBFilesClient\\*db2", "DB2", false);
    if (CONF_TargetBuild >= 15595 && n < 5)
        ReportF("WARNING: only %u DB2 files were extracted, a complete 4.3.4.15595 client gives 5 (Item.db2, Item-sparse.db2, ...).", n);
}

// Opens one patch archive and tells EXACTLY what happened. A silently skipped patch archive means
// old/incomplete DBC and map data, which is the worst possible failure mode of an extractor.
static bool OpenPatchChecked(HANDLE base, std::string const& path, char const* prefix, bool required, std::vector<std::string>* loadedList)
{
    if (SFileOpenPatchArchive(base, path.c_str(), prefix, 0))
    {
        printf("  [OK]      %s\n", path.c_str());
        g_report.push_back("[OK] " + path);
        if (loadedList)
            loadedList->push_back(path);
        return true;
    }

    DWORD err = GetLastError();
    bool onDisk = DiskFileExists(path.c_str());
    char line[2300];
    PortableSnprintf(line, sizeof(line), "%s %s  (%s, StormLib error %lu)",
        required ? "[MISSING]" : "[skip]   ", path.c_str(),
        onDisk ? "file exists but StormLib cannot apply it - corrupt download or too old StormLib" : "file not found",
        (unsigned long)err);
    printf("  %s\n", line);
    g_report.push_back(line);
    if (required)
        g_missingRequired.push_back(path);
    return false;
}

bool LoadLocaleMPQFile(int locale)
{
    TCHAR buff[2048];
    memset(buff, 0, sizeof(buff));
    _stprintf(buff, _T("%s/Data/%s/locale-%s.MPQ"), input_path, LocalesT[locale], LocalesT[locale]);
    g_localeSources.clear();
    g_dbcExtraSources.clear();
    g_missingRequired.clear();
    g_lastLoadIncomplete = false;

    if (!SFileOpenArchive(buff, 0, MPQ_OPEN_READ_ONLY, &LocaleMpq))
    {
        if (GetLastError() != ERROR_PATH_NOT_FOUND)
        {
            _tprintf(_T("\nLoading %s locale MPQs\n"), LocalesT[locale]);
            _tprintf(_T("Cannot open archive %s\n"), buff);
        }
        return false;
    }

    _tprintf(_T("\nLoading %s locale MPQs\n"), LocalesT[locale]);
    printf("  [OK]      %s\n", buff);
    g_localeSources.push_back(buff);

    // Newer patches replace the older ones (they were merged into the base set), see NEW_BASE_SET_BUILD
    bool const required = CONF_TargetBuild >= NEW_BASE_SET_BUILD;
    char const* prefix = NULL;
    for (int i = 0; Builds[i] && Builds[i] <= CONF_TargetBuild; ++i)
    {
        // Do not attempt to read older MPQ patch archives past this build, they were merged with base
        // and trying to read them together with new base will not end well
        if (CONF_TargetBuild >= NEW_BASE_SET_BUILD && Builds[i] < NEW_BASE_SET_BUILD)
            continue;

        memset(buff, 0, sizeof(buff));
        if (Builds[i] > LAST_DBC_IN_DATA_BUILD)
        {
            prefix = "";
            _stprintf(buff, _T("%s/Data/%s/wow-update-%s-%u.MPQ"), input_path, LocalesT[locale], LocalesT[locale], Builds[i]);
        }
        else
        {
            prefix = Locales[locale];
            _stprintf(buff, _T("%s/Data/wow-update-%u.MPQ"), input_path, Builds[i]);
        }

        OpenPatchChecked(LocaleMpq, buff, prefix, required, &g_localeSources);
    }

    // Extra patches (15601 ...): applied after the official chain so they have the highest priority.
    // The base archive is applied here too because it may carry DBC/DB2 tables as well.
    if (CONF_useExtraPatches)
    {
        for (int x = 0; ExtraBuilds[x]; ++x)
        {
            memset(buff, 0, sizeof(buff));
            _stprintf(buff, _T("%s/Data/%s/wow-update-%s-%u.MPQ"), input_path, LocalesT[locale], LocalesT[locale], ExtraBuilds[x]);
            if (DiskFileExists(buff))
                OpenPatchChecked(LocaleMpq, buff, "", false, &g_localeSources);

            memset(buff, 0, sizeof(buff));
            _stprintf(buff, _T("%s/Data/wow-update-base-%u.MPQ"), input_path, ExtraBuilds[x]);
            if (DiskFileExists(buff))
                OpenPatchChecked(LocaleMpq, buff, "", false, &g_localeSources);
        }
    }

    // Optional per-expansion locale archives. They are NOT mixed into the patch chain; they are only searched
    // for DBC files that the chain does not list (so no table can be silently left out).
    for (int e = 1; e <= 3; ++e)
    {
        memset(buff, 0, sizeof(buff));
        _stprintf(buff, _T("%s/Data/%s/expansion%d-locale-%s.MPQ"), input_path, LocalesT[locale], e, LocalesT[locale]);
        if (DiskFileExists(buff))
            g_dbcExtraSources.push_back(buff);
    }

    g_lastLoadIncomplete = !g_missingRequired.empty();
    printf("\n");
    return true;
}

bool LoadCommonMPQFiles(uint32 build)
{
    TCHAR filename[2048];
    _stprintf(filename, _T("%s/Data/world.MPQ"), input_path);
    _tprintf(_T("Loading common MPQ files\n"));
    g_missingRequired.clear();
    g_lastLoadIncomplete = false;
    if (!SFileOpenArchive(filename, 0, MPQ_OPEN_READ_ONLY, &WorldMpq))
    {
        _tprintf(_T("Cannot open archive %s\n"), filename);
        return false;
    }
    printf("  [OK]      %s\n", filename);

    int count = sizeof(CONF_mpq_list) / sizeof(char*);
    for (int i = 1; i < count; ++i)
    {
        if (build < NEW_BASE_SET_BUILD && !strcmp("world2.MPQ", CONF_mpq_list[i]))   // 4.3.2 and higher MPQ
            continue;

        _stprintf(filename, _T("%s/Data/%s"), input_path, CONF_mpq_list[i]);
        OpenPatchChecked(WorldMpq, filename, "", true, NULL);
    }

    bool const required = CONF_TargetBuild >= NEW_BASE_SET_BUILD;
    char const* prefix = NULL;
    for (int i = 0; Builds[i] && Builds[i] <= CONF_TargetBuild; ++i)
    {
        // Do not attempt to read older MPQ patch archives past this build, they were merged with base
        // and trying to read them together with new base will not end well
        if (CONF_TargetBuild >= NEW_BASE_SET_BUILD && Builds[i] < NEW_BASE_SET_BUILD)
            continue;

        memset(filename, 0, sizeof(filename));
        if (Builds[i] > LAST_DBC_IN_DATA_BUILD)
        {
            prefix = "";
            _stprintf(filename, _T("%s/Data/wow-update-base-%u.MPQ"), input_path, Builds[i]);
        }
        else
        {
            prefix = "base";
            _stprintf(filename, _T("%s/Data/wow-update-%u.MPQ"), input_path, Builds[i]);
        }

        OpenPatchChecked(WorldMpq, filename, prefix, required, NULL);
    }

    // Extra patches (15601 ...): applied last = highest priority, never required
    if (CONF_useExtraPatches)
    {
        for (int x = 0; ExtraBuilds[x]; ++x)
        {
            memset(filename, 0, sizeof(filename));
            _stprintf(filename, _T("%s/Data/wow-update-base-%u.MPQ"), input_path, ExtraBuilds[x]);
            if (DiskFileExists(filename))
                OpenPatchChecked(WorldMpq, filename, "", false, NULL);
            else
                printf("  [info]    extra patch not present: %s\n", filename);
        }
    }

    g_lastLoadIncomplete = !g_missingRequired.empty();
    printf("\n");
    return true;
}

int main(int argc, char * arg[])
{
    printf("Map & DBC Extractor (Cataclysm 4.3.4 / build %u)\n", CONF_TargetBuild);
    printf("===================\n");
#ifdef STORMLIB_VERSION_STRING
    printf("StormLib version: %s\n", STORMLIB_VERSION_STRING);
#endif

    HandleArgs(argc, arg);

    int FirstLocale = -1;
    uint32 build = 0;

    for (int i = 0; i < LOCALES_COUNT; ++i)
    {
        //Open MPQs
        if (!LoadLocaleMPQFile(i))
        {
            if (GetLastError() != ERROR_PATH_NOT_FOUND)
                printf("Unable to load %s locale archives!\n", Locales[i]);
            continue;
        }

        printf("Detected locale: %s\n", Locales[i]);
        if (g_lastLoadIncomplete && !CONF_ignoreMissing)
        {
            ReportF("\nFATAL: the %s client is NOT fully patched to build %u. These archives are required but could not be loaded:", Locales[i], CONF_TargetBuild);
            for (size_t k = 0; k < g_missingRequired.size(); ++k)
                ReportF("   %s", g_missingRequired[k].c_str());
            ReportF("Extracting now would silently produce OLD or INCOMPLETE dbc/maps. Patch/repair the client (all wow-update-*-%u.MPQ files),", CONF_TargetBuild);
            ReportF("or pass -b <your real build>. Use -I only if you really want to continue.");
            return 1;
        }
        if ((CONF_extract & EXTRACT_DBC) == 0)
        {
            FirstLocale = i;
            build = ReadBuild(i);
            if (build > CONF_TargetBuild)
            {
                printf("Base locale-%s.MPQ has build higher than target build (%u > %u), nothing extracted!\n", Locales[i], build, CONF_TargetBuild);
                return 1;
            }

            printf("Detected client build: %u\n", build);
            if (build != CONF_TargetBuild)
            {
                ReportF("WARNING: the client reports build %u but the target is %u: data will not match a %u server.", build, CONF_TargetBuild, CONF_TargetBuild);
                if (!CONF_ignoreMissing)
                {
                    ReportF("Patch the client to %u, or run with -b %u if that is really what you want (or -I to ignore).", CONF_TargetBuild, build);
                    return 1;
                }
            }
            printf("\n");
            break;
        }

        //Extract DBC files
        uint32 tempBuild = ReadBuild(i);
        printf("Detected client build %u for locale %s\n", tempBuild, Locales[i]);
        if (tempBuild != CONF_TargetBuild && tempBuild <= CONF_TargetBuild)
        {
            ReportF("WARNING: the %s client reports build %u but the target is %u: data will not match a %u server.", Locales[i], tempBuild, CONF_TargetBuild, CONF_TargetBuild);
            if (!CONF_ignoreMissing)
            {
                ReportF("Patch the client to %u, or run with -b %u if that is really what you want (or -I to ignore).", CONF_TargetBuild, tempBuild);
                return 1;
            }
        }
        if (tempBuild > CONF_TargetBuild)
        {
            SFileCloseArchive(LocaleMpq);
            printf("Base locale-%s.MPQ has build higher than target build (%u > %u), nothing extracted!\n", Locales[i], tempBuild, CONF_TargetBuild);
            continue;
        }

        printf("\n");
        ExtractDBCFiles(i, FirstLocale < 0);
        ExtractDB2Files(i, FirstLocale < 0);

        if (FirstLocale < 0)
        {
            FirstLocale = i;
            build = tempBuild;
        }

        //Close MPQs
        SFileCloseArchive(LocaleMpq);
    }

    if (FirstLocale < 0)
    {
        printf("No locales detected - is -i pointing at the folder that CONTAINS 'Data'?\n");
        return 1;
    }

    if (CONF_extract & EXTRACT_MAP)
    {
        printf("Using locale: %s\n", Locales[FirstLocale]);

        // Open MPQs
        if (!LoadLocaleMPQFile(FirstLocale) || !LoadCommonMPQFiles(build))
        {
            printf("Fatal error: could not open the required MPQ archives, no maps extracted.\n");
            return 1;
        }

        if (g_lastLoadIncomplete && !CONF_ignoreMissing)
        {
            ReportF("\nFATAL: required world archives are missing/unusable, the maps would be old or incomplete:");
            for (size_t k = 0; k < g_missingRequired.size(); ++k)
                ReportF("   %s", g_missingRequired[k].c_str());
            ReportF("Patch/repair the client (Data/world2.MPQ, expansion1-3.MPQ and Data/wow-update-base-*.MPQ), or use -I to ignore.");
            return 1;
        }

        // Extract maps
        ExtractMapsFromMpq(build);

        // Close MPQs
        SFileCloseArchive(WorldMpq);
        SFileCloseArchive(LocaleMpq);
    }

    // Everything that matters, in a file that can be sent for diagnosis
    {
        std::string reportPath = std::string(output_path) + "/extract_report.txt";
        FILE* rf = fopen(reportPath.c_str(), "w");
        if (rf)
        {
            fprintf(rf, "Map & DBC extractor report (target build %u)\n", CONF_TargetBuild);
            for (size_t i = 0; i < g_report.size(); ++i)
                fprintf(rf, "%s\n", g_report[i].c_str());
            fprintf(rf, "errors=%u invalid_dbc=%u invalid_maps=%u\n", g_extractErrors, g_dbcInvalid, g_mapVerifyFailures);
            fclose(rf);
            printf("Report written to %s\n", reportPath.c_str());
        }
    }

    if (g_extractErrors)
    {
        printf("\n!!! Extraction finished WITH %u ERROR(S) - the output is NOT complete or NOT valid: DO NOT USE IT. See messages above / extract_report.txt !!!\n", g_extractErrors);
        return 1;
    }

    printf("\nExtraction finished without errors.\n");
    return 0;
}
