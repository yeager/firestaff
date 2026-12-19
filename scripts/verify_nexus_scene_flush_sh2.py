#!/usr/bin/env python3
"""Compare the native flush plan with a bounded SH-2 instruction witness.

The trace observes count stores. The initial count, pending values and link
base use the pinned snapshot as a seed. Previous control and r14 are explicit
test inputs because the trace does not capture those per-event values.
"""
import argparse
import csv
import ctypes as C
import hashlib
from pathlib import Path

RAM_BASE = 0x06000000
CODE_BASE = 0x06010000
START, STOP = 0x06083ee4, 0x06083f34
PINS = {
    "japanese-retail/DM.BIN": "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124",
    "scene-combined-evidence/dumps/wram-hi.bin": "58fe3672bf632710c980f17615672ef265ebd67f388c89769e377e2100d87fda",
    "scene-combined-evidence/dumps/sh2-memory-write-trace.csv": "996f58420bb64511788c793e331cece50519be00f34f9443e46feda3b4e51912",
    "scene-combined-evidence/dumps/sh2-memory-write-trace-bundle.txt": "b66e2de179e73b2e8b2f2c04706f8efe07da02ea1bef43136a344a5fa79f2248",
}

def signed(value, bits):
    value &= (1 << bits) - 1
    return value - (1 << bits) if value & (1 << (bits - 1)) else value

class Input(C.Structure):
    _fields_ = [(k, C.c_uint32) for k in ("count", "vdp1_bus", "pending", "extra")] + [
        (k, C.c_uint16) for k in ("link_base", "previous_control", "link_word")]

class Plan(C.Structure):
    _fields_ = [(k, C.c_uint32) for k in
                ("previous_address", "count_before_increment", "updated_count", "end_marker_address")] + [
                    (k, C.c_uint16) for k in ("previous_control", "previous_link", "stack_link", "end_marker")]

def execute(ram, seed):
    overlay = {}
    def read(address, size):
        if address < RAM_BASE or address + size > RAM_BASE + len(ram):
            if all(address + i in overlay for i in range(size)):
                return int.from_bytes(bytes(overlay[address+i] for i in range(size)), "big")
            raise ValueError(f"Unmapped read {address:x}")
        return int.from_bytes(bytes(overlay.get(address+i, ram[address+i-RAM_BASE])
                                    for i in range(size)), "big")
    def write(address, size, value):
        for i, byte in enumerate((value & ((1 << (size*8))-1)).to_bytes(size, "big")):
            overlay[address+i] = byte
    r = [0] * 16
    r[14] = signed(seed.link_word, 16) & 0xffffffff
    r[15] = 0x060ff000
    r[12], r[13] = 0x060951e8, 0x060951dc
    destination = 0x060ff100
    write(r[15], 4, destination)
    for address, value in ((0x060951c0, seed.count), (0x060951cc, seed.vdp1_bus),
                           (0x060951dc, seed.pending), (0x060951e8, seed.extra)):
        write(address, 4, value)
    write(0x060951d0, 2, seed.link_base)
    previous = seed.vdp1_bus + (seed.count - 1)*32
    write(previous, 2, seed.previous_control)
    stores = []
    pc = START
    while pc < STOP:
        op = read(pc, 2)
        n, m = (op >> 8) & 15, (op >> 4) & 15
        top = op >> 12
        if top == 13:
            r[n] = read(((pc+4) & ~3) + (op & 255)*4, 4)
        elif top == 9:
            r[n] = signed(read(pc+4+(op & 255)*2, 2), 16) & 0xffffffff
        elif op & 0xf00f == 0x6003:
            r[n] = r[m]
        elif op & 0xf00f == 0x6002:
            r[n] = read(r[m], 4)
        elif op & 0xf00f == 0x6001:
            r[n] = signed(read(r[m], 2), 16) & 0xffffffff
        elif op & 0xf00f in (0x2001, 0x2002):
            size = 2 if op & 15 == 1 else 4
            write(r[n], size, r[m])
            stores.append((pc, r[n], size, r[m] & ((1 << (size*8))-1)))
        elif op & 0xf00f == 0x300c:
            r[n] = (r[n] + r[m]) & 0xffffffff
        elif op & 0xf00f == 0x200b:
            r[n] |= r[m]
        elif top == 7:
            r[n] = (r[n] + signed(op & 255, 8)) & 0xffffffff
        elif op & 0xf0ff == 0x4008:
            r[n] = (r[n] << 2) & 0xffffffff
        elif op & 0xf0ff == 0x4000:
            r[n] = (r[n] << 1) & 0xffffffff
        elif op & 0xff00 == 0x8100:
            address = r[(op >> 4) & 15] + (op & 15)*2
            write(address, 2, r[0])
            stores.append((pc, address, 2, r[0] & 0xffff))
        else:
            raise ValueError(f"Unsupported instruction {op:04x} at {pc:08x}")
        pc += 2
    return read, stores, destination

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("library", type=Path)
    args = parser.parse_args()
    for path, digest in PINS.items():
        if hashlib.sha256((args.root / path).read_bytes()).hexdigest() != digest:
            raise ValueError(f"Hash mismatch: {path}")
    ram = (args.root / "scene-combined-evidence/dumps/wram-hi.bin").read_bytes()
    dm = (args.root / "japanese-retail/DM.BIN").read_bytes()
    if ram[START-RAM_BASE:STOP-RAM_BASE] != dm[START-CODE_BASE:STOP-CODE_BASE]:
        raise ValueError("Captured code differs from retail")
    word = lambda offset: int.from_bytes(ram[offset:offset+4], "big")
    pending, extra = word(0x951dc), word(0x951e8)
    base_link = word(0x951d0) >> 16
    with (args.root / "scene-combined-evidence/dumps/sh2-memory-write-trace.csv").open(newline="") as stream:
        rows = list(csv.DictReader(stream))
    observed = []
    previous = None
    for row in rows:
        pc = int(row["instruction_pc"], 0)
        if pc == 0x06083f10:
            if previous is not None or int(row["address"], 0) != 0x060951c0:
                raise ValueError("Unexpected count store")
            previous = (row["sh2"], int(row["value"], 0))
        elif pc == 0x06083f22:
            value = int(row["value"], 0)
            if previous is None or previous != (row["sh2"], value-1) or int(row["address"], 0) != 0x060951c0:
                raise ValueError("Unpaired increment")
            observed.append(previous[1])
            previous = None
    if previous is not None or not observed:
        raise ValueError("Incomplete count trace")
    fn = C.CDLL(str(args.library.resolve())).nexus_v1_scene_flush_plan
    fn.argtypes = [C.POINTER(Input), C.POINTER(Plan)]
    seeds = []
    for count_before in observed:
        # Seed unobserved values explicitly. The trace establishes the sum.
        count = count_before - pending - extra
        if count <= 0:
            raise ValueError("Snapshot seed cannot represent observed sum")
        seeds.append(Input(count, word(0x951cc), pending, extra, base_link, 0x32, 0x1234))
    # Exercise nonzero pending values as a separate arithmetic witness.
    seeds.append(Input(0x94, word(0x951cc), 2, 3, base_link, 0x5000, 0xabcd))
    for seed in seeds:
        fn_seed = C.byref(seed)
        plan = Plan()
        if not fn(fn_seed, C.byref(plan)):
            raise ValueError("Native plan rejected witness")
        read, stores, destination = execute(ram, seed)
        expected = [(0x6083f00, plan.previous_address, 2, plan.previous_control),
                    (0x6083f02, plan.previous_address+2, 2, plan.previous_link),
                    (0x6083f10, 0x60951c0, 4, plan.count_before_increment),
                    (0x6083f1c, destination+2, 2, plan.stack_link),
                    (0x6083f22, 0x60951c0, 4, plan.updated_count),
                    (0x6083f32, plan.end_marker_address, 2, plan.end_marker)]
        if stores != expected or read(0x60951c0, 4) != plan.updated_count:
            raise ValueError(f"SH-2 mismatch: {stores!r} != {expected!r}")
    print(f"PASS: {len(observed)} trace-seeded and 1 arithmetic SH-2 executions match the native plan")
    print("Count sums are traced. Other per-event inputs use snapshot or explicit test seeds.")

if __name__ == "__main__":
    main()
