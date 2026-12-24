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
#include <cstdio>
#include <iostream>
#include <vector>
#include <list>
#include <errno.h>

#ifdef WIN32
    #include <Windows.h>
    #include <sys/stat.h>
    #include <direct.h>
    #define mkdir _mkdir
#else
    #include <sys/stat.h>
    #ifndef ERROR_PATH_NOT_FOUND
    #define ERROR_PATH_NOT_FOUND ERROR_FILE_NOT_FOUND
    #endif
#endif

#undef min
#undef max

//#pragma warning(disable : 4505)
//#pragma comment(lib, "Winmm.lib")

#include <map>

//From Extractor
#include "adtfile.h"
#include "wdtfile.h"
#include "dbcfile.h"
#include "wmo.h"
#include "mpqfile.h"

#include "vmapexport.h"

//------------------------------------------------------------------------------
// Defines

#define MPQ_BLOCK_SIZE 0x1000

//-----------------------------------------------------------------------------

HANDLE WorldMpq = NULL;
HANDLE LocaleMpq = NULL;

uint32 CONF_TargetBuild = 15595;              // 4.3.4.15595

// List MPQ for extract maps from
char const* CONF_mpq_list[]=
{
    "world.MPQ",
    "art.MPQ",
    "expansion1.MPQ",
    "expansion2.MPQ",
    "expansion3.MPQ",
    "world2.MPQ",
};

uint32 const Builds[] = {13164, 13205, 13287, 13329, 13596, 13623, 13914, 14007, 14333, 14480, 14545, 15005, 15050, 15211, 15354, 15595, 0};
#define LAST_DBC_IN_DATA_BUILD 13623    // after this build mpqs with dbc are back to locale folder
#define NEW_BASE_SET_BUILD  15211

// Extra patch archives on top of the official 4.3.4.15595 chain (see map_extractor). Always applied last.
uint32 const ExtraBuilds[] = {15601, 0};
bool CONF_useExtraPatches = true;

#define LOCALES_COUNT 12

char const* Locales[LOCALES_COUNT] =
{
    "enGB", "enUS",
    "deDE", "esES",
    "frFR", "koKR",
    "zhCN", "zhTW",
    "enCN", "enTW",
    "esMX", "ruRU"
};

TCHAR const* LocalesT[LOCALES_COUNT] =
{
    _T("enGB"), _T("enUS"),
    _T("deDE"), _T("esES"),
    _T("frFR"), _T("koKR"),
    _T("zhCN"), _T("zhTW"),
    _T("enCN"), _T("enTW"),
    _T("esMX"), _T("ruRU"),
};

typedef struct
{
    char name[64];
    unsigned int id;
}map_id;

map_id * map_ids;
uint16 *LiqType = 0;
uint32 map_count;
char output_path[128]=".";
char input_path[1024]=".";
bool preciseVectorData = false;

// Extraction counters distinguish valid cached files from newly generated output.
static uint32 s_wmoFilesSeen = 0, s_wmoRootsSeen = 0;
static uint32 s_wmoRootsReused = 0, s_wmoRootsExtracted = 0, s_wmoRootsFailed = 0;
static uint32 s_wmoGroupsWritten = 0, s_wmoGroupsFailed = 0;

// Constants

//static const char * szWorkDirMaps = ".\\Maps";
const char* szWorkDirWmo = "./Buildings";
const char* szRawVMAPMagic = "VMAP041";

bool LoadLocaleMPQFile(int locale)
{
    bool complete = true;
    bool const required = CONF_TargetBuild >= NEW_BASE_SET_BUILD;
    TCHAR buff[2048];
    memset(buff, 0, sizeof(buff));
    _stprintf(buff, _T("%s%s/locale-%s.MPQ"), input_path, LocalesT[locale], LocalesT[locale]);
    if (!SFileOpenArchive(buff, 0, MPQ_OPEN_READ_ONLY, &LocaleMpq))
    {
        if (GetLastError() != ERROR_PATH_NOT_FOUND)
        {
            _tprintf(_T("Loading %s locale MPQs\n"), LocalesT[locale]);
            _tprintf(_T("Cannot open archive %s\n"), buff);
        }
        return false;
    }

    _tprintf(_T("Loading %s locale MPQs\n"), LocalesT[locale]);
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
            _stprintf(buff, _T("%s%s/wow-update-%s-%u.MPQ"), input_path, LocalesT[locale], LocalesT[locale], Builds[i]);
        }
        else
        {
            prefix = Locales[locale];
            _stprintf(buff, _T("%swow-update-%u.MPQ"), input_path, Builds[i]);
        }

        if (!SFileOpenPatchArchive(LocaleMpq, buff, prefix, 0))
        {
            DWORD error = GetLastError();
            if (required)
            {
                _tprintf(_T("[MISSING] Required locale patch archive %s (StormLib error %lu)\n"), buff, (unsigned long)error);
                complete = false;
            }
            else if (error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND)
                _tprintf(_T("Cannot open optional patch archive %s (StormLib error %lu)\n"), buff, (unsigned long)error);
            continue;
        }
        else
            _tprintf(_T("[OK] Loaded locale patch %s\n"), buff);
    }

    if (CONF_useExtraPatches)
    {
        for (int x = 0; ExtraBuilds[x]; ++x)
        {
            memset(buff, 0, sizeof(buff));
            _stprintf(buff, _T("%s%s/wow-update-%s-%u.MPQ"), input_path, LocalesT[locale], LocalesT[locale], ExtraBuilds[x]);
            if (SFileOpenPatchArchive(LocaleMpq, buff, "", 0))
                _tprintf(_T("Loaded extra patch %s\n"), buff);

            memset(buff, 0, sizeof(buff));
            _stprintf(buff, _T("%swow-update-base-%u.MPQ"), input_path, ExtraBuilds[x]);
            if (SFileOpenPatchArchive(LocaleMpq, buff, "", 0))
                _tprintf(_T("Loaded extra patch %s\n"), buff);
        }
    }

    printf("\n");
    if (!complete)
    {
        SFileCloseArchive(LocaleMpq);
        LocaleMpq = NULL;
        return false;
    }
    return true;
}

bool LoadCommonMPQFiles(uint32 build)
{
    TCHAR filename[2048];
    _stprintf(filename, _T("%sworld.MPQ"), input_path);
    _tprintf(_T("Loading common MPQ files\n"));
    if (!SFileOpenArchive(filename, 0, MPQ_OPEN_READ_ONLY, &WorldMpq))
    {
        _tprintf(_T("[FATAL] Cannot open required archive %s (StormLib error %lu)\n"), filename, (unsigned long)GetLastError());
        return false;
    }

    bool complete = true;
    int count = sizeof(CONF_mpq_list) / sizeof(char*);
    for (int i = 1; i < count; ++i)
    {
        if (build < 15211 && !strcmp("world2.MPQ", CONF_mpq_list[i]))   // 4.3.2 and higher MPQ
            continue;

        _stprintf(filename, _T("%s%s"), input_path, CONF_mpq_list[i]);
        if (!SFileOpenPatchArchive(WorldMpq, filename, "", 0))
        {
            _tprintf(_T("[MISSING] Required world archive %s (StormLib error %lu)\n"), filename, (unsigned long)GetLastError());
            complete = false;
        }
        else
            _tprintf(_T("[OK] Loaded %s\n"), filename);
    }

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
            _stprintf(filename, _T("%swow-update-base-%u.MPQ"), input_path, Builds[i]);
        }
        else
        {
            prefix = "base";
            _stprintf(filename, _T("%swow-update-%u.MPQ"), input_path, Builds[i]);
        }

        if (!SFileOpenPatchArchive(WorldMpq, filename, prefix, 0))
        {
            DWORD error = GetLastError();
            if (CONF_TargetBuild >= NEW_BASE_SET_BUILD)
            {
                _tprintf(_T("[MISSING] Required world patch archive %s (StormLib error %lu)\n"), filename, (unsigned long)error);
                complete = false;
            }
            else if (error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND)
                _tprintf(_T("Cannot open optional patch archive %s (StormLib error %lu)\n"), filename, (unsigned long)error);
            continue;
        }
        else
            _tprintf(_T("[OK] Loaded %s\n"), filename);
    }

    // Extra patches (15601 ...): applied last = highest priority
    if (CONF_useExtraPatches)
    {
        for (int x = 0; ExtraBuilds[x]; ++x)
        {
            memset(filename, 0, sizeof(filename));
            _stprintf(filename, _T("%swow-update-base-%u.MPQ"), input_path, ExtraBuilds[x]);
            if (SFileOpenPatchArchive(WorldMpq, filename, "", 0))
                _tprintf(_T("Loaded extra patch %s\n"), filename);
            else
                _tprintf(_T("Extra patch not present/usable: %s\n"), filename);
        }
    }

    printf("\n");
    if (!complete)
    {
        SFileCloseArchive(WorldMpq);
        WorldMpq = NULL;
        return false;
    }
    return true;
}


// Local testing functions

bool FileExists(const char* file)
{
    if (FILE* n = fopen(file, "rb"))
    {
        fclose(n);
        return true;
    }
    return false;
}

static bool IsValidRawVMapFile(const char* file, uint32 expectedGroups)
{
    FILE* input = fopen(file, "rb");
    if (!input)
        return false;

    char magic[8];
    uint32 vectorCount = 0, groupCount = 0, rootId = 0;
    bool valid = fread(magic, 1, sizeof(magic), input) == sizeof(magic) &&
        memcmp(magic, szRawVMAPMagic, sizeof(magic)) == 0 &&
        fread(&vectorCount, sizeof(vectorCount), 1, input) == 1 &&
        fread(&groupCount, sizeof(groupCount), 1, input) == 1 &&
        fread(&rootId, sizeof(rootId), 1, input) == 1;
    (void)rootId;

    if (fseek(input, 0, SEEK_END) != 0)
        valid = false;
    long fileSize = valid ? ftell(input) : -1;
    if (fileSize < 20 || groupCount != expectedGroups || groupCount > 4096 || vectorCount > 100000000 ||
        (uint64)fileSize < 20 + (uint64)groupCount * 72)
        valid = false;

    fclose(input);
    return valid;
}

void strToLower(char* str)
{
    while(*str)
    {
        *str=tolower(*str);
        ++str;
    }
}

// copied from contrib/extractor/System.cpp
void ReadLiquidTypeTableDBC()
{
    printf("Read LiquidType.dbc file...");

    DBCFile dbc(LocaleMpq, "DBFilesClient\\LiquidType.dbc");
    if(!dbc.open() || !dbc.getRecordCount())
    {
        printf("Fatal error: Invalid or empty LiquidType.dbc file!\n");
        exit(1);
    }

    size_t LiqType_count = dbc.getRecordCount();
    size_t LiqType_maxid = dbc.getRecord(LiqType_count - 1).getUInt(0);
    LiqType = new uint16[LiqType_maxid + 1];
    memset(LiqType, 0xff, (LiqType_maxid + 1) * sizeof(uint16));

    for(uint32 x = 0; x < LiqType_count; ++x)
        LiqType[dbc.getRecord(x).getUInt(0)] = dbc.getRecord(x).getUInt(3);

    printf("Done! (%u LiqTypes loaded)\n", (unsigned int)LiqType_count);
}

bool ExtractWmo()
{
    bool success = false;
    uint32 failures = 0;
    s_wmoFilesSeen = s_wmoRootsSeen = s_wmoRootsReused = 0;
    s_wmoRootsExtracted = s_wmoRootsFailed = 0;
    s_wmoGroupsWritten = s_wmoGroupsFailed = 0;
    printf("\n[VMAP] Scanning MPQ archives for WMO files...\n");

    //const char* ParsArchiveNames[] = {"patch-2.MPQ", "patch.MPQ", "common.MPQ", "expansion.MPQ"};

    SFILE_FIND_DATA data;
    HANDLE find = SFileFindFirstFile(WorldMpq, "*.wmo", &data, NULL);
    if (find != NULL)
    {
        do
        {
            ++s_wmoFilesSeen;
            std::string str = data.cFileName;
            //printf("Extracting wmo %s\n", str.c_str());
            if (!ExtractSingleWmo(str))
                ++failures;
            else
                success = true;
        }
        while (SFileFindNextFile(find, &data));
    }
    if (find)
        SFileFindClose(find);

    printf("[VMAP] WMO archive entries=%u, root WMOs=%u, reused valid cache=%u, newly extracted=%u, failed=%u, groups written=%u, groups failed=%u\n",
        s_wmoFilesSeen, s_wmoRootsSeen, s_wmoRootsReused, s_wmoRootsExtracted,
        s_wmoRootsFailed, s_wmoGroupsWritten, s_wmoGroupsFailed);
    if (!s_wmoRootsSeen)
        printf("[VMAP-WARN] No root WMO files found in loaded MPQ archives.\n");
    return success && s_wmoRootsSeen != 0 && failures == 0;
}

bool ExtractSingleWmo(std::string& fname)
{
    // Copy files from archive

    char szLocalFile[1024];
    const char * plain_name = GetPlainName(fname.c_str());
    sprintf(szLocalFile, "%s/%s", szWorkDirWmo, plain_name);
    FixNameCase(szLocalFile,strlen(szLocalFile));

    int p = 0;
    // Select root WMO files; group WMO files are emitted as part of their root.
    char const* rchr = strrchr(plain_name, '_');
    if (rchr != NULL)
    {
        char cpy[4];
        memcpy(cpy, rchr, 4);
        for (int i = 0; i < 4; ++i)
        {
            int m = cpy[i];
            if (isdigit(m))
                p++;
        }
    }

    if (p == 3)
        return true;

    ++s_wmoRootsSeen;
    if ((s_wmoRootsSeen % 250) == 0)
        printf("[VMAP] WMO roots scanned: %u (reused=%u, extracted=%u, failed=%u)\n",
            s_wmoRootsSeen, s_wmoRootsReused, s_wmoRootsExtracted, s_wmoRootsFailed);

    WMORoot froot(fname);
    if(!froot.open())
    {
        printf("[VMAP-ERROR] Cannot open root WMO: %s\n", fname.c_str());
        ++s_wmoRootsFailed;
        return false;
    }

    // Existing raw files are reusable only if their header and group count match the source WMO.
    if (IsValidRawVMapFile(szLocalFile, froot.nGroups))
    {
        ++s_wmoRootsReused;
        s_wmoGroupsWritten += froot.nGroups;
        return true;
    }
    if (FileExists(szLocalFile))
    {
        printf("[VMAP-REBUILD] Removing invalid/incomplete cached WMO: %s\n", szLocalFile);
        remove(szLocalFile);
    }

    bool file_ok = true;
    std::cout << "Extracting " << fname << std::endl;
    FILE *output = fopen(szLocalFile,"wb");
    if(!output)
    {
        printf("[VMAP-ERROR] Cannot create raw WMO output: %s\n", szLocalFile);
        ++s_wmoRootsFailed;
        return false;
    }
    if (!froot.ConvertToVMAPRootWmo(output) || ferror(output))
    {
        fclose(output);
        remove(szLocalFile);
        ++s_wmoRootsFailed;
        return false;
    }
    int Wmo_nVertices = 0;
    uint32 groupsWritten = 0;
    uint32 groupsFailed = 0;
    //printf("root has %d groups\n", froot->nGroups);
    for (uint32 i = 0; i < froot.nGroups; ++i)
    {
        char temp[1024];
        strncpy(temp, fname.c_str(), sizeof(temp) - 1);
        temp[sizeof(temp) - 1] = 0;
        if (fname.length() >= 4 && fname.length() < sizeof(temp))
            temp[fname.length() - 4] = 0;
        char groupFileName[1100];
        sprintf(groupFileName, "%s_%03u.wmo", temp, i);

        std::string s = groupFileName;
        WMOGroup fgroup(s);
        if (!fgroup.open())
        {
            // A missing group would create a hole in collision geometry; reject the whole WMO instead.
            printf("[VMAP-WARN] %s: group %u (%s) could not be read, skipped\n", plain_name, i, groupFileName);
            ++groupsFailed;
            ++s_wmoGroupsFailed;
            continue;
        }

        int groupResult = fgroup.ConvertToVMAPGroupWmo(output, &froot, preciseVectorData);
        if (groupResult < 0 || ferror(output))
        {
            printf("[VMAP-ERROR] %s: failed while writing group %u\n", plain_name, i);
            ++groupsFailed;
            ++s_wmoGroupsFailed;
            continue;
        }
        Wmo_nVertices += groupResult;
        ++groupsWritten;
    }

    if (groupsWritten == 0 && froot.nGroups != 0)
        file_ok = false;
    if (groupsFailed != 0)
        file_ok = false;

    // Patch the final header only after every group has been converted.
    if (fseek(output, 8, SEEK_SET) != 0 ||
        fwrite(&Wmo_nVertices, sizeof(int), 1, output) != 1 ||
        fwrite(&groupsWritten, sizeof(uint32), 1, output) != 1)
        file_ok = false;
    if (fflush(output) != 0)
        file_ok = false;
    if (fclose(output) != 0)
        file_ok = false;

    if (!file_ok || !IsValidRawVMapFile(szLocalFile, froot.nGroups))
    {
        printf("[VMAP-ERROR] %s: incomplete raw WMO output; removing it\n", plain_name);
        remove(szLocalFile);
        ++s_wmoRootsFailed;
        return false;
    }
    ++s_wmoRootsExtracted;
    s_wmoGroupsWritten += groupsWritten;
    return true;
}

bool ParsMapFiles()
{
    char fn[512];
    uint32 adtErrors = 0;
    uint32 adtTilesFound = 0;
    uint32 adtTilesExtracted = 0;
    //char id_filename[64];
    char id[10];
    unsigned int mapsProcessed = 0;
    unsigned int missingWdt = 0;
    unsigned int invalidWdt = 0;
    for (unsigned int i=0; i<map_count; ++i)
    {
        sprintf(id,"%03u",map_ids[i].id);
        sprintf(fn,"World\\Maps\\%s\\%s.wdt", map_ids[i].name, map_ids[i].name);
        WDTFile WDT(fn,map_ids[i].name);
        if(WDT.init(id, map_ids[i].id))
        {
            ++mapsProcessed;
            printf("Processing Map %u\n[", map_ids[i].id);
            for (int x=0; x<64; ++x)
            {
                for (int y=0; y<64; ++y)
                {
                    if (ADTFile *ADT = WDT.GetMap(x,y))
                    {
                        ++adtTilesFound;
                        //sprintf(id_filename,"%02u %02u %03u",x,y,map_ids[i].id);//!!!!!!!!!
                        if (!ADT->init(map_ids[i].id, x, y))
                        {
                            ++adtErrors;
                            printf("\n[VMAP-ERROR] Failed to initialize ADT: map=%u tile=%u,%u\n",
                                   map_ids[i].id, x, y);
                        }
                        else
                            ++adtTilesExtracted;
                        delete ADT;
                    }
                }
                printf("#");
                fflush(stdout);
            }
            printf("]\n");
        }
        else if (WDT.isMissing())
        {
            ++missingWdt;
            printf("[SKIP] WDT not present in client: %s\n", fn);
        }
        else
        {
            ++invalidWdt;
            printf("[VMAP-ERROR] WDT exists but is invalid/unreadable: %s\n", fn);
        }
    }
    printf("\nVMAP map summary: Map.dbc entries=%u, processed=%u, missing WDT=%u, invalid WDT=%u, ADT tiles found=%u, extracted=%u, ADT errors=%u\n",
           map_count, mapsProcessed, missingWdt, invalidWdt, adtTilesFound, adtTilesExtracted, adtErrors);
    return invalidWdt == 0 && adtErrors == 0;
}

void getGamePath()
{
#ifdef _WIN32
    strcpy(input_path,"Data\\");
#else
    strcpy(input_path,"Data/");
#endif
}

bool processArgv(int argc, char ** argv, const char *versionString)
{
    bool result = true;
    bool hasInputPathParam = false;
    preciseVectorData = false;

    for(int i = 1; i < argc; ++i)
    {
        if(strcmp("-s",argv[i]) == 0)
        {
            preciseVectorData = false;
        }
        else if(strcmp("-d",argv[i]) == 0)
        {
            if((i+1)<argc)
            {
                if (argv[i + 1][0] == '\\0')
                {
                    result = false;
                    break;
                }
                size_t inputLen = strlen(argv[i+1]);
                if (inputLen == 0 || inputLen + 2 >= sizeof(input_path))
                {
                    printf("Input path is empty or too long (maximum %u characters).\n", (unsigned int)(sizeof(input_path) - 2));
                    result = false;
                    break;
                }
                hasInputPathParam = true;
                memcpy(input_path, argv[i+1], inputLen + 1);
                if (input_path[inputLen - 1] != '\\' && input_path[inputLen - 1] != '/')
                    strcat(input_path, "/");
                ++i;
            }
            else
            {
                result = false;
            }
        }
        else if(strcmp("-?", argv[i]) == 0)
        {
            result = false;
        }
        else if(strcmp("-l",argv[i]) == 0)
        {
            preciseVectorData = true;
        }
        else if(strcmp("-X",argv[i]) == 0)
        {
            CONF_useExtraPatches = false;
        }
        else if(strcmp("-b",argv[i]) == 0)
        {
            if (i + 1 < argc)                            // all ok
                CONF_TargetBuild = atoi(argv[i++ + 1]);
        }
        else
        {
            result = false;
            break;
        }
    }

    if(!result)
    {
        printf("Extract %s.\n",versionString);
        printf("%s [-?][-s][-l][-d <path>]\n", argv[0]);
        printf("   -s : (default) small size (data size optimization), ~500MB less vmap data.\n");
        printf("   -l : large size, ~500MB more vmap data. (might contain more details)\n");
        printf("   -d <path>: Path to the vector data source folder.\n");
        printf("   -b : target build (default %u)\n", CONF_TargetBuild);
        printf("   -X : do NOT load the extra patch archives (wow-update-base-15601.MPQ)\n");
        printf("   -? : This message.\n");
    }

    if(!hasInputPathParam)
        getGamePath();

    return result;
}


//xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx
// Main
//
// The program must be run with two command line arguments
//
// Arg1 - The source MPQ name (for testing reading and file find)
// Arg2 - Listfile name
//

int main(int argc, char ** argv)
{
    bool success=true;
    const char *versionString = "V4.00 2012_02";

    // Use command line arguments, when some
    if (!processArgv(argc, argv, versionString))
        return 1;

    printf("[VMAP-START] Extract %s. Beginning work.\n", versionString);
    printf("[VMAP] Target build=%u, input data=%s, raw Buildings output=%s\n",
        CONF_TargetBuild, input_path, szWorkDirWmo);
    printf("[VMAP] Existing valid raw WMO files can be reused; the final summary separates reused and newly extracted files.\n");

    // dir and dir_bin are per-run indexes. Do not append a second extraction to stale indexes.
    // Raw *.wmo files may remain in Buildings and are validated/reused by ExtractSingleWmo.
    {
        std::string sdir = std::string(szWorkDirWmo) + "/dir";
        std::string sdir_bin = std::string(szWorkDirWmo) + "/dir_bin";
        struct stat status;
        bool hasDir = stat(sdir.c_str(), &status) == 0;
        bool hasDirBin = stat(sdir_bin.c_str(), &status) == 0;
        if (hasDir || hasDirBin)
        {
            printf("[VMAP-ABORT] Previous extraction index detected: %s%s\n",
                hasDir ? "Buildings/dir" : "",
                hasDirBin ? " Buildings/dir_bin" : "");
            printf("[VMAP-ABORT] Move or rename these index files before starting a fresh extraction. Keep raw *.wmo files; valid ones can be reused.\n");
            return 2;
        }
    }
    //xxxxxxxxxxxxxxxxxxxxxxxxxxxxxx
    // Create the working directory
    if (mkdir(szWorkDirWmo
#if defined(__linux__) || defined(__APPLE__)
                    , 0711
#endif
                    ))
            success = (errno == EEXIST);

    if (!LoadCommonMPQFiles(CONF_TargetBuild))
    {
        printf("[FATAL] Required world archives are missing or unusable. Repair the client before extracting VMaps.\n");
        return 1;
    }

    for (int i = 0; i < LOCALES_COUNT; ++i)
    {
        //Open MPQs
        if (!LoadLocaleMPQFile(i))
        {
            if (GetLastError() != ERROR_PATH_NOT_FOUND)
                printf("Unable to load complete %s locale archive chain!\n", Locales[i]);
            continue;
        }

        printf("Detected and using locale: %s\n", Locales[i]);
        break;
    }

    if (!LocaleMpq)
    {
        printf("[FATAL] No locale has a complete required patch chain. Repair the client before extracting VMaps.\n");
        SFileCloseArchive(WorldMpq);
        WorldMpq = NULL;
        return 1;
    }

    ReadLiquidTypeTableDBC();

    // extract data
    if (success)
        success = ExtractWmo();

    //xxxxxxxxxxxxxxxxxxxxxxxxxxxxxx
    //map.dbc
    if (success)
    {
        DBCFile * dbc = new DBCFile(LocaleMpq, "DBFilesClient\\Map.dbc");
        if (!dbc->open())
        {
            delete dbc;
            printf("FATAL ERROR: Map.dbc not found in data file.\n");
            return 1;
        }
        map_count=dbc->getRecordCount ();
        map_ids=new map_id[map_count];
        for (unsigned int x=0;x<map_count;++x)
        {
            map_ids[x].id=dbc->getRecord (x).getUInt(0);
            strcpy(map_ids[x].name,dbc->getRecord(x).getString(1));
            printf("Map - %s\n",map_ids[x].name);
        }


        delete dbc;
        success = ParsMapFiles();
        delete [] map_ids;
        // Extract models, listed in GameObjectDisplayInfo.dbc only after all map/ADT tiles passed.
        if (success)
            ExtractGameobjectModels();
    }

    SFileCloseArchive(LocaleMpq);
    SFileCloseArchive(WorldMpq);

    printf("\n");
    if (!success)
    {
        printf("[VMAP-FAILED] Extract %s did NOT complete. Precise vector data=%d.\n", versionString, preciseVectorData);
        delete [] LiqType;
        return 1;
    }

    printf("[VMAP-OK] Extract %s completed.\n",versionString);
    delete [] LiqType;
    return 0;
}
