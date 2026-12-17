#!/usr/bin/env python3
"""Compare SH-2 face clipping and corner reordering to Ymir traces."""
import argparse
import collections
import csv
import ctypes
from pathlib import Path

INITIAL = ("0x608f366", "0x608f36a", "0x608f36e", "0x608f372")
REORDER = {
    "0x608f3ae", "0x608f3b0", "0x608f3b6", "0x608f3b8",
    "0x608f3da", "0x608f3dc", "0x608f3e2", "0x608f3e4",
    "0x608f404", "0x608f406", "0x608f40c", "0x608f40e",
    "0x608f43e", "0x608f440", "0x608f442", "0x608f444",
}


def rows(path):
    with path.open(newline="") as stream:
        return list(csv.DictReader(stream))


def signed32(v):
    return v - (1 << 32) if v >= 1 << 31 else v


def capture(path, frame, pc):
    for prefix in ("read", "write"):
        receipt = dict(line.split("=", 1) for line in
                       (path / f"sh2-memory-{prefix}-trace-bundle.txt").read_text().splitlines()
                       if "=" in line)
        if receipt.get("bundle_complete") != "1" or any(
                receipt.get(k) != "0" for k in ("master_dropped", "slave_dropped")):
            raise ValueError(f"Incomplete {prefix} trace")
    reads = collections.defaultdict(list)
    for r in rows(path / "sh2-memory-read-register-snapshots.csv"):
        if r["vdp1_frame"] == str(frame) and r["instruction_pc"] == pc:
            reads[r["sh2"]].append(r)
    writes = [(r["sh2"], r["instruction_pc"], int(r["address"], 0), int(r["value"], 0))
              for r in rows(path / "sh2-memory-write-trace.csv")
              if r["vdp1_frame"] == str(frame) and r["instruction_pc"] in set(INITIAL) | REORDER]
    return reads, writes


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bounds", type=Path, required=True)
    parser.add_argument("--result", type=Path, required=True)
    parser.add_argument("--library", type=Path, required=True)
    parser.add_argument("--frame", type=int, required=True)
    parser.add_argument("--require-matches", type=int, default=1)
    args = parser.parse_args()
    bounds, writes = capture(args.bounds, args.frame, "0x608f37e")
    results, other_writes = capture(args.result, args.frame, "0x608f4d0")
    if writes != other_writes:
        raise ValueError("Captures have different staging writes")

    class Bounds(ctypes.Structure):
        _fields_ = [(k, ctypes.c_int16) for k in ("left", "right", "top", "bottom")]

    fn = ctypes.CDLL(str(args.library.resolve())).nexus_v1_scene_clip_face
    fn.argtypes = [ctypes.POINTER(ctypes.c_uint32), Bounds,
                   ctypes.POINTER(ctypes.c_uint32), ctypes.POINTER(ctypes.c_uint32)]
    groups, current = collections.defaultdict(list), {}
    for cpu, pc, addr, value in writes:
        if pc == INITIAL[0]:
            group = {"base": addr, "initial": [], "final": [None] * 4}
            groups[cpu].append(group)
            current[cpu] = group
        if cpu not in current:
            raise ValueError("Store without a staging record")
        group = current[cpu]
        slot = (addr - group["base"]) // 4
        if addr != group["base"] + slot * 4 or not 0 <= slot < 4:
            raise ValueError("Store outside staging record")
        if pc in INITIAL:
            if slot != len(group["initial"]):
                raise ValueError("Unexpected initial store order")
            group["initial"].append(value)
        group["final"][slot] = value

    stats = collections.Counter()
    for cpu, records in groups.items():
        if len(bounds[cpu]) != len(records) or len(results[cpu]) != len(records):
            raise ValueError("Unpaired bounds or result reads")
        for record, bound, result in zip(records, bounds[cpu], results[cpu]):
            if int(bound["r2"], 0) != record["base"] or int(result["r2"], 0) != record["base"]:
                raise ValueError("Staging pointer mismatch")
            b = Bounds(*(signed32(int(bound[k], 0)) for k in ("r1", "r3", "r7", "r13")))
            src = (ctypes.c_uint32 * 4)(*record["initial"])
            out, control = (ctypes.c_uint32 * 4)(), ctypes.c_uint32()
            if not fn(src, b, out, ctypes.byref(control)):
                raise ValueError("Native clip failed")
            expected_control = int(result["r13"], 0)
            if list(out) == record["final"] and control.value == expected_control:
                stats["exact"] += 1
            else:
                stats["mismatch"] += 1
                if stats["mismatch"] <= 3:
                    print("Mismatch", cpu, [hex(x) for x in src], [hex(x) for x in out],
                          [hex(x) for x in record["final"]], hex(control.value), hex(expected_control))
    print("Scene face clipping", dict(stats))
    return int(stats["exact"] < args.require_matches or stats["mismatch"] != 0)


if __name__ == "__main__":
    raise SystemExit(main())
