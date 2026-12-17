#!/usr/bin/env python3
"""Compare native textured command fields to Ymir SH-2 stores."""
import argparse
import collections
import csv
import ctypes
from pathlib import Path

BASE = 0x06000000
FIELDS = ("0x608f53e", "0x608f55a", "0x608f570", "0x608f542", "0x608f546")


def rows(path):
    with path.open(newline="") as stream:
        return list(csv.DictReader(stream))


class Fields(ctypes.Structure):
    _fields_ = [(k, ctypes.c_uint32) for k in (
        "rotation_control", "state_pmod", "context_pmod", "palette_mode", "colour_base")] + [
        ("descriptor", ctypes.c_uint16 * 4)]


class Words(ctypes.Structure):
    _fields_ = [(k, ctypes.c_uint16) for k in ("control", "pmod", "colour", "source", "size")]


def load_commands(dumps, frame, context_hook=None):
    for prefix in ("read", "write"):
        receipt = dict(line.split("=", 1) for line in
                       (dumps / f"sh2-memory-{prefix}-trace-bundle.txt").read_text().splitlines()
                       if "=" in line)
        if receipt.get("bundle_complete") != "1" or any(
                receipt.get(k) != "0" for k in ("master_dropped", "slave_dropped")):
            raise ValueError(f"Incomplete {prefix} trace")
    ram = (dumps / "wram-hi.bin").read_bytes()
    reads = collections.defaultdict(list)
    for r in rows(dumps / "sh2-memory-read-register-snapshots.csv"):
        if r["vdp1_frame"] == str(frame) and r["instruction_pc"] == "0x608f560":
            reads[r["sh2"]].append(r)
    writes = rows(dumps / "sh2-memory-write-trace.csv")
    overlay, groups, current = {}, collections.defaultdict(list), {}

    def read(address, size):
        offset = address - BASE
        if offset < 0 or offset + size > len(ram):
            raise ValueError("Source outside captured RAM")
        return int.from_bytes(bytes(overlay.get(address + i, ram[offset+i]) for i in range(size)), "big")

    for row in writes:
        if row["vdp1_frame"] != str(frame):
            continue
        cpu, pc = row["sh2"], row["instruction_pc"]
        addr, value, width = int(row["address"], 0), int(row["value"], 0), int(row["width"])
        if pc == FIELDS[0]:
            i = len(groups[cpu])
            if i >= len(reads[cpu]):
                raise ValueError("Missing command register snapshot")
            r = reads[cpu][i]
            if int(r["r12"], 0) != addr:
                raise ValueError("Command pointer mismatch")
            desc, face, stack = (int(r[k], 0) for k in ("r3", "r5", "r14"))
            fields = Fields(int(r["r13"], 0), read(stack+48, 4), read(face+12, 4),
                            read(stack+52, 4), read(face+60, 4))
            fields.descriptor[:] = [read(desc+2*j, 2) for j in range(4)]
            if context_hook is not None:
                context_hook(fields, r, read)

            group = (fields, r, {}, addr)
            groups[cpu].append(group)
            current[cpu] = group
        if pc in FIELDS:
            if cpu not in current:
                raise ValueError("Field without a command")
            _, _, actual, base = current[cpu]
            slot = FIELDS.index(pc)
            offset = (0, 4, 6, 8, 10)[slot]
            if addr != base + offset or slot in actual:
                raise ValueError("Unexpected command field")
            actual[slot] = value
        if BASE <= addr and addr + width <= BASE + len(ram) and width in (1, 2, 4):
            for i, byte in enumerate((value & ((1 << (width * 8)) - 1)).to_bytes(width, "big")):
                overlay[addr+i] = byte

    if set(groups) != set(reads) or any(len(groups[cpu]) != len(reads[cpu]) for cpu in reads):
        raise ValueError("Unpaired command records")
    return groups


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dumps", type=Path, required=True)
    parser.add_argument("--library", type=Path, required=True)
    parser.add_argument("--frame", type=int, required=True)
    parser.add_argument("--require-matches", type=int, default=1)
    args = parser.parse_args()
    groups = load_commands(args.dumps, args.frame)
    fn = ctypes.CDLL(str(args.library.resolve())).nexus_v1_scene_texture_command
    fn.argtypes = [ctypes.POINTER(Fields), ctypes.POINTER(Words)]
    stats = collections.Counter()
    for cpu, records in groups.items():
        for fields, r, actual, _ in records:
            partial = (fields.state_pmod & ~0x38) | 4 | fields.descriptor[2]
            if partial & 0xffffffff != int(r["r1"], 0):
                raise ValueError("State PMOD differs from register snapshot")
            out = Words()
            if not fn(ctypes.byref(fields), ctypes.byref(out)):
                raise ValueError("Native command assembly failed")
            expected = [getattr(out, k) for k, _ in Words._fields_]
            stats["exact" if expected == [actual.get(i) for i in range(5)] else "mismatch"] += 1
    print("Scene texture commands", dict(stats))
    return int(stats["exact"] < args.require_matches or stats["mismatch"] != 0)


if __name__ == "__main__":
    raise SystemExit(main())
