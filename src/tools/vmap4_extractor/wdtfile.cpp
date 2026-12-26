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
#include "wdtfile.h"
#include "adtfile.h"
#include <cstdio>
#include <cstring>

char * wdtGetPlainName(char * FileName)
{
    char * szTemp;

    if((szTemp = strrchr(FileName, '\\')) != NULL)
        FileName = szTemp + 1;
    return FileName;
}

extern HANDLE WorldMpq;

WDTFile::WDTFile(char* file_name, char* file_name1):WDT(WorldMpq, file_name, false),
    gWmoInstansName(NULL), gWmoNameCount(0), gnWMO(0)
{
    filename.append(file_name1,strlen(file_name1));
    memset(tileExists, 0, sizeof(tileExists));
}

bool WDTFile::init(char* /*map_id*/, unsigned int mapID)
{
    if (WDT.isEof() || WDT.getSize() < 8)
        return false;

    bool mainFound = false;
    bool mwmoFound = false;

    char fourcc[5];
    uint32 size;

    std::string dirname = std::string(szWorkDirWmo) + "/dir_bin";
    FILE *dirfile = fopen(dirname.c_str(), "ab");
    if(!dirfile)
    {
        printf("Can't open dirfile!'%s'\n", dirname.c_str());
        return false;
    }

    while (!WDT.isEof() && WDT.getPos() + 8 <= WDT.getSize())
    {
        if (WDT.read(fourcc, 4) != 4 || WDT.read(&size, 4) != 4)
            break;

        flipcc(fourcc);
        fourcc[4] = 0;

        size_t payload = WDT.getPos();
        if (size > WDT.getSize() - payload)
        {
            printf("Invalid WDT chunk '%s' in %s (size=%u)\n",
                   fourcc, filename.c_str(), size);
            fclose(dirfile);
            return false;
        }

        size_t nextpos = payload + size;

        if (!strcmp(fourcc,"MAIN"))
        {
            const size_t expected = sizeof(uint32) * 2 * 64 * 64;
            if (size < expected)
            {
                printf("Warning: invalid MAIN chunk in %s (size=%u, expected %u)\n",
                       filename.c_str(), size, (unsigned)expected);
            }
            else
            {
                for (uint32 y = 0; y < 64; ++y)
                {
                    for (uint32 x = 0; x < 64; ++x)
                    {
                        uint32 flags = 0;
                        uint32 asyncId = 0;
                        if (WDT.read(&flags, sizeof(flags)) != sizeof(flags) ||
                            WDT.read(&asyncId, sizeof(asyncId)) != sizeof(asyncId))
                        {
                            fclose(dirfile);
                            return false;
                        }
                        (void)asyncId;
                        tileExists[x][y] = (flags & 0x1) != 0;
                    }
                }
                mainFound = true;
            }
        }
        else if (!strcmp(fourcc,"MWMO"))
        {
            mwmoFound = true;
            if (size)
            {
                char *buf = new char[size + 1];
                if (WDT.read(buf, size) != size)
                {
                    delete[] buf;
                    fclose(dirfile);
                    return false;
                }
                buf[size] = '\0';

                size_t count = 0;
                for (size_t pos = 0; pos < size; )
                {
                    const void *nul = memchr(buf + pos, '\0', size - pos);
                    size_t len = nul ? static_cast<const char *>(nul) - (buf + pos) : size - pos;
                    if (len == size - pos)
                        break;
                    ++count;
                    pos += len + 1;
                }

                if (count)
                {
                    gWmoInstansName = new string[count];
                    gWmoNameCount = count;
                    size_t q = 0;
                    for (size_t pos = 0; pos < size && q < count; )
                    {
                        const void *nul = memchr(buf + pos, '\0', size - pos);
                        size_t len = nul ? static_cast<const char *>(nul) - (buf + pos) : size - pos;
                        if (len == size - pos)
                            break;
                        char *name = buf + pos;
                        char *plain = wdtGetPlainName(name);
                        FixNameCase(plain, strlen(plain));
                        FixNameSpaces(plain, strlen(plain));
                        gWmoInstansName[q++] = plain;
                        pos += len + 1;
                    }
                }
                delete[] buf;
            }
        }
        else if (!strcmp(fourcc, "MODF"))
        {
            if (size % 64 != 0)
            {
                printf("Warning: invalid MODF chunk in %s (size=%u)\n",
                       filename.c_str(), size);
            }
            else if (size)
            {
                gnWMO = (int)size / 64;
                if (!mwmoFound || !gWmoInstansName)
                {
                    printf("Warning: MODF present without MWMO in %s\n", filename.c_str());
                    gnWMO = 0;
                }
                else
                {
                    for (int i = 0; i < gnWMO; ++i)
                    {
                        int id = -1;
                        if (WDT.read(&id, 4) != 4)
                        {
                            fclose(dirfile);
                            return false;
                        }
                        // Legacy MODF records reference MWMO by index. We cannot safely
                        // validate an arbitrary index without the MWMO count, so defer
                        // object creation to the original code path only for nonnegative IDs.
                        if (id < 0 || static_cast<size_t>(id) >= gWmoNameCount)
                        {
                            printf("Warning: MODF references invalid MWMO index %d in %s\n",
                                   id, filename.c_str());
                            continue;
                        }
                        WMOInstance inst(WDT, gWmoInstansName[id].c_str(), mapID, 65, 65, dirfile);
                    }
                }
            }
        }

        WDT.seek((int)nextpos);
    }

    WDT.close();
    fclose(dirfile);

    if (!mainFound)
    {
        printf("Warning: MAIN chunk not found in %s\n", filename.c_str());
        return false;
    }
    return true;
}

WDTFile::~WDTFile(void)
{
    WDT.close();
    delete[] gWmoInstansName;
    gWmoInstansName = NULL;
    gWmoNameCount = 0;
    gnWMO = 0;
}

ADTFile* WDTFile::GetMap(int x, int z)
{
    if(!(x>=0 && z >= 0 && x<64 && z<64))
        return NULL;

    if (!tileExists[x][z])
        return NULL;

    char name[512];

    sprintf(name,"World\\Maps\\%s\\%s_%d_%d_obj0.adt", filename.c_str(), filename.c_str(), x, z);
    ADTFile* adt = new ADTFile(name);
    if (!adt->isOpen())
    {
        delete adt;
        return NULL;
    }
    return adt;
}
