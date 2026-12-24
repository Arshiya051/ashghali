#!/usr/bin/env python3
"""
Read-only validation of mapextractor / vmap4extractor+assembler / mmaps_generator output.

Usage:
    python3 verify_output.py <folder-containing-maps-dbc-vmaps-mmaps>

Checks:
  * MAPS signatures, section bounds, height/liquid data and holes
  * WDBC headers and file lengths
  * VMAP tree presence for maps with terrain tiles
  * MMAP map parameters, wrapper versions/sizes and embedded Detour tile headers
"""
import os
import sys
import struct
import math
import collections
import re


def fail(items, message):
    items.append(message)


def check_map(path, errors):
    size = os.path.getsize(path)
    with open(path, "rb") as f:
        data = f.read()

    if size < 44:
        return fail(errors, f"{path}: too short for MAPS header")

    magic, version, build, area_off, area_size, height_off, height_size, liquid_off, liquid_size, holes_off, holes_size = struct.unpack_from(
        "<4s4sIIIIIIIII", data, 0
    )
    if magic != b"MAPS" or version != b"v1.3":
        return fail(errors, f"{path}: bad signature/version {magic!r}/{version!r}")

    for name, offset, section_size in (
        ("area", area_off, area_size),
        ("height", height_off, height_size),
        ("liquid", liquid_off, liquid_size),
        ("holes", holes_off, holes_size),
    ):
        if offset + section_size > size:
            return fail(errors, f"{path}: {name} section is outside the file")

    if not height_off or height_size < 16:
        return fail(errors, f"{path}: missing or truncated height header")

    fourcc, flags, grid_min, grid_max = struct.unpack_from("<4sIff", data, height_off)
    if fourcc != b"MHGT":
        return fail(errors, f"{path}: bad MHGT header")
    if not all(math.isfinite(v) for v in (grid_min, grid_max)) or grid_min < -100000 or grid_max > 100000 or grid_min > grid_max + 0.001:
        return fail(errors, f"{path}: invalid height range {grid_min}..{grid_max}")

    if not (flags & 1):
        count = 129 * 129 + 128 * 128
        if flags & 4:
            width = 1
        elif flags & 2:
            width = 2
        else:
            width = 4
        required = 16 + count * width
        if height_size < required:
            return fail(errors, f"{path}: truncated height section ({height_size} bytes, need {required})")
        if width == 4:
            values = struct.unpack_from(f"<{count}f", data, height_off + 16)
            if any(not math.isfinite(v) or abs(v) > 100000 for v in values):
                return fail(errors, f"{path}: invalid float height values")

    if liquid_off:
        if liquid_size < 16:
            return fail(errors, f"{path}: truncated liquid header")
        fourcc, liquid_flags, liquid_type, offset_x, offset_y, width, height, level = struct.unpack_from(
            "<4sHHBBBBf", data, liquid_off
        )
        if fourcc != b"MLIQ":
            return fail(errors, f"{path}: bad MLIQ header")
        if offset_x + width > 129 or offset_y + height > 129:
            return fail(errors, f"{path}: liquid rectangle outside tile")
        if liquid_flags & 2 and not math.isfinite(level):
            return fail(errors, f"{path}: non-finite constant liquid level")
        required = 16
        if not (liquid_flags & 1):
            required += 256 * 2 + 256
        if not (liquid_flags & 2):
            required += 4 * width * height
        if liquid_size != required:
            return fail(errors, f"{path}: liquid section is {liquid_size} bytes, expected {required}")

    if holes_size and holes_size != 512:
        return fail(errors, f"{path}: holes section must be 512 bytes, got {holes_size}")


def check_dbc(path, errors):
    with open(path, "rb") as f:
        header = f.read(20)
        size = os.fstat(f.fileno()).st_size
    if len(header) != 20:
        return fail(errors, f"{path}: truncated DBC header")
    if header[:4] == b"PTCH":
        return fail(errors, f"{path}: raw patch delta; patch archive was not applied")
    if header[:4] != b"WDBC":
        return fail(errors, f"{path}: missing WDBC signature")
    records, fields, record_size, string_size = struct.unpack_from("<4I", header, 4)
    if 20 + records * record_size + string_size != size:
        fail(errors, f"{path}: file size does not match WDBC header")


def check_vmtile_models(path, vmaps_dir, errors):
    with open(path, "rb") as f:
        data = f.read()
    if len(data) < 12 or data[:8] != b"VMAP_4.1":
        return fail(errors, f"{path}: invalid VMAP tile header")
    spawn_count = struct.unpack_from("<I", data, 8)[0]
    if spawn_count == 0 or spawn_count > 1000000:
        return fail(errors, f"{path}: invalid VMAP spawn count {spawn_count}")

    offset = 12
    for index in range(spawn_count):
        if offset + 10 + 28 + 4 > len(data):
            return fail(errors, f"{path}: truncated ModelSpawn #{index}")
        flags, adt_id, spawn_id = struct.unpack_from("<IHI", data, offset)
        offset += 10
        transform = struct.unpack_from("<7f", data, offset)
        offset += 28
        if any(not math.isfinite(value) for value in transform) or abs(transform[6]) > 100000:
            return fail(errors, f"{path}: invalid transform in ModelSpawn #{index}")

        if flags & 4:
            if offset + 24 > len(data):
                return fail(errors, f"{path}: truncated model bounds in ModelSpawn #{index}")
            bounds = struct.unpack_from("<6f", data, offset)
            offset += 24
            if any(not math.isfinite(value) for value in bounds):
                return fail(errors, f"{path}: non-finite bounds in ModelSpawn #{index}")

        if offset + 4 > len(data):
            return fail(errors, f"{path}: missing model name length in ModelSpawn #{index}")
        name_length = struct.unpack_from("<I", data, offset)[0]
        offset += 4
        if name_length == 0 or name_length > 500 or offset + name_length + 4 > len(data):
            return fail(errors, f"{path}: invalid model name length in ModelSpawn #{index}")

        name = data[offset:offset + name_length].decode("utf-8", "replace")
        offset += name_length
        referenced_node = struct.unpack_from("<I", data, offset)[0]
        offset += 4
        relative_name = name.replace("\\", "/")
        normalized = os.path.normpath(relative_name)
        if os.path.isabs(normalized) or normalized == ".." or normalized.startswith(".." + os.sep):
            return fail(errors, f"{path}: unsafe model path in ModelSpawn #{index}")
        model_path = os.path.join(vmaps_dir, normalized + ".vmo")
        if not os.path.isfile(model_path):
            fail(errors, f"{path}: referenced collision model is missing: {name}.vmo")

    if offset != len(data):
        fail(errors, f"{path}: unexpected trailing bytes after {spawn_count} ModelSpawn records")


def check_mmap(path, errors):
    with open(path, "rb") as f:
        data = f.read()
    if len(data) != 28:
        return fail(errors, f"{path}: .mmap must be exactly 28 bytes, got {len(data)}")
    values = struct.unpack("<5f2i", data)
    if any(not math.isfinite(v) for v in values[:5]):
        return fail(errors, f"{path}: non-finite dtNavMeshParams")
    tile_width, tile_height = values[3], values[4]
    max_tiles, max_polys = values[5], values[6]
    if tile_width <= 0 or tile_height <= 0 or max_tiles <= 0 or max_polys <= 0:
        fail(errors, f"{path}: invalid dtNavMeshParams")


def check_mmtile(path, errors):
    with open(path, "rb") as f:
        data = f.read()
    header_size = 20
    detour_header_size = 100
    if len(data) < header_size + detour_header_size:
        return fail(errors, f"{path}: too short for MMAP and Detour headers")

    magic, detour_version, generator_version, payload_size = struct.unpack_from("<4I", data, 0)
    if magic != 0x4D4D4150:
        return fail(errors, f"{path}: bad MMAP signature")
    if detour_version != 7:
        return fail(errors, f"{path}: Detour version {detour_version}, expected 7")
    if generator_version != 5:
        return fail(errors, f"{path}: generator version {generator_version}, expected 5")
    if payload_size != len(data) - header_size:
        return fail(errors, f"{path}: payload length does not match wrapper header")

    nav_magic, nav_version, tile_x, tile_y, layer, user_id, poly_count, vert_count = struct.unpack_from(
        "<8I", data, header_size
    )
    if nav_magic != 0x444E4156 or nav_version != 7:
        return fail(errors, f"{path}: invalid embedded Detour tile signature/version")
    if poly_count == 0 or vert_count == 0:
        fail(errors, f"{path}: Detour tile has no polygons or vertices")


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 2

    root = sys.argv[1]
    errors = []
    warnings = []
    terrain_tiles = collections.defaultdict(set)

    maps_dir = os.path.join(root, "maps")
    if os.path.isdir(maps_dir):
        for filename in sorted(os.listdir(maps_dir)):
            match = re.fullmatch(r"(\d{3})(\d{2})(\d{2})\.map", filename)
            if not match:
                continue
            map_id = int(match.group(1))
            terrain_tiles[map_id].add((int(match.group(2)), int(match.group(3))))
            check_map(os.path.join(maps_dir, filename), errors)
    else:
        fail(errors, "maps/ folder missing")

    dbc_dir = os.path.join(root, "dbc")
    dbc_count = 0
    if os.path.isdir(dbc_dir):
        for filename in sorted(os.listdir(dbc_dir)):
            if filename.lower().endswith(".dbc"):
                dbc_count += 1
                check_dbc(os.path.join(dbc_dir, filename), errors)
        if dbc_count < 320:
            fail(warnings, f"only {dbc_count} DBC files; a complete 4.3.4.15595 client gives about 328")
    else:
        fail(warnings, "dbc/ folder missing")

    vmaps_dir = os.path.join(root, "vmaps")
    if os.path.isdir(vmaps_dir):
        vmap_files = set(os.listdir(vmaps_dir))
        trees = {int(name[:3]) for name in vmap_files if re.fullmatch(r"\d{3}\.vmtree", name)}
        for map_id, tiles in sorted(terrain_tiles.items()):
            if f"{map_id:03d}.vmtree" not in vmap_files:
                fail(warnings, f"map {map_id}: terrain exists but {map_id:03d}.vmtree is missing")
        for filename in sorted(vmap_files):
            full_path = os.path.join(vmaps_dir, filename)
            if re.fullmatch(r"\d{3}\.vmtree", filename):
                with open(full_path, "rb") as f:
                    if f.read(8) != b"VMAP_4.1":
                        fail(errors, f"{full_path}: bad VMAP tree signature")
            elif filename.endswith(".vmtile"):
                match = re.fullmatch(r"(\d{3})_(\d{2})_(\d{2})\.vmtile", filename)
                if not match:
                    fail(errors, f"{full_path}: invalid vmtile filename")
                    continue
                if int(match.group(1)) not in trees:
                    fail(errors, f"{full_path}: tile exists without its map-level vmtree")
                check_vmtile_models(full_path, vmaps_dir, errors)
        print(f"vmaps: {len(trees)} maps with a .vmtree")
    else:
        fail(warnings, "vmaps/ folder missing")

    mmaps_dir = os.path.join(root, "mmaps")
    if os.path.isdir(mmaps_dir):
        mmap_files = set(os.listdir(mmaps_dir))
        map_headers = {
            int(name[:3])
            for name in mmap_files
            if re.fullmatch(r"\d{3}\.mmap", name)
        }
        tile_counts = collections.defaultdict(int)
        tile_pattern = re.compile(r"(\d{3})(\d{2})(\d{2})\.mmtile")

        for filename in sorted(mmap_files):
            full_path = os.path.join(mmaps_dir, filename)
            if re.fullmatch(r"\d{3}\.mmap", filename):
                check_mmap(full_path, errors)
                continue

            match = tile_pattern.fullmatch(filename)
            if filename.endswith(".mmtile") and not match:
                fail(errors, f"{full_path}: invalid mmtile filename")
            elif match:
                map_id = int(match.group(1))
                tile_counts[map_id] += 1
                check_mmtile(full_path, errors)
                if map_id not in map_headers:
                    fail(errors, f"{full_path}: tile exists but {map_id:03d}.mmap is missing")

        for map_id in sorted(terrain_tiles):
            if map_id not in map_headers:
                fail(warnings, f"map {map_id}: terrain exists but {map_id:03d}.mmap is missing")
        print(f"mmaps: {len(map_headers)} maps with .mmap, {sum(tile_counts.values())} tiles checked")

        if not map_headers and terrain_tiles:
            fail(errors, "mmaps/ has no .mmap files although terrain maps were extracted")
        if map_headers and not tile_counts:
            fail(warnings, "map-level .mmap files exist but no .mmtile files were generated")
    else:
        fail(errors, "mmaps/ folder missing; run mmaps_generator after maps/ and vmaps/ are ready")

    print(f"maps : {sum(len(value) for value in terrain_tiles.values())} tiles in {len(terrain_tiles)} maps checked")
    print(f"dbc  : {dbc_count} files checked")
    for warning in warnings:
        print("WARN ", warning)
    for error in errors:
        print("ERROR", error)
    print("RESULT:", "FAILED" if errors else "OK", f"({len(errors)} errors, {len(warnings)} warnings)")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
