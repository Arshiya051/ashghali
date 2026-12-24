#!/usr/bin/env python3
"""
Verifies the output of mapextractor / vmap4extractor+assembler / mmaps_generator.

usage:  python3 verify_output.py <folder-that-contains maps/ dbc/ vmaps/ mmaps/>

Checks (all read-only):
  * every maps/*.map : signatures, section offsets, height range, NaN/inf, liquid + hole sizes
  * dbc/*.dbc        : WDBC header size matches file size (truncated / unpatched tables)
  * vmaps/           : every map that has .map tiles must have a .vmtree and matching .vmtile files
  * mmaps/           : .mmap parameter headers, .mmtile wrapper/version/size and Detour tile headers
  * mmaps/           : every .mmtile must have a matching map-level .mmap; terrain maps without .mmap are warned
"""
import os, sys, struct, math, collections, re

def fail(lst, msg): lst.append(msg)

def check_map(path, errs, warns):
    size = os.path.getsize(path)
    with open(path, 'rb') as f:
        data = f.read()
    if size < 44:
        return fail(errs, f"{path}: too short")
    magic, ver, build, ao, asz, ho, hsz, lo, lsz, hoo, hosz = struct.unpack_from('<4s4sIIIIIIIII', data, 0)
    if magic != b'MAPS' or ver != b'v1.3':
        return fail(errs, f"{path}: bad signature {magic!r}/{ver!r}")
    for name, off, sz in (('area', ao, asz), ('height', ho, hsz), ('liquid', lo, lsz), ('holes', hoo, hosz)):
        if off + sz > size:
            return fail(errs, f"{path}: {name} section outside file")
    if not ho:
        return fail(errs, f"{path}: no height section")
    fourcc, flags, gmin, gmax = struct.unpack_from('<4sIff', data, ho)
    if fourcc != b'MHGT':
        return fail(errs, f"{path}: bad MHGT header")
    if any(math.isnan(v) or math.isinf(v) for v in (gmin, gmax)) or gmin < -100000 or gmax > 100000 or gmin > gmax + 0.001:
        return fail(errs, f"{path}: insane height range {gmin}..{gmax}")
    if not flags & 1:
        if flags & 4: cnt, w = 129*129 + 128*128, 1
        elif flags & 2: cnt, w = 129*129 + 128*128, 2
        else: cnt, w = 129*129 + 128*128, 4
        need = 16 + cnt * w
        if hsz < need:
            return fail(errs, f"{path}: height section {hsz} bytes, expected {need}")
        if w == 4:
            vals = struct.unpack_from(f'<{cnt}f', data, ho + 16)
            bad = sum(1 for v in vals if v != v or abs(v) > 100000)
            if bad:
                return fail(errs, f"{path}: {bad} NaN/insane float heights")
    if lo:
        fourcc, lflags, ltype, ox, oy, lw, lh, level = struct.unpack_from('<4sHHBBBBf', data, lo)
        if fourcc != b'MLIQ':
            return fail(errs, f"{path}: bad MLIQ header")
        need = 16
        if not lflags & 1: need += 256 * 2 + 256
        if not lflags & 2: need += 4 * lw * lh
        if lsz != need:
            return fail(errs, f"{path}: liquid section is {lsz} bytes but header implies {need}")
        if ox + lw > 129 or oy + lh > 129:
            return fail(errs, f"{path}: liquid rectangle outside the tile")
    if hosz and hosz != 512:
        return fail(errs, f"{path}: holes section must be 512 bytes, is {hosz}")

def check_dbc(path, errs):
    with open(path, 'rb') as f:
        h = f.read(20)
        size = os.fstat(f.fileno()).st_size
    if h[:4] == b'PTCH':
        return fail(errs, f"{path}: raw patch delta (patch archive not applied)")
    if h[:4] != b'WDBC':
        return fail(errs, f"{path}: no WDBC signature")
    rec, fld, rsz, ssz = struct.unpack_from('<4I', h, 4)
    if 20 + rec * rsz + ssz != size:
        fail(errs, f"{path}: size does not match header (truncated?)")

def check_mmap(path, errs):
    with open(path, 'rb') as f:
        data = f.read()
    if len(data) != 28:
        return fail(errs, f"{path}: .mmap must contain exactly 28 bytes of dtNavMeshParams, got {len(data)}")
    values = struct.unpack('<5f2i', data)
    if any(not math.isfinite(v) for v in values[:5]):
        return fail(errs, f"{path}: non-finite navmesh parameters")
    tile_w, tile_h = values[3], values[4]
    max_tiles, max_polys = values[5], values[6]
    if tile_w <= 0 or tile_h <= 0 or max_tiles <= 0 or max_polys <= 0:
        return fail(errs, f"{path}: invalid navmesh parameters (tile={tile_w}x{tile_h}, maxTiles={max_tiles}, maxPolys={max_polys})")


def check_mmtile(path, errs):
    with open(path, 'rb') as f:
        data = f.read()
    if len(data) < 20 + 100:
        return fail(errs, f"{path}: file is too short for an mmap header and Detour tile")
    magic, dt_version, mmap_version, payload_size = struct.unpack_from('<4I', data, 0)
    if magic != 0x4D4D4150:
        return fail(errs, f"{path}: bad MMAP signature")
    if dt_version != 7:
        return fail(errs, f"{path}: Detour version {dt_version}, expected 7")
    if mmap_version != 5:
        return fail(errs, f"{path}: generator version {mmap_version}, expected 5")
    if payload_size != len(data) - 20:
        return fail(errs, f"{path}: payload size {payload_size} does not match file ({len(data) - 20})")
    nav_magic, nav_version, tile_x, tile_y, layer, user_id, poly_count, vert_count = struct.unpack_from('<8I', data, 20)
    if nav_magic != 0x444E4156 or nav_version != 7:
        return fail(errs, f"{path}: invalid Detour NAV tile signature/version")
    if poly_count == 0 or vert_count == 0:
        return fail(errs, f"{path}: Detour tile contains no polygons or vertices")


def main():
    if len(sys.argv) < 2:
        print(__doc__); return 2
    root = sys.argv[1]
    errs, warns = [], []
    tiles = collections.defaultdict(set)   # mapid -> {(y, x)}

    maps_dir = os.path.join(root, 'maps')
    if os.path.isdir(maps_dir):
        for fn in sorted(os.listdir(maps_dir)):
            m = re.fullmatch(r'(\d{3})(\d{2})(\d{2})\.map', fn)
            if not m:
                continue
            tiles[int(m.group(1))].add((int(m.group(2)), int(m.group(3))))
            check_map(os.path.join(maps_dir, fn), errs, warns)
    else:
        fail(errs, "maps/ folder missing")

    dbc_dir = os.path.join(root, 'dbc')
    ndbc = 0
    if os.path.isdir(dbc_dir):
        for fn in sorted(os.listdir(dbc_dir)):
            if fn.lower().endswith('.dbc'):
                ndbc += 1
                check_dbc(os.path.join(dbc_dir, fn), errs)
        if ndbc < 320:
            fail(warns, f"only {ndbc} .dbc files (a full 4.3.4.15595 client gives ~328)")
    else:
        fail(warns, "dbc/ folder missing")

    vdir = os.path.join(root, 'vmaps')
    if os.path.isdir(vdir):
        files = set(os.listdir(vdir))
        for mid, t in sorted(tiles.items()):
            if f"{mid:03d}.vmtree" not in files:
                fail(warns, f"map {mid}: has .map tiles but no {mid:03d}.vmtree in vmaps/ (creatures can fall through WMOs/buildings)")
                continue
            missing = [tt for tt in t if f"{mid:03d}_{tt[1]:02d}_{tt[0]:02d}.vmtile" not in files]
            # a tile without any WMO/M2 object legitimately has no vmtile, so this is only informational
            if len(missing) == len(t):
                fail(warns, f"map {mid}: no .vmtile at all for its {len(t)} terrain tiles")
        # WMO-only maps (dungeons/raids/BGs without ADT) have only a .vmtree
        trees = {int(x[:3]) for x in files if x.endswith('.vmtree')}
        print(f"vmaps: {len(trees)} maps with a .vmtree")
    else:
        fail(warns, "vmaps/ folder missing")

    mdir = os.path.join(root, 'mmaps')
    if os.path.isdir(mdir):
        files = set(os.listdir(mdir))
        have = {int(x[:3]) for x in files if re.fullmatch(r'\d{3}\.mmap', x)}
        tile_counts = collections.defaultdict(int)
        tile_re = re.compile(r'(\d{3})(\d{2})(\d{2})\.mmtile

    print(f"maps : {sum(len(v) for v in tiles.values())} tiles in {len(tiles)} maps checked")
    print(f"dbc  : {ndbc} files checked")
    for w in warns: print("WARN ", w)
    for e in errs:  print("ERROR", e)
    print("RESULT:", "FAILED" if errs else "OK", f"({len(errs)} errors, {len(warns)} warnings)")
    return 1 if errs else 0

if __name__ == '__main__':
    sys.exit(main())
)
        for fn in sorted(files):
            mmap_path = os.path.join(mdir, fn)
            if re.fullmatch(r'\d{3}\.mmap', fn):
                check_mmap(mmap_path, errs)
            else:
                mt = tile_re.fullmatch(fn)
                if fn.endswith('.mmtile') and not mt:
                    fail(errs, f"{mmap_path}: unexpected .mmtile filename")
                elif mt:
                    mid = int(mt.group(1))
                    tile_counts[mid] += 1
                    check_mmtile(mmap_path, errs)
                    if mid not in have:
                        fail(errs, f"{mmap_path}: tile exists but {mid:03d}.mmap is missing")
        for mid in sorted(tiles):
            if mid not in have:
                fail(warns, f"map {mid}: has terrain but no {mid:03d}.mmap (no pathfinding there)")
        for mid, count in sorted(tile_counts.items()):
            if count == 0:
                continue
            if mid in have:
                pass
        print(f"mmaps: {len(have)} maps with .mmap, {sum(tile_counts.values())} tiles checked")
        if not have and tiles:
            fail(errs, "mmaps/ contains no .mmap files although terrain maps were extracted; pathfinding data is absent")
        if not tile_counts and have:
            fail(warns, "map-level .mmap files exist but no .mmtile files were generated; check mmaps_generator output")
    else:
        fail(errs, "mmaps/ folder missing (run mmaps_generator after maps/ and vmaps/ are ready)")

    print(f"maps : {sum(len(v) for v in tiles.values())} tiles in {len(tiles)} maps checked")
    print(f"dbc  : {ndbc} files checked")
    for w in warns: print("WARN ", w)
    for e in errs:  print("ERROR", e)
    print("RESULT:", "FAILED" if errs else "OK", f"({len(errs)} errors, {len(warns)} warnings)")
    return 1 if errs else 0

if __name__ == '__main__':
    sys.exit(main())
