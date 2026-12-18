#!/usr/bin/env python3
"""Verify SH-2 06017802 bounds-entry results from Ymir register snapshots."""
import argparse
import csv
import ctypes
import hashlib
import struct
from collections import defaultdict, Counter
from pathlib import Path


def word(row, name):
    value = int(row[name], 0) & 0xffff
    return value - 65536 if value & 0x8000 else value


def long(row, name):
    value = int(row[name], 0) & 0xffffffff
    return value - 4294967296 if value & 0x80000000 else value


def delta(a, b):
    return (a - b + 32768) % 65536 - 32768


def cross(a, b, c):
    return (delta(b[0], a[0]) * delta(c[1], a[1]) -
            delta(b[1], a[1]) * delta(c[0], a[0]))


def intersects(a, b, c, d):
    overlap = all(max(min(a[i], b[i]), min(c[i], d[i])) <=
                  min(max(a[i], b[i]), max(c[i], d[i])) for i in range(2))
    return overlap and cross(a, b, c) * cross(a, b, d) < 0


class Point(ctypes.Structure):
    _fields_ = [("x", ctypes.c_int16), ("z", ctypes.c_int16)]


class Bounds(ctypes.Structure):
    _fields_ = [(name, ctypes.c_int16) for name in ("x1", "z1", "x2", "z2")]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace")
    parser.add_argument("--library")
    parser.add_argument("--motion-trace")
    parser.add_argument("--level", help="Hash-verified Japanese retail LEV01.DGN")
    args = parser.parse_args()
    native = None
    if args.library:
        native = ctypes.CDLL(args.library).nexus_v1_saturn_bounds_entry
        native.argtypes = [ctypes.POINTER(Point), ctypes.POINTER(Bounds)]
        native.restype = ctypes.c_int32
    motion_native = None
    if args.motion_trace:
        if not args.library:
            parser.error("--motion-trace requires --library")
        motion_native = ctypes.CDLL(args.library).nexus_v1_saturn_cell_motion_collision
        motion_native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
                                  ctypes.c_size_t, ctypes.POINTER(Bounds)]
        motion_native.restype = ctypes.c_int32
    motion_groups = []
    if args.motion_trace:
        with open(args.motion_trace, newline="", encoding="utf-8") as source:
            for row in csv.DictReader(source):
                pc = int(row["instruction_pc"], 0)
                if pc == 0x60196ec:
                    motion_groups.append({})
                if not motion_groups:
                    raise SystemExit("motion trace starts outside the comparison")
                motion_groups[-1][pc] = row
    level = None
    if args.level:
        if not args.motion_trace:
            parser.error("--level requires --motion-trace")
        level = Path(args.level).read_bytes()
        if hashlib.sha256(level).hexdigest() != "b359a89ffa344439b6d0d15de223f3211caa7725b13dfdb4461b579c48f06723":
            raise SystemExit("unexpected LEV01 identity")
        block = int.from_bytes(level[12:14], "big") * 2048
        grid = block + int.from_bytes(level[block + 0x14:block + 0x18], "big")
        table = block + int.from_bytes(level[block + 0x18:block + 0x1c], "big")
    groups = []
    with open(args.trace, newline="", encoding="utf-8") as source:
        for row in csv.DictReader(source):
            pc = int(row["instruction_pc"], 0)
            if pc == 0x6017724:
                groups.append(defaultdict(list))
            if not groups:
                raise SystemExit("trace starts outside the comparison")
            groups[-1][pc].append(row)
    counts = Counter()
    if motion_groups and len(motion_groups) != len(groups):
        raise SystemExit("motion and entry counts differ")
    for index, g in enumerate(groups):
        a = (word(g[0x60178cc][0], "r3"), word(g[0x60178ea][0], "r0"))
        b = (word(g[0x6017726][0], "r6"), word(g[0x6017736][0], "r0"))
        x1 = word(g[0x601782c][0], "r0")
        z1 = word(g[0x6017836][0], "r0")
        x2 = word(g[0x601783a][0], "r3")
        z2 = word(g[0x60178c8][1], "r0")
        corners = [(x1, z1), (x2, z1), (x2, z2), (x1, z2)]
        result = -1
        if x1 <= b[0] <= x2 and z1 <= b[1] <= z2:
            for i, angle in enumerate((0xc000, 0x8000, 0x4000, 0)):
                if intersects(a, b, corners[i], corners[(i + 1) % 4]):
                    result = angle
                    break
        observed = long(g[0x60178ac][0], "r0")
        if result != observed:
            raise SystemExit("bounds entry disagrees with the trace")
        if native and native((Point * 2)(Point(*a), Point(*b)),
                             ctypes.byref(Bounds(x1, z1, x2, z2))) != observed:
            raise SystemExit("native bounds entry disagrees with the trace")
        if motion_native:
            m = motion_groups[index]
            nx = long(m[0x60196f0], "r5") >> 16
            nz = word(m[0x601970c], "r5")
            gx = word(m[0x60196f4], "r1")
            gz = word(m[0x6019712], "r2")
            dx = word(m[0x6019708], "r2")
            dz = word(m[0x601972a], "r1")
            ox = word(m[0x6019732], "r2")
            oz = word(m[0x6017724], "r0")
            if level:
                px, pz = gx - dx, gz - dz
                if not (0 <= px < 64 and 0 <= pz < 64):
                    raise SystemExit("previous grid outside the level")
                cell = level[grid + (pz * 64 + px) * 8:][:8]
                ref = ((cell[6] & 15) << 8) | cell[7]
                if cell[4] & 8 or not ref or ref == 0xfff:
                    raise SystemExit("unexpected cell bounds selector")
                source_bounds = tuple(int.from_bytes(level[table + ref * 4 + j:table + ref * 4 + j + 1],
                                                     "big", signed=True) for j in range(4))
                if source_bounds != (x1, z1, x2, z2):
                    raise SystemExit("retail cell bounds disagree with the trace")
            if a != (delta(nx + dx * 80, 0), delta(nz + dz * 80, 0)) or b != (ox, oz):
                raise SystemExit("rebased placement disagrees with the trace")
            # Only the high words of the offsets are consumed by this branch.
            previous = struct.pack(">hh4xii", gx - dx, gz - dz, ox << 16, oz << 16)
            proposed = struct.pack(">hh4xii", gx, gz, nx << 16, nz << 16)
            if motion_native(previous, 16, proposed, 16, ctypes.byref(Bounds(x1, z1, x2, z2))) != observed:
                raise SystemExit("native motion collision disagrees with the trace")
        counts[hex(result)] += 1
    if not groups:
        raise SystemExit("empty trace")
    print(f"Verified {len(groups)} SH-2 bounds entries: {dict(counts)}")


if __name__ == "__main__":
    main()
