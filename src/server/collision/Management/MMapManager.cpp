/*
 * Copyright (C) 2013-2015 DeathCore <http://www.noffearrdeathproject.net/>
 * Copyright (C) 2005-2010 MaNGOS <http://getmangos.com/>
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

#include "MMapManager.h"
#include "Log.h"
#include "World.h"

namespace MMAP
{
    // ######################## MMapManager ########################
    MMapManager::~MMapManager()
    {
        for (MMapDataSet::iterator i = loadedMMaps.begin(); i != loadedMMaps.end(); ++i)
            delete i->second;

        // by now we should not have maps loaded
        // if we had, tiles in MMapData->mmapLoadedTiles, their actual data is lost!
    }

    bool MMapManager::loadMapData(uint32 mapId)
    {
        if (loadedMMaps.find(mapId) != loadedMMaps.end())
            return true;

        std::string fileName = sWorld->GetDataPath() + "mmaps/";
        char mapFile[32];
        snprintf(mapFile, sizeof(mapFile), "%03u.mmap", mapId);
        fileName += mapFile;

        FILE* file = fopen(fileName.c_str(), "rb");
        if (!file)
        {
            sLog->outDebug(LOG_FILTER_MAPS, "MMAP:loadMapData: Could not open '%s'", fileName.c_str());
            return false;
        }

        dtNavMeshParams params;
        bool valid = fread(&params, sizeof(dtNavMeshParams), 1, file) == 1;
        long fileSize = ftell(file);
        fclose(file);

        if (!valid || fileSize != (long)sizeof(dtNavMeshParams) ||
            params.maxTiles <= 0 || params.maxPolys <= 0 ||
            params.tileWidth <= 0.0f || params.tileHeight <= 0.0f ||
            params.orig[0] != params.orig[0] || params.orig[1] != params.orig[1] || params.orig[2] != params.orig[2])
        {
            sLog->outError(LOG_FILTER_MAPS, "MMAP:loadMapData: Invalid or truncated navmesh parameters in '%s'", fileName.c_str());
            return false;
        }

        dtNavMesh* mesh = dtAllocNavMesh();
        if (!mesh)
        {
            sLog->outError(LOG_FILTER_MAPS, "MMAP:loadMapData: Could not allocate navmesh for map %03u", mapId);
            return false;
        }

        if (dtStatusFailed(mesh->init(&params)))
        {
            dtFreeNavMesh(mesh);
            sLog->outError(LOG_FILTER_MAPS, "MMAP:loadMapData: Failed to initialize navmesh for map %03u from '%s'", mapId, fileName.c_str());
            return false;
        }

        MMapData* mmapData = new MMapData(mesh);
        loadedMMaps.insert(std::pair<uint32, MMapData*>(mapId, mmapData));
        sLog->outInfo(LOG_FILTER_MAPS, "MMAP:loadMapData: Loaded %03u.mmap", mapId);
        return true;
    }

    uint32 MMapManager::packTileID(int32 x, int32 y)
    {
        return uint32(x << 16 | y);
    }

    bool MMapManager::loadMap(const std::string& /*basePath*/, uint32 mapId, int32 x, int32 y)
    {
        if (x < 0 || x > 63 || y < 0 || y > 63)
        {
            sLog->outError(LOG_FILTER_MAPS, "MMAP:loadMap: Invalid tile coordinates map %03u tile [%d,%d]", mapId, x, y);
            return false;
        }

        if (!loadMapData(mapId))
            return false;

        MMapData* mmap = loadedMMaps[mapId];
        if (!mmap || !mmap->navMesh)
            return false;

        uint32 packedGridPos = packTileID(x, y);
        if (mmap->mmapLoadedTiles.find(packedGridPos) != mmap->mmapLoadedTiles.end())
            return false;

        char tileFile[64];
        snprintf(tileFile, sizeof(tileFile), "%03u%02u%02u.mmtile", mapId, uint32(x), uint32(y));
        std::string fileName = sWorld->GetDataPath() + "mmaps/" + tileFile;

        FILE* file = fopen(fileName.c_str(), "rb");
        if (!file)
        {
            sLog->outDebug(LOG_FILTER_MAPS, "MMAP:loadMap: Could not open '%s'", fileName.c_str());
            return false;
        }

        MmapTileHeader fileHeader;
        if (fread(&fileHeader, sizeof(MmapTileHeader), 1, file) != 1)
        {
            fclose(file);
            sLog->outError(LOG_FILTER_MAPS, "MMAP:loadMap: Truncated tile header in '%s'", fileName.c_str());
            return false;
        }

        if (fileHeader.mmapMagic != MMAP_MAGIC ||
            fileHeader.dtVersion != DT_NAVMESH_VERSION ||
            fileHeader.mmapVersion != MMAP_VERSION ||
            fileHeader.size < sizeof(dtMeshHeader))
        {
            fclose(file);
            sLog->outError(LOG_FILTER_MAPS, "MMAP:loadMap: Invalid magic/version/size in '%s' (dt %u, generator %u, size %u)",
                fileName.c_str(), fileHeader.dtVersion, fileHeader.mmapVersion, fileHeader.size);
            return false;
        }

        long dataOffset = ftell(file);
        if (dataOffset < 0 || fseek(file, 0, SEEK_END) != 0)
        {
            fclose(file);
            sLog->outError(LOG_FILTER_MAPS, "MMAP:loadMap: Could not determine file size for '%s'", fileName.c_str());
            return false;
        }

        long fileSize = ftell(file);
        if (fileSize < 0 || (unsigned long)(fileSize - dataOffset) != (unsigned long)fileHeader.size ||
            fseek(file, dataOffset, SEEK_SET) != 0)
        {
            fclose(file);
            sLog->outError(LOG_FILTER_MAPS, "MMAP:loadMap: File size mismatch in '%s'", fileName.c_str());
            return false;
        }

        unsigned char* data = (unsigned char*)dtAlloc(fileHeader.size, DT_ALLOC_PERM);
        if (!data)
        {
            fclose(file);
            sLog->outError(LOG_FILTER_MAPS, "MMAP:loadMap: Could not allocate %u bytes for '%s'", fileHeader.size, fileName.c_str());
            return false;
        }

        size_t bytesRead = fread(data, 1, fileHeader.size, file);
        fclose(file);
        if (bytesRead != fileHeader.size)
        {
            dtFree(data);
            sLog->outError(LOG_FILTER_MAPS, "MMAP:loadMap: Incomplete tile data in '%s'", fileName.c_str());
            return false;
        }

        dtMeshHeader* header = (dtMeshHeader*)data;
        if (header->magic != DT_NAVMESH_MAGIC || header->version != DT_NAVMESH_VERSION ||
            header->x != x || header->y != y || header->polyCount <= 0 || header->vertCount <= 0)
        {
            dtFree(data);
            sLog->outError(LOG_FILTER_MAPS, "MMAP:loadMap: Invalid Detour mesh header in '%s'", fileName.c_str());
            return false;
        }

        dtTileRef tileRef = 0;
        if (dtStatusSucceed(mmap->navMesh->addTile(data, fileHeader.size, DT_TILE_FREE_DATA, 0, &tileRef)))
        {
            mmap->mmapLoadedTiles.insert(std::pair<uint32, dtTileRef>(packedGridPos, tileRef));
            ++loadedTiles;
            sLog->outInfo(LOG_FILTER_MAPS, "MMAP:loadMap: Loaded %s", fileName.c_str());
            return true;
        }

        dtFree(data);
        sLog->outError(LOG_FILTER_MAPS, "MMAP:loadMap: Could not add tile '%s' to navmesh", fileName.c_str());
        return false;
    }

    bool MMapManager::unloadMap(uint32 mapId, int32 x, int32 y)
    {
        // check if we have this map loaded
        if (loadedMMaps.find(mapId) == loadedMMaps.end())
        {
            // file may not exist, therefore not loaded
            sLog->outDebug(LOG_FILTER_MAPS, "MMAP:unloadMap: Asked to unload not loaded navmesh map. %03u%02i%02i.mmtile", mapId, x, y);
            return false;
        }

        MMapData* mmap = loadedMMaps[mapId];

        // check if we have this tile loaded
        uint32 packedGridPos = packTileID(x, y);
        if (mmap->mmapLoadedTiles.find(packedGridPos) == mmap->mmapLoadedTiles.end())
        {
            // file may not exist, therefore not loaded
            sLog->outDebug(LOG_FILTER_MAPS, "MMAP:unloadMap: Asked to unload not loaded navmesh tile. %03u%02i%02i.mmtile", mapId, x, y);
            return false;
        }

        dtTileRef tileRef = mmap->mmapLoadedTiles[packedGridPos];

        // unload, and mark as non loaded
        if (dtStatusFailed(mmap->navMesh->removeTile(tileRef, NULL, NULL))) 
        {
            // this is technically a memory leak
            // if the grid is later reloaded, dtNavMesh::addTile will return error but no extra memory is used
            // we cannot recover from this error - assert out
            sLog->outError(LOG_FILTER_MAPS, "MMAP:unloadMap: Could not unload %03u%02i%02i.mmtile from navmesh", mapId, x, y);
            ASSERT(false);
        }
        else
        {
            mmap->mmapLoadedTiles.erase(packedGridPos);
            --loadedTiles;
            sLog->outInfo(LOG_FILTER_MAPS, "MMAP:unloadMap: Unloaded mmtile %03i[%02i,%02i] from %03i", mapId, x, y, mapId);
            return true;
        }

        return false;
    }

    bool MMapManager::unloadMap(uint32 mapId)
    {
        if (loadedMMaps.find(mapId) == loadedMMaps.end())
        {
            // file may not exist, therefore not loaded
            sLog->outDebug(LOG_FILTER_MAPS, "MMAP:unloadMap: Asked to unload not loaded navmesh map %03u", mapId);
            return false;
        }

        // unload all tiles from given map
        MMapData* mmap = loadedMMaps[mapId];
        for (MMapTileSet::iterator i = mmap->mmapLoadedTiles.begin(); i != mmap->mmapLoadedTiles.end(); ++i)
        {
            uint32 x = (i->first >> 16);
            uint32 y = (i->first & 0x0000FFFF);
            if (dtStatusFailed(mmap->navMesh->removeTile(i->second, NULL, NULL))) 
                sLog->outError(LOG_FILTER_MAPS, "MMAP:unloadMap: Could not unload %03u%02i%02i.mmtile from navmesh", mapId, x, y);
            else
            {
                --loadedTiles;
                sLog->outInfo(LOG_FILTER_MAPS, "MMAP:unloadMap: Unloaded mmtile %03i[%02i,%02i] from %03i", mapId, x, y, mapId);
            }
        }

        delete mmap;
        loadedMMaps.erase(mapId);
        sLog->outInfo(LOG_FILTER_MAPS, "MMAP:unloadMap: Unloaded %03i.mmap", mapId);

        return true;
    }

    bool MMapManager::unloadMapInstance(uint32 mapId, uint32 instanceId)
    {
        // check if we have this map loaded
        if (loadedMMaps.find(mapId) == loadedMMaps.end())
        {
            // file may not exist, therefore not loaded
            sLog->outDebug(LOG_FILTER_MAPS, "MMAP:unloadMapInstance: Asked to unload not loaded navmesh map %03u", mapId);
            return false;
        }

        MMapData* mmap = loadedMMaps[mapId];
        if (mmap->navMeshQueries.find(instanceId) == mmap->navMeshQueries.end())
        {
            sLog->outDebug(LOG_FILTER_MAPS, "MMAP:unloadMapInstance: Asked to unload not loaded dtNavMeshQuery mapId %03u instanceId %u", mapId, instanceId);
            return false;
        }

        dtNavMeshQuery* query = mmap->navMeshQueries[instanceId];

        dtFreeNavMeshQuery(query);
        mmap->navMeshQueries.erase(instanceId);
        sLog->outInfo(LOG_FILTER_MAPS, "MMAP:unloadMapInstance: Unloaded mapId %03u instanceId %u", mapId, instanceId);

        return true;
    }

    dtNavMesh const* MMapManager::GetNavMesh(uint32 mapId)
    {
        if (loadedMMaps.find(mapId) == loadedMMaps.end())
            return NULL;

        return loadedMMaps[mapId]->navMesh;
    }

    dtNavMeshQuery const* MMapManager::GetNavMeshQuery(uint32 mapId, uint32 instanceId)
    {
        if (loadedMMaps.find(mapId) == loadedMMaps.end())
            return NULL;

        MMapData* mmap = loadedMMaps[mapId];
        if (mmap->navMeshQueries.find(instanceId) == mmap->navMeshQueries.end())
        {
            // allocate mesh query
            dtNavMeshQuery* query = dtAllocNavMeshQuery();
            ASSERT(query);
            if (dtStatusFailed(query->init(mmap->navMesh, 1024))) 
            {
                dtFreeNavMeshQuery(query);
                sLog->outError(LOG_FILTER_MAPS, "MMAP:GetNavMeshQuery: Failed to initialize dtNavMeshQuery for mapId %03u instanceId %u", mapId, instanceId);
                return NULL;
            }

            sLog->outInfo(LOG_FILTER_MAPS, "MMAP:GetNavMeshQuery: created dtNavMeshQuery for mapId %03u instanceId %u", mapId, instanceId);
            mmap->navMeshQueries.insert(std::pair<uint32, dtNavMeshQuery*>(instanceId, query));
        }

        return mmap->navMeshQueries[instanceId];
    }
}
