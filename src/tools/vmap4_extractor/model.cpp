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
#include "model.h"
#include "wmo.h"
#include "adtfile.h"
#include "mpqfile.h"
#include <cassert>
#include <algorithm>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <G3D/Matrix3.h>
#include <G3D/Quat.h>
#include <G3D/Vector3.h>

extern HANDLE WorldMpq;

Model::Model(std::string &filename) : filename(filename), vertices(0), indices(0)
{
    memset(&header, 0, sizeof(header));
}

bool Model::open()
{
    MPQFile f(WorldMpq, filename.c_str());

    if (f.isEof())
    {
        f.close();
        // Do not show this error on console to avoid confusion, the extractor can continue working even if some models fail to load
        //printf("Error loading model %s\n", filename.c_str());
        return false;
    }

    _unload();

    // every offset/count below comes straight from the client file: validate before touching memory,
    // a damaged or unexpected M2 must be skipped instead of corrupting the heap
    size_t const fileSize = f.getSize();
    if (fileSize < sizeof(ModelHeader))
    {
        f.close();
        return false;
    }

    memcpy(&header, f.getBuffer(), sizeof(ModelHeader));
    if (header.nBoundingTriangles > 0)
    {
        uint64 const vertBytes = (uint64)header.nBoundingVertices * 12u;
        uint64 const idxBytes  = (uint64)header.nBoundingTriangles * 2u;
        if (header.nBoundingVertices == 0 ||
            (uint64)header.ofsBoundingVertices + vertBytes > fileSize ||
            (uint64)header.ofsBoundingTriangles + idxBytes > fileSize)
        {
            f.close();
            header.nBoundingTriangles = 0;
            header.nBoundingVertices = 0;
            return false;
        }

        vertices = new Vec3D[header.nBoundingVertices];
        f.seek(0);
        f.seekRelative(header.ofsBoundingVertices);
        f.read(vertices, header.nBoundingVertices * 12);
        for (uint32 i = 0; i < header.nBoundingVertices; i++)
            vertices[i] = fixCoordSystem(vertices[i]);

        indices = new uint16[header.nBoundingTriangles];
        f.seek(0);
        f.seekRelative(header.ofsBoundingTriangles);
        f.read(indices, header.nBoundingTriangles * 2);
        f.close();
    }
    else
    {
        //printf("not included %s\n", filename.c_str());
        f.close();
        return false;
    }
    return true;
}

bool Model::ConvertToVMAPModel(const char * outfilename)
{
    int N[12] = {0,0,0,0,0,0,0,0,0,0,0,0};
    FILE* output=fopen(outfilename, "wb");
    if (!output)
    {
        printf("Can't create the output file '%s'\n",outfilename);
        return false;
    }
    fwrite(szRawVMAPMagic, 8, 1, output);
    uint32 nVertices = header.nBoundingVertices;
    fwrite(&nVertices, sizeof(int), 1, output);
    uint32 nofgroups = 1;
    fwrite(&nofgroups,sizeof(uint32), 1, output);
    fwrite(N,4*3,1,output);// rootwmoid, flags, groupid
    fwrite(N,sizeof(float),3*2,output);//bbox, only needed for WMO currently
    fwrite(N,4,1,output);// liquidflags
    fwrite("GRP ",4,1,output);
    uint32 branches = 1;
    int wsize;
    wsize = sizeof(branches) + sizeof(uint32) * branches;
    fwrite(&wsize, sizeof(int), 1, output);
    fwrite(&branches,sizeof(branches), 1, output);
    uint32 nIndexes = header.nBoundingTriangles;
    fwrite(&nIndexes,sizeof(uint32), 1, output);
    fwrite("INDX",4, 1, output);
    wsize = sizeof(uint32) + sizeof(unsigned short) * nIndexes;
    fwrite(&wsize, sizeof(int), 1, output);
    fwrite(&nIndexes, sizeof(uint32), 1, output);
    if (nIndexes >0)
    {
        // winding order has to follow the orientation change of the vertices below
        for (uint32 i = 0; i + 2 < nIndexes; i += 3)
            std::swap(indices[i + 1], indices[i + 2]);
        fwrite(indices, sizeof(unsigned short), nIndexes, output);
    }

    fwrite("VERT", 4, 1, output);
    wsize = sizeof(int) + sizeof(float) * 3 * nVertices;
    fwrite(&wsize, sizeof(int), 1, output);
    fwrite(&nVertices, sizeof(int), 1, output);
    if (nVertices >0)
    {
        // undo fixCoordSystem() so the model keeps the client's (x, y, z) frame.
        // A plain swap of y and z left every M2 mirrored along Y.
        for (uint32 vpos = 0; vpos < nVertices; ++vpos)
        {
            float const tmp = vertices[vpos].y;
            vertices[vpos].y = -vertices[vpos].z;
            vertices[vpos].z = tmp;
        }

        fwrite(vertices, sizeof(float)*3, nVertices, output);
    }

    fclose(output);

    return true;
}


Vec3D fixCoordSystem(Vec3D v)
{
    return Vec3D(v.x, v.z, -v.y);
}

Vec3D fixCoordSystem2(Vec3D v)
{
    return Vec3D(v.x, v.z, v.y);
}

ModelInstance::ModelInstance(MPQFile& f, char const* ModelInstName, uint32 mapID, uint32 tileX, uint32 tileY, FILE *pDirfile)
{
    float ff[3];
    f.read(&id, 4);
    f.read(ff, 12);
    pos = fixCoords(Vec3D(ff[0], ff[1], ff[2]));
    f.read(ff, 12);
    rot = Vec3D(ff[0], ff[1], ff[2]);
    f.read(&scale, 2);
    f.read(&flags, 2);
    // scale factor - divide by 1024. blizzard devs must be on crack, why not just use a float?
    sc = scale / 1024.0f;

    char tempname[512];
    sprintf(tempname, "%s/%s", szWorkDirWmo, ModelInstName);
    FILE* input = fopen(tempname, "r+b");

    if (!input)
    {
        //printf("ModelInstance::ModelInstance couldn't open %s\n", tempname);
        return;
    }

    fseek(input, 8, SEEK_SET); // get the correct no of vertices
    int nVertices;
    int count = fread(&nVertices, sizeof (int), 1, input);
    fclose(input);

    if (count != 1 || nVertices == 0)
        return;

    uint16 adtId = 0;// not used for models
    uint32 flags = MOD_M2;
    if (tileX == 65 && tileY == 65)
        flags |= MOD_WORLDSPAWN;

    //write mapID, tileX, tileY, Flags, ID, Pos, Rot, Scale, name
    fwrite(&mapID, sizeof(uint32), 1, pDirfile);
    fwrite(&tileX, sizeof(uint32), 1, pDirfile);
    fwrite(&tileY, sizeof(uint32), 1, pDirfile);
    fwrite(&flags, sizeof(uint32), 1, pDirfile);
    fwrite(&adtId, sizeof(uint16), 1, pDirfile);
    fwrite(&id, sizeof(uint32), 1, pDirfile);
    fwrite(&pos, sizeof(float), 3, pDirfile);
    fwrite(&rot, sizeof(float), 3, pDirfile);
    fwrite(&sc, sizeof(float), 1, pDirfile);
    uint32 nlen=strlen(ModelInstName);
    fwrite(&nlen, sizeof(uint32), 1, pDirfile);
    fwrite(ModelInstName, sizeof(char), nlen, pDirfile);

    /* int realx1 = (int) ((float) pos.x / 533.333333f);
    int realy1 = (int) ((float) pos.z / 533.333333f);
    int realx2 = (int) ((float) pos.x / 533.333333f);
    int realy2 = (int) ((float) pos.z / 533.333333f);

    fprintf(pDirfile,"%s/%s %f,%f,%f_%f,%f,%f %f %d %d %d,%d %d\n",
        MapName,
        ModelInstName,
        (float) pos.x, (float) pos.y, (float) pos.z,
        (float) rot.x, (float) rot.y, (float) rot.z,
        sc,
        nVertices,
        realx1, realy1,
        realx2, realy2
        ); */
}

bool GetDoodadPath(WMODoodadData const& data, uint16 index, std::string& path)
{
    if (index >= data.spawns.size())
        return false;

    size_t const offset = data.spawns[index].nameIndexAndFlags & 0x00FFFFFF;
    if (offset >= data.names.size())
        return false;

    char const* begin = &data.names[offset];
    path.assign(begin, strnlen(begin, data.names.size() - offset));
    if (path.length() < 4)
        return false;

    std::string ext = path.substr(path.length() - 4);
    for (size_t i = 0; i < ext.length(); ++i)
        ext[i] = char(tolower(ext[i]));

    if (ext == ".mdx" || ext == ".mdl")
        path.replace(path.length() - 3, 3, "m2");

    return true;
}

// The same WMO placement shows up in several tiles, so every (map, wmo, doodad) needs one stable id.
// Ids are taken from the top of the range to stay clear of the client's own unique ids.
static uint32 GetDoodadUniqueId(uint32 mapID, uint32 wmoUniqueId, uint16 index)
{
    static std::map<std::pair<uint32, std::pair<uint32, uint16> >, uint32> ids;
    std::pair<uint32, std::pair<uint32, uint16> > const key(mapID, std::make_pair(wmoUniqueId, index));

    std::map<std::pair<uint32, std::pair<uint32, uint16> >, uint32>::const_iterator itr = ids.find(key);
    if (itr != ids.end())
        return itr->second;

    uint32 const id = 0xFFFFFFFFu - uint32(ids.size());
    ids[key] = id;
    return id;
}

// Inverse of Matrix3::fromEulerAnglesZYX (radians). Matrix3::toEulerAnglesZYX of the bundled G3D cannot
// be used: it reads elt[2][1] instead of elt[2][0] for the Y angle, giving wrong tilts and NaN.
static void ToServerEulerAngles(G3D::Matrix3 const& m, float& angleZ, float& angleY, float& angleX)
{
    float const sinY = std::max(-1.0f, std::min(1.0f, -m[2][0]));
    angleY = asinf(sinY);

    if (fabsf(sinY) < 0.999999f)
    {
        angleZ = atan2f(m[1][0], m[0][0]);
        angleX = atan2f(m[2][1], m[2][2]);
    }
    else
    {
        // gimbal lock: only Z -/+ X is defined, keep X at zero
        angleZ = atan2f(-m[0][1], m[1][1]);
        angleX = 0.0f;
    }
}

void ExtractWmoDoodads(char const* wmoName, Vec3D const& position, Vec3D const& rotation, uint32 wmoUniqueId,
    uint16 doodadSet, uint32 mapID, uint32 tileX, uint32 tileY, FILE* pDirfile)
{
    // Maps made of a single global WMO have no tiles, and StaticMapTree::InitMap loads exactly one
    // global spawn. Extra spawns there would replace the building itself, so write none.
    if (tileX == 65 && tileY == 65)
        return;

    std::map<std::string, WMODoodadData>::const_iterator found = WmoDoodads.find(wmoName);
    if (found == WmoDoodads.end() || found->second.sets.empty())
        return;

    WMODoodadData const& data = found->second;
    float const toRad = float(G3D::pi() / 180.0);
    float const toDeg = float(180.0 / G3D::pi());

    // same convention as ModelInstance / ModelPosition on the server
    G3D::Matrix3 const wmoRotation = G3D::Matrix3::fromEulerAnglesZYX(rotation.y * toRad, rotation.x * toRad, rotation.z * toRad);
    G3D::Vector3 const wmoPosition(position.x, position.y, position.z);

    for (std::set<uint16>::const_iterator ref = data.references.begin(); ref != data.references.end(); ++ref)
    {
        uint16 const index = *ref;

        // set 0 is always shown, plus the set chosen by this placement
        bool active = index >= data.sets[0].startIndex && index < data.sets[0].startIndex + data.sets[0].count;
        if (!active && doodadSet != 0 && doodadSet < data.sets.size())
            active = index >= data.sets[doodadSet].startIndex && index < data.sets[doodadSet].startIndex + data.sets[doodadSet].count;
        if (!active)
            continue;

        std::string path;
        if (!GetDoodadPath(data, index, path))
            continue;

        std::vector<char> buffer(path.begin(), path.end());
        buffer.push_back('\0');
        char* name = GetPlainName(&buffer[0]);
        FixNameCase(name, strlen(name));
        FixNameSpaces(name, strlen(name));

        std::string const modelFile = std::string(szWorkDirWmo) + "/" + name;
        FILE* input = fopen(modelFile.c_str(), "rb");
        if (!input)
            continue;

        int nVertices = 0;
        fseek(input, 8, SEEK_SET);
        size_t const count = fread(&nVertices, sizeof(int), 1, input);
        fclose(input);
        if (count != 1 || nVertices == 0)
            continue;

        WMODoodadDef const& doodad = data.spawns[index];
        // some client records hold NaN or an all-zero quaternion, which would turn into NaN
        float const* q = doodad.rotation;
        float quat[4] = { q[0], q[1], q[2], q[3] };
        float const lengthSq = q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3];
        if (!(lengthSq > 1.0e-6f && lengthSq < 1.0e6f))
        {
            quat[0] = quat[1] = quat[2] = 0.0f;
            quat[3] = 1.0f;
        }

        if (!(doodad.scale > 0.0f && doodad.scale < 1.0e4f))
            continue;

        bool validPosition = true;
        for (int i = 0; i < 3; ++i)
            if (!(doodad.position[i] > -1.0e6f && doodad.position[i] < 1.0e6f))
                validPosition = false;
        if (!validPosition)
            continue;

        G3D::Vector3 const pos = wmoPosition + wmoRotation * G3D::Vector3(doodad.position[0], doodad.position[1], doodad.position[2]);

        G3D::Matrix3 const world = wmoRotation * G3D::Quat(quat[0], quat[1], quat[2], quat[3]).toRotationMatrix();
        float angleX = 0.f, angleY = 0.f, angleZ = 0.f;
        ToServerEulerAngles(world, angleZ, angleY, angleX);

        float const outPos[3] = { pos.x, pos.y, pos.z };
        float const outRot[3] = { angleY * toDeg, angleZ * toDeg, angleX * toDeg };   // iRot.x, iRot.y, iRot.z
        float const scale = doodad.scale;

        uint32 const flags = MOD_M2;

        uint16 const adtId = 0;
        uint32 const id = GetDoodadUniqueId(mapID, wmoUniqueId, index);
        uint32 const nlen = uint32(strlen(name));

        //write mapID, tileX, tileY, Flags, adtId, ID, Pos, Rot, Scale, name
        fwrite(&mapID, sizeof(uint32), 1, pDirfile);
        fwrite(&tileX, sizeof(uint32), 1, pDirfile);
        fwrite(&tileY, sizeof(uint32), 1, pDirfile);
        fwrite(&flags, sizeof(uint32), 1, pDirfile);
        fwrite(&adtId, sizeof(uint16), 1, pDirfile);
        fwrite(&id, sizeof(uint32), 1, pDirfile);
        fwrite(outPos, sizeof(float), 3, pDirfile);
        fwrite(outRot, sizeof(float), 3, pDirfile);
        fwrite(&scale, sizeof(float), 1, pDirfile);
        fwrite(&nlen, sizeof(uint32), 1, pDirfile);
        fwrite(name, sizeof(char), nlen, pDirfile);
    }
}
