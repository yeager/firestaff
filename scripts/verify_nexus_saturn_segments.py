#!/usr/bin/env python3
"""Verify SH-2 060178b6 results from selected Ymir register snapshots."""
import argparse
import csv
import ctypes
from collections import Counter


def signed(value, bits):
    value &= (1 << bits) - 1
    return value - (1 << bits) if value & (1 << (bits - 1)) else value


def reg(group, pc, name, bits=16):
    return signed(int(group[pc][name], 0), bits)


def cross(a, b, c):
    bx, bz = (signed(b[i] - a[i], 16) for i in range(2))
    cx, cz = (signed(c[i] - a[i], 16) for i in range(2))
    return bx * cz - bz * cx


class Point(ctypes.Structure):
    _fields_ = [("x", ctypes.c_int16), ("z", ctypes.c_int16)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace")
    parser.add_argument("--library", help="Native library exporting nexus_v1_saturn_segments_cross")
    args = parser.parse_args()
    native = None
    if args.library:
        native = ctypes.CDLL(args.library).nexus_v1_saturn_segments_cross
        native.argtypes = [ctypes.POINTER(Point), ctypes.POINTER(Point)]
        native.restype = ctypes.c_int
    groups = []
    with open(args.trace, newline="", encoding="utf-8") as source:
        for row in csv.DictReader(source):
            pc = int(row["instruction_pc"], 0)
            if pc == 0x60178c8:
                groups.append({})
            if not groups:
                raise SystemExit("trace starts outside the comparison")
            groups[-1][pc] = row
    counts = Counter()
    for g in groups:
        result = reg(g, 0x60179ee, "r0", 32)
        if 0x60179c4 not in g:
            if result != 0:
                raise SystemExit("unexpected early return")
            counts["early rejection"] += 1
            continue
        a = (reg(g, 0x6017968, "r3"), reg(g, 0x6017972, "r0"))
        b = (signed(a[0] + reg(g, 0x6017980, "r2"), 16),
             signed(a[1] + reg(g, 0x601798a, "r0"), 16))
        c = (signed(a[0] + reg(g, 0x601796e, "r2"), 16),
             signed(a[1] + reg(g, 0x6017978, "r0"), 16))
        d = (reg(g, 0x601799e, "r2"), signed(a[1] + reg(g, 0x60179b4, "r0"), 16))
        overlap = all(max(min(a[i], b[i]), min(c[i], d[i])) <=
                      min(max(a[i], b[i]), max(c[i], d[i])) for i in range(2))
        ac, ad = cross(a, b, c), cross(a, b, d)
        expected = int(overlap and ((ac < 0 < ad) or (ad < 0 < ac)))
        if not (overlap and ac == -reg(g, 0x60179ee, "r5", 32) and
                ad == -reg(g, 0x60179ee, "r4", 32) and expected == result):
            raise SystemExit("cross product or return disagrees with the trace")
        if native:
            first = (Point * 2)(Point(*a), Point(*b))
            second = (Point * 2)(Point(*c), Point(*d))
            if native(first, second) != result:
                raise SystemExit("native result disagrees with the trace")
        counts["crossing" if result else "side rejection"] += 1
    if not groups:
        raise SystemExit("empty trace")
    print(f"Verified {len(groups)} SH-2 segment checks: {dict(counts)}")


if __name__ == "__main__":
    main()
