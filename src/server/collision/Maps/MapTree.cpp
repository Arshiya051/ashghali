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

#include "MapTree.h"
#include "ModelInstance.h"
#include "VMapManager2.h"
#include "VMapDefinitions.h"
#include "Log.h"
#include "Errors.h"

#include <string>
#include <sstream>
#include <iomanip>
#include <limits>
#include <vector>
#include <map>

using G3D::Vector3;

namespace VMAP
{

    class MapRayCallback
    {
        public:
            MapRayCallback(ModelInstance* val): prims(val), hit(false) {}
            bool operator()(const G3D::Ray& ray, uint32 entry, float& distance, bool pStopAtFirstHit=true)
            {
                bool result = prims[entry].intersectRay(ray, distance, pStopAtFirstHit);
                if (result)
                    hit = true;
                return result;
            }
        bool didHit() { return hit; }
    protected:
        ModelInstance* prims;
        bool hit;
    };

    class AreaInfoCallback
    {
        public:
            AreaInfoCallback(ModelInstance* val): prims(val) {}
            void operator()(const Vector3& point, uint32 entry)
            {
#ifdef VMAP_DEBUG
                sLog->outDebug(LOG_FILTER_MAPS, "AreaInfoCallback: trying to intersect '%s'", prims[entry].name.c_str());
#endif
                prims[entry].intersectPoint(point, aInfo);
            }

            ModelInstance* prims;
            AreaInfo aInfo;
    };

    class LocationInfoCallback
    {
        public:
            LocationInfoCallback(ModelInstance* val, LocationInfo &info): prims(val), locInfo(info), result(false) {}
            void operator()(const Vector3& point, uint32 entry)
            {
#ifdef VMAP_DEBUG
                sLog->outDebug(LOG_FILTER_MAPS, "LocationInfoCallback: trying to intersect '%s'", prims[entry].name.c_str());
#endif
                if (prims[entry].GetLocationInfo(point, locInfo))
                    result = true;
            }

            ModelInstance* prims;
            LocationInfo &locInfo;
            bool result;
    };

    //=========================================================

    std::string StaticMapTree::getTileFileName(uint32 mapID, uint32 tileX, uint32 tileY)
    {
        std::stringstream tilefilename;
        tilefilename.fill('0');
        tilefilename << std::setw(3) << mapID << '_';
        //tilefilename << std::setw(2) << tileX << '_' << std::setw(2) << tileY << ".vmtile";
        tilefilename << std::setw(2) << tileY << '_' << std::setw(2) << tileX << ".vmtile";
        return tilefilename.str();
    }

    bool StaticMapTree::getAreaInfo(Vector3 &pos, uint32 &flags, int32 &adtId, int32 &rootId, int32 &groupId) const
    {
        AreaInfoCallback intersectionCallBack(iTreeValues);
        iTree.intersectPoint(pos, intersectionCallBack);
        if (intersectionCallBack.aInfo.result)
        {
            flags = intersectionCallBack.aInfo.flags;
            adtId = intersectionCallBack.aInfo.adtId;
            rootId = intersectionCallBack.aInfo.rootId;
            groupId = intersectionCallBack.aInfo.groupId;
            pos.z = intersectionCallBack.aInfo.ground_Z;
            return true;
        }
        return false;
    }

    bool StaticMapTree::GetLocationInfo(const Vector3 &pos, LocationInfo &info) const
    {
        LocationInfoCallback intersectionCallBack(iTreeValues, info);
        iTree.intersectPoint(pos, intersectionCallBack);
        return intersectionCallBack.result;
    }

    StaticMapTree::StaticMapTree(uint32 mapID, const std::string &basePath)
        : iMapID(mapID), iIsTiled(false), iTreeValues(0), iBasePath(basePath)
    {
        if (iBasePath.length() > 0 && iBasePath[iBasePath.length()-1] != '/' && iBasePath[iBasePath.length()-1] != '\\')
        {
            iBasePath.push_back('/');
        }
    }

    //=========================================================
    //! Make sure to call unloadMap() to unregister acquired model references before destroying
    StaticMapTree::~StaticMapTree()
    {
        delete[] iTreeValues;
    }

    //=========================================================
    /**
    If intersection is found within pMaxDist, sets pMaxDist to intersection distance and returns true.
    Else, pMaxDist is not modified and returns false;
    */

    bool StaticMapTree::getIntersectionTime(const G3D::Ray& pRay, float &pMaxDist, bool pStopAtFirstHit) const
    {
        float distance = pMaxDist;
        MapRayCallback intersectionCallBack(iTreeValues);
        iTree.intersectRay(pRay, intersectionCallBack, distance, pStopAtFirstHit);
        if (intersectionCallBack.didHit())
            pMaxDist = distance;
        return intersectionCallBack.didHit();
    }
    //=========================================================

    bool StaticMapTree::isInLineOfSight(const Vector3& pos1, const Vector3& pos2) const
    {
        float maxDist = (pos2 - pos1).magnitude();
        // return false if distance is over max float, in case of cheater teleporting to the end of the universe
        if (maxDist == std::numeric_limits<float>::max() ||
            maxDist == std::numeric_limits<float>::infinity())
            return false;

		// valid map coords should *never ever* produce float overflow, but this would produce NaNs too
        if (maxDist >= std::numeric_limits<float>::max())
            return false;
        // prevent NaN values which can cause BIH intersection to enter infinite loop
        if (maxDist < 1e-10f)
            return true;
        // direction with length of 1
        G3D::Ray ray = G3D::Ray::fromOriginAndDirection(pos1, (pos2 - pos1)/maxDist);
        if (getIntersectionTime(ray, maxDist, true))
            return false;

        return true;
    }
    //=========================================================
    /**
    When moving from pos1 to pos2 check if we hit an object. Return true and the position if we hit one
    Return the hit pos or the original dest pos
    */

    bool StaticMapTree::getObjectHitPos(const Vector3& pPos1, const Vector3& pPos2, Vector3& pResultHitPos, float pModifyDist) const
    {
        bool result=false;
        float maxDist = (pPos2 - pPos1).magnitude();
        // valid map coords should *never ever* produce float overflow, but this would produce NaNs too
        if (maxDist >= std::numeric_limits<float>::max())
            return false;
        // prevent NaN values which can cause BIH intersection to enter infinite loop
        if (maxDist < 1e-10f)
        {
            pResultHitPos = pPos2;
            return false;
        }
        Vector3 dir = (pPos2 - pPos1)/maxDist;              // direction with length of 1
        G3D::Ray ray(pPos1, dir);
        float dist = maxDist;
        if (getIntersectionTime(ray, dist, false))
        {
            pResultHitPos = pPos1 + dir * dist;
            if (pModifyDist < 0)
            {
                if ((pResultHitPos - pPos1).magnitude() > -pModifyDist)
                {
                    pResultHitPos = pResultHitPos + dir*pModifyDist;
                }
                else
                {
                    pResultHitPos = pPos1;
                }
            }
            else
            {
                pResultHitPos = pResultHitPos + dir*pModifyDist;
            }
            result = true;
        }
        else
        {
            pResultHitPos = pPos2;
            result = false;
        }
        return result;
    }

    //=========================================================

    float StaticMapTree::getHeight(const Vector3& pPos, float maxSearchDist) const
    {
        float height = G3D::inf();
        Vector3 dir = Vector3(0, 0, -1);
        G3D::Ray ray(pPos, dir);   // direction with length of 1
        float maxDist = maxSearchDist;
        if (getIntersectionTime(ray, maxDist, false))
        {
            height = pPos.z - maxDist;
        }
        return(height);
    }

    //=========================================================

    bool StaticMapTree::CanLoadMap(const std::string &vmapPath, uint32 mapID, uint32 tileX, uint32 tileY)
    {
        std::string basePath = vmapPath;
        if (basePath.length() > 0 && basePath[basePath.length()-1] != '/' && basePath[basePath.length()-1] != '\\')
            basePath.push_back('/');
        std::string fullname = basePath + VMapManager2::getMapFileName(mapID);
        bool success = true;
        FILE* rf = fopen(fullname.c_str(), "rb");
        if (!rf)
            return false;
        // TODO: check magic number when implemented...
        char tiled;
        char chunk[8];
        if (!readChunk(rf, chunk, VMAP_MAGIC, 8) || fread(&tiled, sizeof(char), 1, rf) != 1)
        {
            fclose(rf);
            return false;
        }
        if (tiled)
        {
            std::string tilefile = basePath + getTileFileName(mapID, tileX, tileY);
            FILE* tf = fopen(tilefile.c_str(), "rb");
            // TileAssembler intentionally omits .vmtile files for tiles with no WMO/M2 spawns.
            // A missing per-tile file is therefore not evidence that the map-level VMAP is missing.
            if (tf)
            {
                if (!readChunk(tf, chunk, VMAP_MAGIC, 8))
                    success = false;
                fclose(tf);
            }
        }
        fclose(rf);
        return success;
    }

    //=========================================================

    bool StaticMapTree::InitMap(const std::string &fname, VMapManager2* vm)
    {
        VMAP_DEBUG_LOG(LOG_FILTER_MAPS, "StaticMapTree::InitMap() : initializing StaticMapTree '%s'", fname.c_str());
        bool success = true;
        std::string fullname = iBasePath + fname;
        FILE* rf = fopen(fullname.c_str(), "rb");
        if (!rf)
            return false;
        else
        {
            char chunk[8];
            //general info
            if (!readChunk(rf, chunk, VMAP_MAGIC, 8)) success = false;
            char tiled = '\0';
            if (success && fread(&tiled, sizeof(char), 1, rf) != 1) success = false;
            iIsTiled = bool(tiled);
            // Nodes
            if (success && !readChunk(rf, chunk, "NODE", 4)) success = false;
            if (success) success = iTree.readFromFile(rf);
            if (success)
            {
                iNTreeValues = iTree.primCount();
                iTreeValues = new ModelInstance[iNTreeValues];
            }

            if (success && !readChunk(rf, chunk, "GOBJ", 4)) success = false;
            // global model spawns
            // only non-tiled maps have them, and if so exactly one (so far at least...)
            ModelSpawn spawn;
#ifdef VMAP_DEBUG
            sLog->outDebug(LOG_FILTER_MAPS, "StaticMapTree::InitMap() : map isTiled: %u", static_cast<uint32>(iIsTiled));
#endif
            if (!iIsTiled && ModelSpawn::readFromFile(rf, spawn))
            {
                WorldModel* model = vm->acquireModelInstance(iBasePath, spawn.name);
                VMAP_DEBUG_LOG(LOG_FILTER_MAPS, "StaticMapTree::InitMap() : loading %s", spawn.name.c_str());
                if (model)
                {
                    // assume that global model always is the first and only tree value (could be improved...)
                    iTreeValues[0] = ModelInstance(spawn, model);
                    iLoadedSpawns[0] = 1;
                }
                else
                {
                    success = false;
                    VMAP_ERROR_LOG(LOG_FILTER_GENERAL, "StaticMapTree::InitMap() : could not acquire WorldModel pointer for '%s'", spawn.name.c_str());
                }
            }

            fclose(rf);
        }
        return success;
    }

    //=========================================================

    void StaticMapTree::UnloadMap(VMapManager2* vm)
    {
        for (loadedSpawnMap::iterator i = iLoadedSpawns.begin(); i != iLoadedSpawns.end(); ++i)
        {
            iTreeValues[i->first].setUnloaded();
            for (uint32 refCount = 0; refCount < i->second; ++refCount)
                vm->releaseModelInstance(iTreeValues[i->first].name);
        }
        iLoadedSpawns.clear();
        iLoadedTiles.clear();
    }

    //=========================================================

    bool StaticMapTree::LoadMapTile(uint32 tileX, uint32 tileY, VMapManager2* vm)
    {
        uint32 tileId = packTileID(tileX, tileY);
        if (iLoadedTiles.find(tileId) != iLoadedTiles.end())
            return true;

        if (!iIsTiled)
        {
            // Non-tiled maps use a fake tile reference so map geometry unloads at the right time.
            iLoadedTiles[tileId] = false;
            return true;
        }

        if (!iTreeValues)
        {
            VMAP_ERROR_LOG(LOG_FILTER_GENERAL, "StaticMapTree::LoadMapTile(): tree is not initialized [%u,%u]", tileX, tileY);
            return false;
        }

        std::string tileFile = iBasePath + getTileFileName(iMapID, tileX, tileY);
        FILE* file = fopen(tileFile.c_str(), "rb");
        if (!file)
        {
            // An absent tile is valid: many ADTs contain no WMO/M2 spawns.
            iLoadedTiles[tileId] = false;
            return true;
        }

        struct PendingSpawn
        {
            ModelSpawn spawn;
            uint32 referencedNode;
            WorldModel* model;
        };

        std::vector<PendingSpawn> pending;
        std::map<uint32, std::pair<uint32, std::string> > pendingNodes;
        char chunk[8];
        uint32 spawnCount = 0;
        bool valid = readChunk(file, chunk, VMAP_MAGIC, 8) &&
            fread(&spawnCount, sizeof(uint32), 1, file) == 1 &&
            spawnCount <= 1000000;

        for (uint32 i = 0; i < spawnCount && valid; ++i)
        {
            ModelSpawn spawn;
            uint32 referencedNode = 0;
            if (!ModelSpawn::readFromFile(file, spawn) ||
                fread(&referencedNode, sizeof(uint32), 1, file) != 1 ||
                referencedNode >= iNTreeValues)
            {
                valid = false;
                break;
            }

            // The same tree node must always refer to the same model identity.
            if (iLoadedSpawns.count(referencedNode) &&
                (iTreeValues[referencedNode].ID != spawn.ID || iTreeValues[referencedNode].name != spawn.name))
            {
                valid = false;
                break;
            }
            std::map<uint32, std::pair<uint32, std::string> >::iterator pendingNode = pendingNodes.find(referencedNode);
            if (pendingNode != pendingNodes.end() &&
                (pendingNode->second.first != spawn.ID || pendingNode->second.second != spawn.name))
            {
                valid = false;
                break;
            }
            pendingNodes[referencedNode] = std::make_pair(spawn.ID, spawn.name);

            WorldModel* model = vm->acquireModelInstance(iBasePath, spawn.name);
            if (!model)
            {
                VMAP_ERROR_LOG(LOG_FILTER_GENERAL, "StaticMapTree::LoadMapTile(): cannot load model '%s' for map %u tile [%u,%u]",
                    spawn.name.c_str(), iMapID, tileX, tileY);
                valid = false;
                break;
            }

            PendingSpawn item;
            item.spawn = spawn;
            item.referencedNode = referencedNode;
            item.model = model;
            pending.push_back(item);
        }

        // Reject trailing/truncated data before changing any live tree references.
        if (valid && (fgetc(file) != EOF || ferror(file)))
            valid = false;
        fclose(file);

        if (!valid)
        {
            for (std::vector<PendingSpawn>::iterator it = pending.begin(); it != pending.end(); ++it)
                vm->releaseModelInstance(it->spawn.name);
            VMAP_ERROR_LOG(LOG_FILTER_GENERAL, "StaticMapTree::LoadMapTile(): corrupt or incompatible tile %s", tileFile.c_str());
            return false;
        }

        // Commit only after the entire tile has been parsed and all model files are available.
        for (std::vector<PendingSpawn>::iterator it = pending.begin(); it != pending.end(); ++it)
        {
            uint32 node = it->referencedNode;
            if (!iLoadedSpawns.count(node))
            {
                iTreeValues[node] = ModelInstance(it->spawn, it->model);
                iLoadedSpawns[node] = 1;
            }
            else
                ++iLoadedSpawns[node];
        }

        iLoadedTiles[tileId] = true;
        return true;
    }

    //=========================================================

    void StaticMapTree::UnloadMapTile(uint32 tileX, uint32 tileY, VMapManager2* vm)
    {
        uint32 tileID = packTileID(tileX, tileY);
        loadedTileMap::iterator tile = iLoadedTiles.find(tileID);
        if (tile == iLoadedTiles.end())
        {
            VMAP_ERROR_LOG(LOG_FILTER_GENERAL, "StaticMapTree::UnloadMapTile(): tile is not loaded - Map:%u X:%u Y:%u", iMapID, tileX, tileY);
            return;
        }

        if (tile->second)
        {
            std::string tileFile = iBasePath + getTileFileName(iMapID, tileX, tileY);
            FILE* file = fopen(tileFile.c_str(), "rb");
            if (!file)
            {
                VMAP_ERROR_LOG(LOG_FILTER_GENERAL, "StaticMapTree::UnloadMapTile(): cannot reopen loaded tile %s; keeping references intact", tileFile.c_str());
                return;
            }

            struct PendingRelease
            {
                ModelSpawn spawn;
                uint32 referencedNode;
            };

            std::vector<PendingRelease> pending;
            std::map<uint32, uint32> releaseCounts;
            char chunk[8];
            uint32 spawnCount = 0;
            bool valid = readChunk(file, chunk, VMAP_MAGIC, 8) &&
                fread(&spawnCount, sizeof(uint32), 1, file) == 1 &&
                spawnCount <= 1000000;

            for (uint32 i = 0; i < spawnCount && valid; ++i)
            {
                PendingRelease item;
                if (!ModelSpawn::readFromFile(file, item.spawn) ||
                    fread(&item.referencedNode, sizeof(uint32), 1, file) != 1 ||
                    item.referencedNode >= iNTreeValues ||
                    !iLoadedSpawns.count(item.referencedNode) ||
                    iTreeValues[item.referencedNode].ID != item.spawn.ID ||
                    iTreeValues[item.referencedNode].name != item.spawn.name)
                {
                    valid = false;
                    break;
                }

                uint32 count = ++releaseCounts[item.referencedNode];
                if (count > iLoadedSpawns[item.referencedNode])
                {
                    valid = false;
                    break;
                }
                pending.push_back(item);
            }

            if (valid && (fgetc(file) != EOF || ferror(file)))
                valid = false;
            fclose(file);

            if (!valid)
            {
                VMAP_ERROR_LOG(LOG_FILTER_GENERAL, "StaticMapTree::UnloadMapTile(): refusing to unload corrupt tile %s; references kept intact", tileFile.c_str());
                return;
            }

            // All records were validated before releasing any model or tree reference.
            for (std::vector<PendingRelease>::iterator it = pending.begin(); it != pending.end(); ++it)
            {
                vm->releaseModelInstance(it->spawn.name);
                uint32 node = it->referencedNode;
                if (--iLoadedSpawns[node] == 0)
                {
                    iTreeValues[node].setUnloaded();
                    iLoadedSpawns.erase(node);
                }
            }
        }

        iLoadedTiles.erase(tile);
    }
}
