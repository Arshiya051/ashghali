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

#include "adt.h"
#include <cstring>

// Helper
int holetab_h[4] = {0x1111, 0x2222, 0x4444, 0x8888};
int holetab_v[4] = {0x000F, 0x00F0, 0x0F00, 0xF000};

u_map_fcc MHDRMagic = { {'R','D','H','M'} };
u_map_fcc MCINMagic = { {'N','I','C','M'} };
u_map_fcc MH2OMagic = { {'O','2','H','M'} };
u_map_fcc MCNKMagic = { {'K','N','C','M'} };
u_map_fcc MCVTMagic = { {'T','V','C','M'} };
u_map_fcc MCLQMagic = { {'Q','L','C','M'} };

bool isHole(int holes, int i, int j)
{
    int testi = i / 2;
    int testj = j / 4;
    if(testi > 3) testi = 3;
    if(testj > 3) testj = 3;
    return (holes & holetab_h[testi] & holetab_v[testj]) != 0;
}

//
// Adt file loader class
//
ADT_file::ADT_file()
{
    a_grid = 0;
}

ADT_file::~ADT_file()
{
    free();
}

void ADT_file::free()
{
    a_grid = 0;
    FileLoader::free();
}

//
// Adt file check function
//
bool ADT_file::prepareLoadedData()
{
    // Check parent
    if (!FileLoader::prepareLoadedData())
        return false;

    uint8* base = GetData();
    uint8* end  = base + GetDataSize();

    // MHDR must be completely inside the file before it is touched
    if (version->size > GetDataSize() - sizeof(file_MVER))
        return false;
    if (8u + version->size + sizeof(adt_MHDR) > GetDataSize())
        return false;

    // Check and prepare MHDR
    a_grid = (adt_MHDR*)(base + 8 + version->size);
    if (!a_grid->prepareLoadedData())
        return false;

    // MH2O (liquid) lives in the root file; make sure it is inside the file before using it
    if (a_grid->offsMH2O)
    {
        uint8* h2o = (uint8*)&a_grid->flags + a_grid->offsMH2O;
        if (h2o < base || h2o + sizeof(adt_MH2O) > end)
            return false;
        adt_MH2O* mh2o = (adt_MH2O*)h2o;
        if (mh2o->size > static_cast<uint32>(end - (h2o + 8)) || mh2o->size < sizeof(adt_MH2O) - 8)
            return false;
        if (!mh2o->prepareLoadedData())
            return false;
    }

    // Since Cataclysm the root ADT has no MCIN: MCNK chunks simply follow each other, in row-major order.
    // Chunks after MHDR are variable-sized; validate every header and size before advancing so a damaged
    // ADT cannot make the extractor walk past EOF.
    uint8* ptr = (uint8*)a_grid + a_grid->size + 8;
    uint32 mcnk_count = 0;
    adt_MCNK* sequential[ADT_CELLS_PER_GRID * ADT_CELLS_PER_GRID];
    memset(sequential, 0, sizeof(sequential));
    memset(cells, 0, sizeof(cells));
    while (ptr + 8 <= end)
    {
        // chunks may start at odd addresses (e.g. after an MH2O with an odd number of depth bytes): never deref as uint32*
        uint32 header, size;
        memcpy(&header, ptr, sizeof(header));
        memcpy(&size, ptr + 4, sizeof(size));
        if (size > static_cast<uint32>(end - (ptr + 8)))
        {
            // truncated trailing chunk: harmless if every MCNK was already found, fatal otherwise
            if (mcnk_count == ADT_CELLS_PER_GRID * ADT_CELLS_PER_GRID)
                break;
            return false;
        }

        if (header == MCNKMagic.fcc)
        {
            if (mcnk_count >= ADT_CELLS_PER_GRID * ADT_CELLS_PER_GRID)
                return false;
            adt_MCNK* cell = (adt_MCNK*)ptr;
            if (!cell->prepareLoadedData())
                return false;
            sequential[mcnk_count] = cell;
            ++mcnk_count;
        }

        ptr += size + 8;
    }

    if (mcnk_count != ADT_CELLS_PER_GRID * ADT_CELLS_PER_GRID)
        return false;

    // Place every chunk where its own header says it belongs (iy = row, ix = column). If those indices are not
    // a clean permutation of 16x16 (damaged header), fall back to the file order, which is what the client writes.
    bool indicesOk = true;
    for (uint32 k = 0; k < mcnk_count && indicesOk; ++k)
    {
        uint32 ix = sequential[k]->ix, iy = sequential[k]->iy;
        if (ix >= ADT_CELLS_PER_GRID || iy >= ADT_CELLS_PER_GRID || cells[iy][ix])
            indicesOk = false;
        else
            cells[iy][ix] = sequential[k];
    }

    if (!indicesOk)
    {
        memset(cells, 0, sizeof(cells));
        for (uint32 k = 0; k < mcnk_count; ++k)
            cells[k / ADT_CELLS_PER_GRID][k % ADT_CELLS_PER_GRID] = sequential[k];
    }

    return true;
}

bool adt_MHDR::prepareLoadedData()
{
    if (fcc != MHDRMagic.fcc)
        return false;

    if (size!=sizeof(adt_MHDR)-8)
        return false;

    // MCIN is deliberately ignored (it does not exist in Cataclysm root files) and MH2O is
    // range-checked by ADT_file::prepareLoadedData, which knows the file bounds.
    return true;
}

bool adt_MCIN::prepareLoadedData()
{
    return fcc == MCINMagic.fcc;
}

bool adt_MH2O::prepareLoadedData()
{
    if (fcc != MH2OMagic.fcc)
        return false;

    // Check liquid data
//    for (int i=0; i<ADT_CELLS_PER_GRID;i++)
//        for (int j=0; j<ADT_CELLS_PER_GRID;j++)

    return true;
}

bool adt_MH2O::isValidLiquidHeader(adt_liquid_header *h)
{
    uint8* chunkData = (uint8*)this + 8;
    uint8* chunkEnd  = chunkData + size;

    if ((uint8*)h < chunkData || (uint8*)h + sizeof(adt_liquid_header) > chunkEnd)
        return false;

    // the liquid rectangle must stay inside the 8x8 cell, otherwise liquid_show/liquid_height overflow
    if (h->width > ADT_CELL_SIZE || h->height > ADT_CELL_SIZE ||
        h->xOffset > ADT_CELL_SIZE || h->yOffset > ADT_CELL_SIZE ||
        h->xOffset + h->width > ADT_CELL_SIZE || h->yOffset + h->height > ADT_CELL_SIZE)
        return false;

    // exists-bitmap (uint64)
    if (h->offsData2a && (size_t)h->offsData2a + sizeof(uint64) > size)
        return false;

    // vertex data: (width+1)*(height+1) heights
    if (h->offsData2b && !((h->formatFlags & 3) == ADT_LIQUID_HEADER_NO_HIGHT))
        if ((size_t)h->offsData2b + (size_t)(h->width + 1) * (h->height + 1) * sizeof(float) > size)
            return false;

    return true;
}

bool adt_MCNK::hasValidMCLQ()
{
    if (!offsMCLQ)
        return false;
    if ((size_t)offsMCLQ + sizeof(adt_MCLQ) > (size_t)size + 8)
        return false;
    return getMCLQ()->prepareLoadedData();
}

bool adt_MCNK::prepareLoadedData()
{
    if (fcc != MCNKMagic.fcc)
        return false;

    // fixed 128 byte header must be present
    if (size < sizeof(adt_MCNK) - 8)
        return false;

    // Check height map: it has to lie completely inside this chunk
    if (offsMCVT)
    {
        if (offsMCVT < sizeof(adt_MCNK) || (size_t)offsMCVT + sizeof(adt_MCVT) > (size_t)size + 8)
            return false;
        if (!getMCVT()->prepareLoadedData())
            return false;
    }

    // MCLQ was replaced by MH2O in WotLK; if the (stale) offset does not point at a real MCLQ, ignore it
    if (offsMCLQ && !hasValidMCLQ())
        offsMCLQ = 0;

    return true;
}

bool adt_MCVT::prepareLoadedData()
{
    if (fcc != MCVTMagic.fcc)
        return false;

    if (size != sizeof(adt_MCVT)-8)
        return false;

    return true;
}

bool adt_MCLQ::prepareLoadedData()
{
    if (fcc != MCLQMagic.fcc)
        return false;

    return true;
}
