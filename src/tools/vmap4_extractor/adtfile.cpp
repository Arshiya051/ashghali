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

#include "vmapexport.h"
#include "adtfile.h"

#include <algorithm>
#include <vector>
#include <cstring>
#include <cstdio>

#ifdef WIN32
#define snprintf _snprintf
#endif

char const* GetPlainName(char const* FileName)
{
    const char * szTemp;

    if((szTemp = strrchr(FileName, '\\')) != NULL)
        FileName = szTemp + 1;
    return FileName;
}

char* GetPlainName(char* FileName)
{
    char * szTemp;

    if((szTemp = strrchr(FileName, '\\')) != NULL)
        FileName = szTemp + 1;
    return FileName;
}

void FixNameCase(char* name, size_t len)
{
    if (!len || !memchr(name, '.', len))
        return;

    char* ptr = name + len - 1;

    //extension in lowercase
    for (; *ptr != '.'; --ptr)
        *ptr |= 0x20;

    for (; ptr >= name; --ptr)
    {
        if (ptr > name && *ptr >= 'A' && *ptr <= 'Z' && isalpha(*(ptr - 1)))
            *ptr |= 0x20;
        else if ((ptr == name || !isalpha(*(ptr - 1))) && *ptr >= 'a' && *ptr <= 'z')
            *ptr &= ~0x20;
    }
}

void FixNameSpaces(char* name, size_t len)
{
    for (size_t i=0; i<len-3; i++)
    {
        if(name[i] == ' ')
            name[i] = '_';
    }
}

char* GetExtension(char* FileName)
{
    if (char* szTemp = strrchr(FileName, '.'))
        return szTemp;
    return NULL;
}

// Resolve a MDDF/MODF name id. Cataclysm ADTs reference names through the
// MMID/MWID offset tables; fall back to the plain sequential index when a
// table is missing.
static char const* ResolveName(std::vector<std::string> const& names, std::vector<uint32> const& nameOfs,
    std::vector<uint32> const& idTable, bool haveIdTable, uint32 id)
{
    if (haveIdTable)
    {
        if (id >= idTable.size())
            return NULL;
        uint32 ofs = idTable[id];
        for (size_t i = 0; i < nameOfs.size(); ++i)
            if (nameOfs[i] == ofs)
                return names[i].c_str();
        return NULL;
    }
    if (id >= names.size())
        return NULL;
    return names[id].c_str();
}

extern HANDLE WorldMpq;

ADTFile::ADTFile(char* filename) : ADT(WorldMpq, filename, false)
{
    Adtfilename.append(filename);
}

bool ADTFile::init(uint32 map_num, uint32 tileX, uint32 tileY)
{
    if(ADT.isEof ())
        return false;

    uint32 size;

    string xMap;
    string yMap;

    Adtfilename.erase(Adtfilename.find(".adt"),4);
    string TempMapNumber;
    TempMapNumber = Adtfilename.substr(Adtfilename.length()-6,6);
    xMap = TempMapNumber.substr(TempMapNumber.find("_")+1,(TempMapNumber.find_last_of("_")-1) - (TempMapNumber.find("_")));
    yMap = TempMapNumber.substr(TempMapNumber.find_last_of("_")+1,(TempMapNumber.length()) - (TempMapNumber.find_last_of("_")));
    Adtfilename.erase((Adtfilename.length()-xMap.length()-yMap.length()-2), (xMap.length()+yMap.length()+2));
    //string AdtMapNumber = xMap + ' ' + yMap + ' ' + GetPlainName((char*)Adtfilename.c_str());
    //printf("Processing map %s...\n", AdtMapNumber.c_str());
    //printf("MapNumber = %s\n", TempMapNumber.c_str());
    //printf("xMap = %s\n", xMap.c_str());
    //printf("yMap = %s\n", yMap.c_str());

    std::string dirname = std::string(szWorkDirWmo) + "/dir_bin";
    FILE *dirfile;
    dirfile = fopen(dirname.c_str(), "ab");
    if(!dirfile)
    {
        printf("Can't open dirfile!'%s'\n", dirname.c_str());
        return false;
    }

    std::vector<std::string> modelNames, wmoNames;
    std::vector<uint32> modelNameOfs, wmoNameOfs, modelIdTable, wmoIdTable;
    bool haveModelIdTable = false, haveWmoIdTable = false;

    while (!ADT.isEof())
    {
        char fourcc[5];
        ADT.read(&fourcc,4);
        ADT.read(&size, 4);
        flipcc(fourcc);
        fourcc[4] = 0;

        size_t nextpos = ADT.getPos() + size;

        if (!strcmp(fourcc,"MCIN"))
        {
        }
        else if (!strcmp(fourcc,"MTEX"))
        {
        }
        else if (!strcmp(fourcc,"MMDX"))
        {
            modelNames.clear();
            modelNameOfs.clear();
            if (size)
            {
                std::vector<char> buf(size + 1, 0);
                ADT.read(&buf[0], size);
                size_t pos = 0;
                while (pos < size)
                {
                    char* p = &buf[pos];
                    size_t len = strlen(p);
                    if (len == 0)
                    {
                        ++pos;
                        continue;
                    }

                    std::string path(p);

                    char* s = GetPlainName(p);
                    FixNameCase(s, strlen(s));
                    FixNameSpaces(s, strlen(s));

                    modelNames.push_back(s);
                    modelNameOfs.push_back(uint32(pos));

                    ExtractSingleModel(path);

                    pos += len + 1;
                }
            }
        }
        else if (!strcmp(fourcc,"MMID"))
        {
            // MDDF.nameId indexes this table; each entry is an offset into MMDX
            modelIdTable.clear();
            for (uint32 i = 0; i < size / 4; ++i)
            {
                uint32 ofs = 0;
                ADT.read(&ofs, 4);
                modelIdTable.push_back(ofs);
            }
            haveModelIdTable = true;
        }
        else if (!strcmp(fourcc,"MWMO"))
        {
            wmoNames.clear();
            wmoNameOfs.clear();
            if (size)
            {
                std::vector<char> buf(size + 1, 0);
                ADT.read(&buf[0], size);
                size_t pos = 0;
                while (pos < size)
                {
                    char* p = &buf[pos];
                    size_t len = strlen(p);
                    if (len == 0)
                    {
                        ++pos;
                        continue;
                    }

                    char* s = GetPlainName(p);
                    FixNameCase(s, strlen(s));
                    FixNameSpaces(s, strlen(s));

                    wmoNames.push_back(s);
                    wmoNameOfs.push_back(uint32(pos));

                    pos += len + 1;
                }
            }
        }
        else if (!strcmp(fourcc,"MWID"))
        {
            wmoIdTable.clear();
            for (uint32 i = 0; i < size / 4; ++i)
            {
                uint32 ofs = 0;
                ADT.read(&ofs, 4);
                wmoIdTable.push_back(ofs);
            }
            haveWmoIdTable = true;
        }
        //======================
        else if (!strcmp(fourcc,"MDDF"))
        {
            nMDX = (int)size / 36;
            for (int i = 0; i < nMDX; ++i)
            {
                size_t entryStart = ADT.getPos();
                uint32 id = 0;
                ADT.read(&id, 4);
                char const* name = ResolveName(modelNames, modelNameOfs, modelIdTable, haveModelIdTable, id);
                if (name)
                    ModelInstance inst(ADT, name, map_num, tileX, tileY, dirfile);
                else
                    printf("[VMAP-WARN] MDDF entry %d of map %u tile %u,%u references unknown model id %u\n", i, map_num, tileX, tileY, id);
                ADT.seek(int(entryStart + 36));
            }
        }
        else if (!strcmp(fourcc,"MODF"))
        {
            nWMO = (int)size / 64;
            for (int i = 0; i < nWMO; ++i)
            {
                size_t entryStart = ADT.getPos();
                uint32 id = 0;
                ADT.read(&id, 4);
                char const* name = ResolveName(wmoNames, wmoNameOfs, wmoIdTable, haveWmoIdTable, id);
                if (name)
                    WMOInstance inst(ADT, name, map_num, tileX, tileY, dirfile);
                else
                    printf("[VMAP-WARN] MODF entry %d of map %u tile %u,%u references unknown wmo id %u\n", i, map_num, tileX, tileY, id);
                ADT.seek(int(entryStart + 64));
            }
        }

        //======================
        ADT.seek(nextpos);
    }

    ADT.close();
    fclose(dirfile);
    return true;
}

bool ADTFile::isOpen() const
{
    return !ADT.isEof();
}

ADTFile::~ADTFile()
{
    ADT.close();
}
