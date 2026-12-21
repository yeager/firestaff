#!/usr/bin/env python3
"""Compare live face material application to SH-2 using pinned Ymir inputs."""
import argparse
import csv
import ctypes
import hashlib
from pathlib import Path
from verify_nexus_title_camera_sh2 import Machine, BASE, DM_HASH, signed

class MaterialMachine(Machine):
    def plain(self, pc):
        op = self.read(pc, 2)
        n, m = (op >> 8) & 15, (op >> 4) & 15
        r = self.r
        if op & 0xff00 == 0x8800:
            self.t = r[0] == signed(op & 255, 8) & 0xffffffff
        elif op & 0xf00f == 0x6009:
            r[n] = ((r[m] & 0xffff) << 16) | ((r[m] >> 16) & 0xffff)
        elif op & 0xf00f == 0x200b:
            r[n] = (r[n] | r[m]) & 0xffffffff
        elif op & 0xf00f == 0x200a:
            r[n] = (r[n] ^ r[m]) & 0xffffffff
        elif op & 0xf0ff == 0x4029:
            r[n] >>= 16
        elif op & 0xf0ff == 0x4015:
            self.t = 0 < r[n] < 0x80000000
        elif op & 0xff00 == 0x8400:
            addr = (r[m] + (op & 15)) & 0xffffffff
            r[0] = signed(self.read(addr, 1), 8) & 0xffffffff
        else:
            super().plain(pc)

class Result(ctypes.Structure):
    _fields_ = [("control", ctypes.c_uint32)] + [
        (name, ctypes.c_uint16) for name in
        ("mode", "pmod", "palette", "flags", "material")] + [
        ("write_back", ctypes.c_int), ("continuing", ctypes.c_int)]

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path)
    parser.add_argument("library", type=Path)
    args = parser.parse_args()
    root = args.capture
    ram = (root / "wram-hi.bin").read_bytes()
    dm = (root / "DM.BIN").read_bytes()
    trace = root / "sh2-memory-read-register-snapshots.csv"
    if hashlib.sha256(dm).hexdigest() != DM_HASH or hashlib.sha256(ram).hexdigest() != (
        "a7a2de3b5eb22fae665faba46190ad5932fa4678a2956e7a3424042352632cc3"
    ):
        raise ValueError("Retail image identity differs")
    digest = hashlib.sha256()
    with trace.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    if digest.hexdigest() != "eb73bbb1069c12bc407aee72f5e93c98cc0cf8ceba1e25e0f804cc2305db9b1c":
        raise ValueError("Trace identity differs")
    if ram[0x8f1e4:0x8f29c] != dm[0x7f1e4:0x7f29c]:
        raise ValueError("Material instructions differ from retail")
    fn = ctypes.CDLL(str(args.library.resolve())).nexus_v1_scene_face_material_apply
    fn.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int, ctypes.c_uint32,
                   ctypes.c_uint32, ctypes.POINTER(Result)]
    seen = set()
    counts = dict(direct=0, override=0, remap=0, writes=0)
    with (root / "sh2-memory-read-register-snapshots.csv").open(newline="") as stream:
        for row in csv.DictReader(stream):
            if row["instruction_pc"] != "0x608f0c2":
                continue
            node, face = (int(row[k], 0) for k in ("r4", "r9"))
            if not (BASE <= node <= BASE + len(ram) - 48 and node % 4 == 0 and
                    BASE <= face <= BASE + len(ram) - 12 and face % 2 == 0):
                continue
            if (node, face) in seen:
                continue
            seen.add((node, face))
            check(ram, node, face, fn, counts)
    if not seen:
        raise ValueError("No matching source records")
    # Derive conditional paths from the captured remap table and a traced
    # face. These are controlled inputs, not claims about the captured frame.
    node, face = next(iter(seen))
    derived = dict(direct=0, override=0, remap=0, writes=0)
    for mode in ("override", "remap-write", "remap-no-write"):
        changed = bytearray(ram)
        changed[node-BASE+44:node-BASE+48] = bytes(4)
        if mode == "override":
            changed[node-BASE+44:node-BASE+48] = bytes.fromhex("12344038")
        else:
            index = next(i for i in range(2048)
                         if (changed[0x747a8+i*16+2] == 2) == (mode == "remap-write"))
            changed[face-BASE+8:face-BASE+12] = (0x4000).to_bytes(2, "big") + (0x800 | index).to_bytes(2, "big")
        check(bytes(changed), node, face, fn, derived)
    print("SH-2 material replay", len(seen), counts, "derived paths", derived)

def check(ram, node, face, fn, counts):
    machine = MaterialMachine(ram)
    machine.r[4], machine.r[9], machine.r[14] = node, face, BASE + 0xff000
    machine.run(0x608f1e4, {0x608f1d6, 0x608f29c})
    buf = ctypes.create_string_buffer(ram, len(ram))
    result = Result()
    if not fn(buf, len(ram), 1, node, face, ctypes.byref(result)):
        raise ValueError(f"Native rejected {node:x}/{face:x}")
    stack = machine.r[14]
    expected = (machine.r[10], machine.read(stack + 44, 4),
                machine.read(stack + 48, 4), machine.read(stack + 52, 4))
    actual = (result.control, result.mode, result.pmod, result.palette)
    if actual != expected:
        raise ValueError(f"Material differs {node:x}/{face:x}: {actual} != {expected}")
    writes = [s for s in machine.stores if s[0] in (0x608f272, 0x608f276)]
    if bool(writes) != bool(result.write_back):
        raise ValueError("Write-back decision differs")
    for pc, addr, size, value in writes:
        offset = addr - BASE
        if int.from_bytes(buf.raw[offset:offset+size], "big") != value:
            raise ValueError(f"Write-back differs at {pc:x}")
    override = int.from_bytes(ram[node-BASE+44:node-BASE+48], "big")
    if bool(result.continuing) != bool(override or machine.r[10]):
        raise ValueError("Continuation decision differs")
    flags = int.from_bytes(ram[face-BASE+8:face-BASE+10], "big")
    material = int.from_bytes(ram[face-BASE+10:face-BASE+12], "big")
    counts["override" if override else "remap" if flags >> 14 == 1 and material & 0x800 else "direct"] += 1
    counts["writes"] += bool(writes)

if __name__ == "__main__":
    main()
