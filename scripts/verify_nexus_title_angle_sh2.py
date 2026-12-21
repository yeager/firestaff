#!/usr/bin/env python3
"""Verify the bounded mode-zero title angle store and its caller word copy."""
import argparse
import hashlib
from pathlib import Path
from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH
from verify_nexus_title_setup_sh2 import SetupMachine, RAM_HASHES

class AngleMachine(SetupMachine):
    def plain(self, pc):
        op = self.read(pc, 2)
        if op >> 8 == 0x88:  # CMP/EQ #imm,R0
            imm = op & 255
            imm = imm - 256 if imm & 128 else imm
            self.t = self.r[0] == (imm & 0xffffffff)
        else:
            super().plain(pc)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if (hashlib.sha256(dm).hexdigest() != DM_HASH or
        hashlib.sha256(ram).hexdigest() not in RAM_HASHES or len(ram) != 0x100000):
        raise ValueError("Input identity mismatch")
    if dm[0x100c:0x101c] != bytes.fromhex("d205602288028f024f26a001e403e400") or \
            int.from_bytes(dm[0x1024:0x1028], "big") != 0x0604be2c:
        raise ValueError("Initial mode branch differs")
    if dm[0x15fa:0x160c] != bytes.fromhex("d242420b0009d14167f3d6427704d3422102") or \
            int.from_bytes(dm[0x1704:0x1708], "big") != 0x06017e30 or \
            int.from_bytes(dm[0x1708:0x170c], "big") != 0x0604be2c:
        raise ValueError("Initial state writer differs")
    for start, end in ((0x060110ac,0x06011100),(0x06021092,0x0602109a),
                       (0x06089052,0x06089078),(0x060116ce,0x060116e0)):
        if ram[start-BASE:end-BASE] != dm[start-CODE:end-CODE]:
            raise ValueError(f"Code differs at {start:08x}")
    m = AngleMachine(ram)
    m.r[14] = 0x0604950c
    m.run(0x06089052, {0x06089078})
    for index, source_offset in enumerate((4, 12, 16, 8, 20)):
        if m.read(0x060970a0 + index*4, 4) != m.read(0x0604950c + source_offset, 4):
            raise ValueError("Title scene pointer store differs")
    print("PASS: title scene pointer bindings")
    m = AngleMachine(ram)
    m.run(0x060116ce, {0x060116da})
    m.plain(0x060116de)  # RTS delay slot
    expected_stores = [(0x060116d4, 0x0604be30, 2, 0x2000),
                       (0x060116d6, 0x0604be34, 2, 0),
                       (0x060116de, 0x0606460c, 4, 0)]
    if m.stores != expected_stores:
        raise ValueError("Title initialization flag stores differ")
    print("PASS: title angle and scene gate initialization stores")
    # The title frame update copies the live slot's angle plus the scene
    # offset to the second light word before the direct light setup call.
    for offset in (None, 0x8001, 0xffff):
        m = AngleMachine(ram)
        m.r[8] = 0x0606455c
        slot = m.read(0x06064568, 4)
        if offset is not None:
            m.write(0x060494e4, 2, offset)
        expected = (m.read(slot + 16, 2) + m.read(0x060494e4, 2)) & 0xffff
        m.run(0x060114d0, {0x060114e0})
        if m.stores != [(0x060114de, 0x0604be32, 2, expected)]:
            raise ValueError("Title light angle update differs")
    print("PASS: title light angle uses the live slot and wraps the scene offset")
    for mode, boundary in ((0,0x06011100),(1,0x06011140),
                           (2,0x06011120),(3,0x0601112c)):
        m = AngleMachine(ram)
        m.r[4], m.r[15], m.pr = mode, 0x060ff000, 0x060ff100
        m.write(0x06064546,2,0x1234)
        m.run(0x060110ac,{0x060110c2})
        if m.r[11] != mode or m.r[2] != 0x0602e4a0:
            raise ValueError("Mode setup mismatch")
        # External JSR 0602E4A0: execute delay slot, assume ABI-preserved
        # R11/R13/R14/R15. No effects of that call are modeled.
        m.plain(0x060110c4)
        m.run(0x060110c6,{boundary})
        expected = 0x8000 if mode == 0 else 0x1234
        if m.read(0x06064546,2) != expected:
            raise ValueError(f"Unexpected angle store for mode {mode}")
        if mode == 0:
            stores = [(pc,addr,size,val) for pc,addr,size,val in m.stores
                      if addr == 0x06064546]
            if stores != [(0x060110fc,0x06064546,2,0x8000)]:
                raise ValueError("Unexpected writer")
            original = int.from_bytes(ram[0x64546:0x64548],"big")
            if expected != original:
                raise ValueError("Captured angle mismatch")
            m.r[14] = 0x06064544
            m.run(0x06021092,{0x06021096})
            m.plain(0x06021098)  # JSR delay slot
            if (m.r[3],m.r[5]) != (0x0601f584,0xffff8000):
                raise ValueError("Caller angle argument mismatch")
            print("PASS: mode 0 stores 8000 at 06064546; caller passes signed 8000 to 0601F584")
    print("PASS: modes 1/2/3 bypass the literal store before their respective boundaries")
    print("PASS: initial branch selects mode 3 for state 2 and mode 0 otherwise")
    print("PASS: initial state writer stores the return from 06017E30 at 0604BE2C")
    print("Mode is an explicit input; external call effects and historical execution are unverified.")

if __name__ == "__main__":
    main()
