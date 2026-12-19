#!/usr/bin/env python3
"""Audit observed flush increments and native command field constraints.

The field inputs below are normalized from observed stores. This checks
encoding constraints and transport, not independent material selection or
complete command ownership. The stack link store lies outside the write
trace's address filter, so its value is checked algebraically only.
"""
import argparse
import csv
import ctypes as C
import hashlib
from pathlib import Path

PINS = {
    "scene-combined-evidence/dumps/wram-hi.bin": "58fe3672bf632710c980f17615672ef265ebd67f388c89769e377e2100d87fda",
    "frame1605-nexus-verified/vdp1-command-trace.csv": "6108792b8ab554a6e1e0ee6a62ccfbc665e917be22c68cb4c1f5b4b0263b99e9",
    "frame1605-nexus-verified/vdp1-capture-bundle.txt": "95c7f2a81aa7602a5e59b291b501a9b137cb697133a94f7c0da401125e947fa8",
    "japanese-retail/DM.BIN": "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124",
    "scene-combined-evidence/dumps/sh2-memory-write-trace.csv": "996f58420bb64511788c793e331cece50519be00f34f9443e46feda3b4e51912",
    "scene-combined-evidence/dumps/sh2-memory-write-trace-bundle.txt": "b66e2de179e73b2e8b2f2c04706f8efe07da02ea1bef43136a344a5fa79f2248",
    "ymir-profile-title-flags-first/dumps/sh2-memory-write-trace.csv": "5cf930dc1dfbbc0a3723cf11684a3b8992fb67f9e9903ebb5733ad2080226155",
    "ymir-profile-title-flags-first/dumps/sh2-memory-write-trace-bundle.txt": "463cbc9ca785330f6fe34635fe3791fdaff9a18b9d4fcced3b3d9f01ce752a44",
}

class Fields(C.Structure):
    _fields_ = [(name, C.c_uint32) for name in
                ("rotation_control", "state_pmod", "context_pmod", "palette_mode", "colour_base")] + [
                    ("descriptor", C.c_uint16 * 4)]

class Words(C.Structure):
    _fields_ = [(name, C.c_uint16) for name in ("control", "pmod", "colour", "source", "size")]

class FlushInput(C.Structure):
    _fields_ = [(name, C.c_uint32) for name in ("count", "vdp1_bus", "pending", "extra")] + [
        (name, C.c_uint16) for name in ("link_base", "previous_control", "link_word")]

class FlushPlan(C.Structure):
    _fields_ = [(name, C.c_uint32) for name in
                ("previous_address", "count_before_increment", "updated_count", "end_marker_address")] + [
        (name, C.c_uint16) for name in ("previous_control", "previous_link", "stack_link", "end_marker")]

def trace(root, path):
    with (root / path).open(newline="") as stream:
        return list(csv.DictReader(stream))

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("library", type=Path)
    args = parser.parse_args()
    for path, digest in PINS.items():
        if hashlib.sha256((args.root / path).read_bytes()).hexdigest() != digest:
            raise ValueError(f"Hash mismatch: {path}")
    dm = (args.root / "japanese-retail/DM.BIN").read_bytes()
    # Actual SH-2 06083f0c..06083f22 lies at file offset 0x73f0c.
    if dm[0x73f0c:0x73f24] != bytes.fromhex(
            "d334310c2412601362f240086131301c81216e427e0124e2"):
        raise ValueError("Flush instruction sequence differs")
    rows = trace(args.root, "scene-combined-evidence/dumps/sh2-memory-write-trace.csv")
    events, pending = [], None
    for row in rows:
        pc = int(row["instruction_pc"], 0)
        if pc not in (0x6083f10, 0x6083f22):
            continue
        if row["origin"] != "cpu" or int(row["address"], 0) != 0x60951c0 or row["width"] != "4":
            raise ValueError("Unexpected count store")
        value = int(row["value"], 0)
        if pc == 0x6083f10:
            if pending is not None:
                raise ValueError("Unpaired count store")
            pending = (row["sh2"], value)
        else:
            if pending is None or pending[0] != row["sh2"] or value != pending[1] + 1:
                raise ValueError("Count increment differs")
            events.append(pending[1])
            pending = None
    if pending is not None or not events:
        raise ValueError("Incomplete flush observations")
    # 06083f12..1c computes (old count * 4 + word at 060951d0)
    # modulo 16 bits. Link stores are on the stack and were not captured.
    for count in events:
        base_link = 0x1874  # captured word in scene-combined WRAM
        target = (base_link * 8 + count * 32)
        if target > 0x7ffe0 or ((target >> 3) & 0xffff) != ((base_link + 4*count) & 0xffff):
            raise ValueError("Link arithmetic outside VRAM")
    ram = (args.root / "scene-combined-evidence/dumps/wram-hi.bin").read_bytes()
    if int.from_bytes(ram[0x951d0:0x951d2], "big") != 0x1874:
        raise ValueError("Snapshot link base differs")
    library = C.CDLL(str(args.library.resolve()))
    plan = library.nexus_v1_scene_flush_plan
    plan.argtypes = [C.POINTER(FlushInput), C.POINTER(FlushPlan)]
    plan.restype = C.c_int
    def long_at(offset):
        return int.from_bytes(ram[offset:offset+4], "big")
    bus, pending_count, extra = (long_at(x) for x in (0x951cc, 0x951dc, 0x951e8))
    for count in events:
        # Snapshot globals and observed counts are combined as a diagnostic.
        # The previous control and link word were not captured at these stores.
        inputs = FlushInput(count, bus, pending_count, extra, 0x1874, 0, 0)
        result = FlushPlan()
        total = count + pending_count + extra
        if not plan(C.byref(inputs), C.byref(result)) or (
                result.previous_address, result.updated_count, result.end_marker_address,
                result.stack_link) != (bus + 32*(count-1), total+1, bus + 32*total,
                                       (0x1874 + 4*total) & 0xffff):
            raise ValueError("Native flush plan differs from snapshot arithmetic")
    for pc, destination, source in ((0x6083f8e, 0x60951f8, 0x951d8),
                                    (0x6083f96, 0x60951fc, 0x951e4)):
        stores = [r for r in rows if int(r["instruction_pc"], 0) == pc]
        expected = int.from_bytes(ram[source:source+4], "big")
        if len(stores) != len(events) or any(
                int(r["address"], 0) != destination or int(r["value"], 0) != expected
                for r in stores):
            raise ValueError("Buffer reset differs from snapshot")
    # Independent VDP1 execution capture. Frame number alone does not establish
    # a shared session with the SH-2 trace above.
    commands = [r for r in trace(args.root, "frame1605-nexus-verified/vdp1-command-trace.csv")
                if r["frame"] == "1605"]
    if [int(r["index"]) for r in commands] != list(range(len(commands))):
        raise ValueError("Incomplete VDP1 command sequence")
    links = 0
    for current, following in zip(commands, commands[1:]):
        control = int(current["word0"], 0)
        if control & 0x8000 or ((control >> 12) & 3) not in (1, 2):
            continue
        if int(current["word1"], 0) * 8 != int(following["address"], 0):
            raise ValueError("Executed VDP1 link differs")
        links += 1
    if not links:
        raise ValueError("No executed VDP1 links")
    fn = library.nexus_v1_scene_texture_command
    fn.argtypes = [C.POINTER(Fields), C.POINTER(Words)]
    pcs = (0x608f53e, 0x608f55a, 0x608f570, 0x608f542, 0x608f546)
    records, current = [], None
    for row in trace(args.root, "ymir-profile-title-flags-first/dumps/sh2-memory-write-trace.csv"):
        pc = int(row["instruction_pc"], 0)
        if pc == pcs[0]:
            current = {}
            records.append(current)
        if pc in pcs:
            if current is None or pc in current:
                raise ValueError("Unpaired command field")
            current[pc] = int(row["value"], 0)
    for record in records:
        if len(record) != len(pcs):
            raise ValueError("Incomplete command fields")
        control, pmod, colour, source, size = (record[pc] for pc in pcs)
        # Normalize observed fields to one possible input. These inputs are
        # deliberately not claimed as the original renderer state.
        fields = Fields((control & 0x30) << 10, pmod, 0, 0, 0,
                        (C.c_uint16 * 4)(source, size, pmod & 0x38, colour))
        output = Words()
        if not fn(C.byref(fields), C.byref(output)):
            raise ValueError("Native command rejected")
        if tuple(getattr(output, k) for k, _ in Words._fields_) != (control, pmod, colour, source, size):
            raise ValueError("Native command field constraints differ")
    if not records:
        raise ValueError("No complete texture commands")
    print(f"PASS: {len(events)} observed count increments {events}; {len(records)} command field encodings")
    print(f"{links} independently captured VDP1 jump/call links match execution")
    print("Flush link values are algebraic checks using snapshot base. Field inputs are normalized from stores.")
    print("No independent material, per-command link, or command ordering attestation.")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
