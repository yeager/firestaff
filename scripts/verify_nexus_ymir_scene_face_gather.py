#!/usr/bin/env python3
"""Compare native face gathering to SH-2 lookup and stack-store traces."""
import argparse
import collections
import csv
import ctypes
from pathlib import Path

LOOKUPS = ("0x608f0c2", "0x608f0cc", "0x608f0d6", "0x608f0e0")
STORES = ("0x608f0c4", "0x608f0ce", "0x608f0d8", "0x608f0e2")


def load(path):
    with path.open(newline="") as stream:
        return list(csv.DictReader(stream))


def trace(directory, frame):
    for prefix in ("read", "write"):
        receipt = dict(line.split("=", 1) for line in
                       (directory / f"sh2-memory-{prefix}-trace-bundle.txt").read_text().splitlines()
                       if "=" in line)
        if receipt.get("bundle_complete") != "1" or any(
                receipt.get(k) != "0" for k in ("master_dropped", "slave_dropped")):
            raise ValueError(f"Incomplete {prefix} trace")
    def selected(name, pcs):
        return [r for r in load(directory / name) if r["sh2"] == "master"
                and r["vdp1_frame"] == str(frame) and r["instruction_pc"] in pcs]
    reads = selected("sh2-memory-read-register-snapshots.csv", LOOKUPS + ("0x608f0e6",))
    stores = selected("sh2-memory-write-trace.csv", STORES)
    return reads, [(r["instruction_pc"], int(r["address"], 0), int(r["value"], 0)) for r in stores]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--lookups", type=Path, required=True)
    parser.add_argument("--end", type=Path, required=True)
    parser.add_argument("--library", type=Path, required=True)
    parser.add_argument("--frame", type=int, required=True)
    parser.add_argument("--require-matches", type=int, default=1)
    args = parser.parse_args()
    reads, stores = trace(args.lookups, args.frame)
    ends, other_stores = trace(args.end, args.frame)
    if stores != other_stores or len(reads) != 4 * len(ends) or len(stores) != len(reads):
        raise ValueError("Capture sequences do not reproduce the same gather")

    class Face(ctypes.Structure):
        _fields_ = [("indices", ctypes.c_uint16 * 4), ("flags", ctypes.c_uint8),
                    ("raw", ctypes.c_uint8), ("fill", ctypes.c_uint16),
                    ("triangle", ctypes.c_int)]

    fn = ctypes.CDLL(str(args.library.resolve())).nexus_v1_scene_face_gather
    fn.argtypes = [ctypes.POINTER(Face), ctypes.POINTER(ctypes.c_uint16 * 2),
                   ctypes.c_size_t, ctypes.POINTER(ctypes.c_uint32)]
    stats = collections.Counter()
    for i, end in enumerate(ends):
        group = reads[4*i:4*i+4]
        stored = stores[4*i:4*i+4]
        if end["instruction_pc"] != "0x608f0e6":
            raise ValueError("Missing end register")
        indices = []
        for j, read in enumerate(group):
            offset, table = int(read["r0"], 0), int(read["r3"], 0)
            if (read["instruction_pc"] != LOOKUPS[j] or offset & 3 or
                    int(read["address"], 0) != table + offset or stored[j][0] != STORES[j]):
                raise ValueError("Unexpected lookup or store order")
            indices.append(offset // 4)
        # R1 at the next lookup holds the preceding packed screen word.
        points = [int(group[j+1]["r1"], 0) for j in range(3)] + [int(end["r1"], 0)]
        screen = ((ctypes.c_uint16 * 2) * (max(indices) + 1))()
        seen = {}
        for index, word in zip(indices, points):
            if index in seen and seen[index] != word:
                raise ValueError("Repeated index changed during gather")
            seen[index] = word
            screen[index][:] = (word >> 16, word & 0xffff)
        face, words = Face(), (ctypes.c_uint32 * 4)()
        face.indices[:] = indices
        if not fn(ctypes.byref(face), screen, len(screen), words):
            raise ValueError("Native gather failed")
        if list(words) != [x[2] for x in stored]:
            stats["mismatch"] += 1
        else:
            stats["exact"] += 1
            stats["corners"] += 4
    print("Scene face gather", dict(stats))
    return int(stats["exact"] < args.require_matches or stats["mismatch"] != 0)


if __name__ == "__main__":
    raise SystemExit(main())
