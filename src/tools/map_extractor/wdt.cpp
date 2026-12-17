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

#include "wdt.h"

u_map_fcc MWMOMagic = { {'O', 'M', 'W', 'M'} };
u_map_fcc MPHDMagic = { {'D', 'H', 'P', 'M'} };
u_map_fcc MAINMagic = { {'N', 'I', 'A', 'M'} };

bool wdt_MWMO::prepareLoadedData()
{
    if (fcc != MWMOMagic.fcc)
        return false;
    return true;
}

bool wdt_MPHD::prepareLoadedData()
{
    if (fcc != MPHDMagic.fcc)
        return false;
    return true;
}

bool wdt_MAIN::prepareLoadedData()
{
    if (fcc != MAINMagic.fcc)
        return false;
    // Cataclysm MAIN has 64x64 entries, each 8 bytes (flags + asyncId).
    return size >= (64u * 64u * 8u);
}

WDT_file::WDT_file()
{
    mphd = 0;
    main = 0;
    wmo  = 0;
}

WDT_file::~WDT_file()
{
    free();
}

void WDT_file::free()
{
    mphd = 0;
    main = 0;
    wmo  = 0;
    FileLoader::free();
}

bool WDT_file::prepareLoadedData()
{
    // Check parent
    if (!FileLoader::prepareLoadedData())
        return false;

    uint8* base = GetData();
    uint8* end = base + GetDataSize();

    if (version->size > GetDataSize() - sizeof(file_MVER))
        return false;

    uint8* mphdPtr = base + version->size + 8;
    if (mphdPtr + 8 > end)
        return false;
    mphd = (wdt_MPHD *)mphdPtr;
    if (mphd->size > static_cast<uint32>(end - (mphdPtr + 8)))
        return false;
    if (!mphd->prepareLoadedData())
        return false;

    uint8* mainPtr = mphdPtr + mphd->size + 8;
    if (mainPtr + 8 > end)
        return false;
    main = (wdt_MAIN *)mainPtr;
    if (main->size > static_cast<uint32>(end - (mainPtr + 8)))
        return false;
    if (!main->prepareLoadedData())
        return false;

    uint8* wmoPtr = mainPtr + main->size + 8;
    if (wmoPtr + 8 <= end)
    {
        wmo = (wdt_MWMO *)wmoPtr;
        if (!wmo->prepareLoadedData())
            wmo = NULL; // optional as of Cataclysm
    }
    else
        wmo = NULL;

    return true;
}
