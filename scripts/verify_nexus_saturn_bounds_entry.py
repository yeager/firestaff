#!/usr/bin/env python3
"""Verify SH-2 06017802 bounds-entry results from Ymir register snapshots."""
import argparse
import csv
import ctypes
from collections import defaultdict, Counter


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
    args = parser.parse_args()
    native = None
    if args.library:
        native = ctypes.CDLL(args.library).nexus_v1_saturn_bounds_entry
        native.argtypes = [ctypes.POINTER(Point), ctypes.POINTER(Bounds)]
        native.restype = ctypes.c_int32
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
    for g in groups:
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
        counts[hex(result)] += 1
    if not groups:
        raise SystemExit("empty trace")
    print(f"Verified {len(groups)} SH-2 bounds entries: {dict(counts)}")


if __name__ == "__main__":
    main()
