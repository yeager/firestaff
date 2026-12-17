#!/usr/bin/env python3
"""Compare VDP1 jump targets with the following captured command address."""
import argparse
import collections
import csv
import ctypes
from pathlib import Path

from nexus_ymir_vdp1_face_join import load_vdp1_faces


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--vdp1", type=Path, required=True)
    parser.add_argument("--library", type=Path, required=True)
    parser.add_argument("--frame", type=int, required=True)
    parser.add_argument("--require-matches", type=int, default=1)
    args = parser.parse_args()
    load_vdp1_faces(args.vdp1, args.frame)  # Validate the capture receipt.
    with (args.vdp1 / "vdp1-command-trace.csv").open(newline="") as stream:
        rows = [r for r in csv.DictReader(stream) if int(r["frame"]) == args.frame]
    if [int(r["index"]) for r in rows] != list(range(len(rows))):
        raise ValueError("Incomplete command sequence")
    fn = ctypes.CDLL(str(args.library.resolve())).nexus_v1_scene_vdp1_link
    fn.argtypes = [ctypes.c_uint32, ctypes.POINTER(ctypes.c_uint16)]
    stats = collections.Counter()
    for current, following in zip(rows, rows[1:]):
        control = int(current["word0"], 0)
        if control & 0x8000 or ((control >> 12) & 3) not in (1, 2):
            continue
        target = int(following["address"], 0)
        link = ctypes.c_uint16()
        if not fn(target, ctypes.byref(link)) or link.value != int(current["word1"], 0):
            stats["mismatch"] += 1
        else:
            stats["exact"] += 1
    print("VDP1 command links", dict(stats))
    return int(stats["exact"] < args.require_matches or stats["mismatch"] != 0)


if __name__ == "__main__":
    raise SystemExit(main())
