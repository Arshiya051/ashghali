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

#include "loadlib.h"
#include <cstdio>
#include <new>

u_map_fcc MverMagic = { {'R','E','V','M'} };

FileLoader::FileLoader()
{
    data = 0;
    data_size = 0;
    version = 0;
    openError = 0;
}

FileLoader::~FileLoader()
{
    free();
}

bool FileLoader::loadFile(HANDLE mpq, char const* filename, bool log)
{
    free();
    openError = 0;
    HANDLE file;
    if (!SFileOpenFileEx(mpq, filename, SFILE_OPEN_PATCHED_FILE, &file))
    {
        openError = (uint32)GetLastError();
        if (log)
            printf("No such file %s\n", filename);
        return false;
    }

    data_size = SFileGetFileSize(file, NULL);
    // SFILE_INVALID_SIZE (0xFFFFFFFF) means the size query failed; never try to allocate that
    if (data_size == 0xFFFFFFFFu || data_size < sizeof(file_MVER))
    {
        printf("Error loading %s: file is too small or its size is unreadable.\n", filename);
        data_size = 0;
        SFileCloseFile(file);
        return false;
    }

    data = new (std::nothrow) uint8[data_size];
    if (!data)
    {
        printf("Error loading %s: out of memory (%lu bytes).\n", filename, (unsigned long)data_size);
        data_size = 0;
        SFileCloseFile(file);
        return false;
    }
    DWORD bytesRead = 0;
    if (!SFileReadFile(file, data, data_size, &bytesRead, NULL) || bytesRead != data_size)
    {
        printf("Error loading %s: short/failed MPQ read (%lu/%lu bytes).\n",
               filename, (unsigned long)bytesRead, (unsigned long)data_size);
        SFileCloseFile(file);
        free();
        return false;
    }

    if (prepareLoadedData())
    {
        SFileCloseFile(file);
        return true;
    }

    printf("Error loading %s\n", filename);
    SFileCloseFile(file);
    free();

    return false;
}

bool FileLoader::prepareLoadedData()
{
    // Check version safely before dereferencing any following chunks.
    if (!data || data_size < sizeof(file_MVER))
        return false;

    version = (file_MVER *) data;
    if (version->fcc != MverMagic.fcc)
        return false;
    if (version->size != sizeof(file_MVER) - 8)
        return false;
    if (version->ver != FILE_FORMAT_VERSION)
        return false;
    return true;
}

void FileLoader::free()
{
    if (data) delete[] data;
    data = 0;
    data_size = 0;
    version = 0;
}
