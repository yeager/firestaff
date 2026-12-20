#!/usr/bin/env python3
"""Verify the bounded title pose-copy and camera gate against retail SH-2 code.

The source object is read from the captured global. The replacement/addition
argument is an explicit input. The test does not establish historical execution.
"""
import argparse
import ctypes
import hashlib
from pathlib import Path

BASE = 0x06000000
CODE = 0x06010000
MASK = 0xffffffff
DM_HASH = "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124"
RAM_HASH = "f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39"


def signed(v, bits):
    return v - (1 << bits) if v & (1 << (bits - 1)) else v


class Machine:
    def __init__(self, ram):
        self.ram = ram
        self.mem = {}
        self.r = [0] * 16
        self.t = False
        self.pr = 0
        self.stores = []

    def read(self, addr, size):
        if not BASE <= addr <= BASE + len(self.ram) - size:
            raise ValueError(f"Unmapped read {addr:08x}")
        return int.from_bytes(bytes(self.mem.get(addr+i, self.ram[addr+i-BASE])
                                    for i in range(size)), "big")

    def write(self, addr, size, value):
        if not BASE <= addr <= BASE + len(self.ram) - size:
            raise ValueError(f"Unmapped write {addr:08x}")
        for i, b in enumerate((value & ((1 << (size*8))-1)).to_bytes(size,"big")):
            self.mem[addr+i] = b

    def plain(self, pc):
        op = self.read(pc, 2)
        n, m, d = (op >> 8) & 15, (op >> 4) & 15, op & 15
        top = op >> 12
        r = self.r
        def put(reg, val):
            r[reg] = val & MASK
        def store(addr, size, val):
            self.write(addr & MASK, size, val)
            self.stores.append((pc, addr & MASK, size, val & ((1 << (8*size))-1)))
        if op == 0x0009:
            pass
        elif top == 13:
            put(n, self.read(((pc+4)&~3)+(op&255)*4,4))
        elif top == 9:
            put(n, signed(self.read(pc+4+(op&255)*2,2),16))
        elif top == 5:
            put(n,self.read((r[m]+d*4)&MASK,4))
        elif top == 1:
            store(r[n]+d*4,4,r[m])
        elif op & 0xff00 == 0x8500:
            put(0,signed(self.read((r[m]+d*2)&MASK,2),16))
        elif op & 0xff00 == 0x8100:
            store(r[m]+d*2,2,r[0])
        elif top == 6 and d == 3:
            put(n,r[m])
        elif top == 6 and d in (1,2):
            size = 2 if d == 1 else 4
            v = self.read(r[m],size)
            put(n,signed(v,16) if size == 2 else v)
        elif top == 6 and d == 13:
            put(n,r[m]&65535)
        elif top == 6 and d == 6:
            addr = r[m]
            put(n,self.read(addr,4))
            if n != m:
                put(m,addr+4)
        elif top == 2 and d in (1,2):
            store(r[n],2 if d == 1 else 4,r[m])
        elif top == 2 and d == 6:
            put(n,r[n]-4)
            store(r[n],4,r[m])
        elif top == 2 and d == 8:
            self.t = (r[n] & r[m]) == 0
        elif top == 2 and d == 9:
            put(n,r[n]&r[m])
        elif top == 3 and d == 12:
            put(n,r[n]+r[m])
        elif top == 7:
            put(n,r[n]+signed(op&255,8))
        elif top == 14:
            put(n,signed(op&255,8))
        elif op & 0xf0ff == 0x4000:
            put(n,r[n]<<1)
        elif op & 0xf0ff == 0x4008:
            put(n,r[n]<<2)
        elif op == 0x4f22:
            put(15,r[15]-4)
            store(r[15],4,self.pr)
        elif op == 0x4f26:
            self.pr = self.read(r[15],4)
            put(15,r[15]+4)
        else:
            raise ValueError(f"Unsupported {op:04x} at {pc:08x}")

    def run(self, start, stops):
        pc = start
        for _ in range(256):
            if pc in stops:
                return pc
            op = self.read(pc,2)
            high = op >> 8
            if high in (0x89,0x8b,0x8d,0x8f):
                taken = self.t if high in (0x89,0x8d) else not self.t
                dest = (pc+4+signed(op&255,8)*2)&MASK if taken else pc+(4 if high in (0x8d,0x8f) else 2)
                if high in (0x8d,0x8f):
                    self.plain(pc+2)
                pc = dest
            elif op >> 12 == 10:
                dest = (pc+4+signed(op&4095,12)*2)&MASK
                self.plain(pc+2)
                pc = dest
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc+2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("Instruction budget exceeded")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("--native-library", type=Path)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if (hashlib.sha256(dm).hexdigest() != DM_HASH or
        hashlib.sha256(ram).hexdigest() != RAM_HASH or len(ram) != 0x100000):
        raise ValueError("Input identity mismatch")
    for start, end in ((0x06010cce,0x06010cd6),(0x06010cfc,0x06010d30),(0x060892ce,0x060893c4),
                       (0x060114e6,0x060114fe)):
        if ram[start-BASE:end-BASE] != dm[start-CODE:end-CODE]:
            raise ValueError(f"Captured code differs at {start:08x}")
    m = Machine(ram)
    # The preceding call receives the pose-related pointer on the stack.
    # Stop before entering the external function.
    m.r[15] = 0x060ff000
    m.write(m.r[15]+4,4,m.read(0x06064564,4))
    if m.run(0x06010cce,{0x06010cd4}) != 0x06010cd4 or (
        m.r[4],m.r[5],m.r[1]) != (0x060645c8,m.read(0x06064564,4),0x0601f6e0):
        raise ValueError("Preceding call setup mismatch")
    pose = m.read(0x0606455c,4)
    # 06010142 loads R8 from this global in the enclosing routine.
    source = m.read(0x06064568,4)
    if m.read(0x06064560,4) != pose:
        raise ValueError("Pose destination pointers do not alias")
    third_angle = m.read(pose+16,2)
    first_angle, second_angle = m.read(source+6,2), m.read(source+16,2)
    m.r[8] = source
    m.r[3] = pose  # 06010cf4..cf6 loads the second destination pointer.
    m.run(0x06010cf8,{0x06010d30})
    if args.native_library:
        native = ctypes.CDLL(str(args.native_library.resolve())).nexus_v1_title_pose_apply
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int]
        native.restype = ctypes.c_int
        destination = ctypes.create_string_buffer(ram, len(ram))
        if not native(destination, len(ram), 1):
            raise ValueError("Native pose copy rejected")
        expected = bytearray(ram)
        for pc, addr, width, value in m.stores:
            offset = addr - BASE
            expected[offset:offset+width] = value.to_bytes(width, "big")
        if destination.raw != expected:
            raise ValueError("Native pose stores differ from SH-2")
        print("PASS: native pose stores match the complete SH-2 RAM result")
    if (m.read(pose+12,2),m.read(pose+14,2),m.read(pose+16,2)) != (
            first_angle,second_angle,third_angle):
        raise ValueError("Pose angle source mismatch")
    for i in range(3):
        value = m.read(pose+i*4,4)
        if i == 1:
            value = (value+m.read(m.read(0x06064564,4)+16,4)) & MASK
        if m.read(0x0604be38+i*4,4) != value:
            raise ValueError("Pose copy mismatch")
    # Execute the replacement path of the camera setter. The stack argument
    # controls replacement versus addition and is explicitly zero here.
    # Poison only the fields this path replaces, retaining the first translation.
    for address, width in ((0x06097088,12),(0x06097094,6),(0x0609709c,4)):
        m.write(address,width,(1 << (width*8))-1)
        if args.native_library:
            ctypes.memset(ctypes.addressof(destination) + address - BASE, 0xff, width)
    m.r[4],m.r[5],m.r[6],m.r[7] = 1,0x0604be38,pose+12,0
    m.r[15],m.pr = 0x060ff000,0x060ff100
    m.write(m.r[15],4,0)
    m.run(0x060892ce,{0x060ff100})
    if args.native_library:
        camera_apply = ctypes.CDLL(str(args.native_library.resolve())).nexus_v1_title_camera_apply
        camera_apply.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int]
        camera_apply.restype = ctypes.c_int
        expected = bytearray(destination.raw)
        expected[0x97088:0x970a0] = m.read(0x06097088,24).to_bytes(24,"big")
        if not camera_apply(destination,len(ram),1) or destination.raw != expected:
            raise ValueError("Native camera replacement differs from SH-2")
        print("PASS: native camera replacement matches SH-2 RAM")
    for i in range(3):
        if m.read(0x06097088+i*4,4) != m.read(0x0604be38+i*4,4):
            raise ValueError("Camera origin mismatch")
        if m.read(0x06097094+i*2,2) != m.read(pose+12+i*2,2):
            raise ValueError("Camera angle mismatch")
    if m.read(0x0609709c,4) != 0:
        raise ValueError("Camera order mismatch")
    # Compare against the original capture before any interpreter writes.
    for address, width in ((0x0609707c,12),(0x06097088,12),
                           (0x06097094,6),(0x0609709c,4)):
        captured = int.from_bytes(ram[address-BASE:address-BASE+width], "big")
        if m.read(address,width) != captured:
            raise ValueError(f"Captured camera differs at {address:08x}")
    captured_gate = m.read(0x0606460c,4)
    for gate, expected in ((captured_gate,0x060114fe if captured_gate == 0 else 0x060114ee),
                           (0,0x060114fe),(1,0x060114ee)):
        m.write(0x0606460c,4,gate)
        if m.run(0x060114e6,{0x060114ee,0x060114fe}) != expected:
            raise ValueError("Gate branch mismatch")
    print(f"PASS: source pose copy, camera replacement and both gate branches; captured gate={captured_gate}")
    print("The replacement argument is an explicit seed; historical execution is checked separately.")


if __name__ == "__main__":
    main()
