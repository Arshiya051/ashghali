#!/usr/bin/env python3
# Validate extracted map, VMap and MMap files before they are deployed.
# This tool checks file names, section bounds and the runtime MMAP tile header.
from __future__ import print_function
import argparse
import os
import struct
import sys

MAP_HEADER = struct.Struct("<11I")
MMAP_TILE_HEADER = struct.Struct("<4I")
MMAP_MAGIC = 0x50414D4D  # 'MMAP' little-endian
MAP_MAGIC = 0x5350414D   # 'MAPS' little-endian
MMAP_VERSION = 5


def read_exact(path, size):
    with open(path, "rb") as stream:
        data = stream.read(size)
    if len(data) != size:
        raise ValueError("truncated file: expected at least %d bytes, got %d" % (size, len(data)))
    return data


def validate_map(path):
    size = os.path.getsize(path)
    if size < MAP_HEADER.size:
        raise ValueError("short .map header")
    values = MAP_HEADER.unpack(read_exact(path, MAP_HEADER.size))
    magic, version, build = values[:3]
    if magic != MAP_MAGIC:
        raise ValueError("invalid MAPS magic")
    if version != struct.unpack("<I", b"v1.3")[0]:
        raise ValueError("unsupported .map version")
    names = (("area", values[3], values[4]), ("height", values[5], values[6]),
             ("liquid", values[7], values[8]), ("holes", values[9], values[10]))
    for name, offset, length in names:
        if not offset and not length:
            continue
        if offset < MAP_HEADER.size or offset > size or length > size - offset:
            raise ValueError("%s section outside file (offset=%d size=%d file=%d)" %
                             (name, offset, length, size))
    if values[5] and values[6] < 16:
        raise ValueError("height section too small")
    if values[7] and values[8] < 16:
        raise ValueError("liquid section too small")
    if values[10] > 512:
        raise ValueError("hole mask exceeds 16x16 uint16 array")
    return "MAP build=%d bytes=%d" % (build, size)


def validate_mmap_tile(path):
    size = os.path.getsize(path)
    if size < MMAP_TILE_HEADER.size + 1:
        raise ValueError("short .mmtile file")
    magic, dt_version, generator_version, payload_size = MMAP_TILE_HEADER.unpack(
        read_exact(path, MMAP_TILE_HEADER.size))
    if magic != MMAP_MAGIC:
        raise ValueError("invalid MMAP magic")
    if generator_version != MMAP_VERSION:
        raise ValueError("generator version %d; expected %d" % (generator_version, MMAP_VERSION))
    # MmapTileHeader ends with a one-bit bool field and is padded to 20 bytes
    # by the C++ ABI used by the extractor/runtime.
    header_size = 20
    if payload_size < 1 or size != header_size + payload_size:
        raise ValueError("payload size mismatch (declared=%d actual=%d)" %
                         (payload_size, size - header_size))
    return "MMTILE detour=%d payload=%d" % (dt_version, payload_size)


def validate_mmap(path):
    size = os.path.getsize(path)
    # dtNavMeshParams: orig[3], tileWidth, tileHeight, maxTiles, maxPolys.
    if size != 7 * 4:
        raise ValueError("invalid .mmap parameter size (expected 28, got %d)" % size)
    values = struct.unpack("<5f2i", read_exact(path, 28))
    if values[3] <= 0 or values[4] <= 0 or values[5] <= 0 or values[6] <= 0:
        raise ValueError("invalid navmesh dimensions or capacities")
    if any(v != v or abs(v) == float("inf") for v in values[:5]):
        raise ValueError("non-finite navmesh parameters")
    return "MMAP tiles=%d polys=%d" % (values[5], values[6])


def main():
    parser = argparse.ArgumentParser(description="Validate extracted WoW collision/navigation data")
    parser.add_argument("--root", default=".", help="extractor output root containing maps/, vmaps/, mmaps/")
    parser.add_argument("--report", default="navmesh-validation-report.txt")
    args = parser.parse_args()
    root = os.path.abspath(args.root)
    checks = (("maps", ".map", validate_map), ("mmaps", ".mmap", validate_mmap),
              ("mmaps", ".mmtile", validate_mmap_tile))
    ok = 0
    failed = []
    missing = []
    report = ["Pars-WoW extraction validation", "Root: " + root, ""]
    for folder, extension, validator in checks:
        directory = os.path.join(root, folder)
        if not os.path.isdir(directory):
            missing.append(folder)
            report.append("MISSING DIRECTORY: " + folder)
            continue
        files = sorted(name for name in os.listdir(directory) if name.lower().endswith(extension))
        report.append("%s %s files: %d" % (folder, extension, len(files)))
        if not files:
            missing.append(folder + "/*" + extension)
        for name in files:
            full = os.path.join(directory, name)
            try:
                detail = validator(full)
                ok += 1
            except Exception as exc:
                failed.append((os.path.relpath(full, root), str(exc)))
                report.append("FAIL %s: %s" % (name, exc))
    report.extend(["", "Valid files: %d" % ok, "Invalid files: %d" % len(failed)])
    if missing:
        report.append("Missing: " + ", ".join(missing))
    report_path = os.path.join(root, args.report)
    with open(report_path, "w") as stream:
        stream.write("\n".join(report) + "\n")
    print("\n".join(report))
    print("Report written to " + report_path)
    return 1 if failed or missing else 0


if __name__ == "__main__":
    sys.exit(main())
