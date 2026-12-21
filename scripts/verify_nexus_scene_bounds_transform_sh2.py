#!/usr/bin/env python3
"""Compare the native bounds transform with the retail SH-2 loops."""
import argparse
import ctypes
import hashlib
from pathlib import Path

from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH, RAM_HASH
from verify_nexus_scene_normal_code_sh2 import NormalMachine
from verify_nexus_scene_transform_point_sh2 import PointMachine
from verify_nexus_title_camera_sh2 import signed


class DispatchMachine(NormalMachine):
    def __init__(self, ram):
        super().__init__(ram)
        self.mac = 0

    def plain(self, pc):
        op = self.read(pc, 2)
        n, m = (op >> 8) & 15, (op >> 4) & 15
        if op & 0xf00f == 0x000e:  # MOV.L @(R0,Rm),Rn
            self.r[n] = self.read((self.r[0] + self.r[m]) & 0xffffffff, 4)
        elif op in (0x4f02, 0x4f12):  # STS.L MACH/MACL,@-R15
            self.r[15] -= 4
            value = (self.mac >> 32) if op == 0x4f02 else (self.mac & 0xffffffff)
            self.write(self.r[15], 4, value)
            self.stores.append((pc, self.r[15], 4, value))
        elif op in (0x4f06, 0x4f16):  # LDS.L @R15+,MACH/MACL
            value = self.read(self.r[15], 4)
            self.r[15] += 4
            self.mac = ((value << 32) | (self.mac & 0xffffffff)) if op == 0x4f06 else \
                ((self.mac & 0xffffffff00000000) | value)
        else:
            super().plain(pc)

    def dispatch(self, start, stop):
        pc = start
        for _ in range(65536):
            if pc == stop:
                return
            op = self.read(pc, 2)
            high = op >> 8
            if op & 0xf0ff in (0x400b, 0x402b):  # JSR/JMP
                dest = self.r[(op >> 8) & 15]
                if op & 0xf0ff == 0x400b:
                    self.pr = pc + 4
                self.plain(pc + 2)
                pc = dest
            elif op == 0x000b:
                dest = self.pr
                self.plain(pc + 2)
                pc = dest
            elif high in (0x89, 0x8b, 0x8d, 0x8f):
                taken = self.t if high in (0x89, 0x8d) else not self.t
                dest = (pc + 4 + signed(op & 255, 8)*2) & 0xffffffff if taken else \
                    pc + (4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = dest
            elif op >> 12 == 10:
                dest = (pc + 4 + signed(op & 4095, 12)*2) & 0xffffffff
                self.plain(pc + 2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("Dispatch instruction budget exceeded")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("native_library", type=Path)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    ram_hashes = {RAM_HASH, "c3278e328ec0278b73aaa48819ef74194ea29f32a0b8705b9aec192ccca28ab3"}
    if hashlib.sha256(dm).hexdigest() != DM_HASH or hashlib.sha256(ram).hexdigest() not in ram_hashes:
        raise ValueError("Retail source identity differs")
    for start, stop in ((0x0608a376, 0x0608a3ac), (0x0608ee78, 0x0608eec8),
                        (0x0608eef0, 0x0608efb4)):
        if ram[start-BASE:stop-BASE] != dm[start-CODE:stop-CODE]:
            raise ValueError("Retail instructions differ")
    native = ctypes.CDLL(str(args.native_library.resolve())).nexus_v1_scene_bounds_transform
    native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int,
                       ctypes.c_uint32, ctypes.c_uint32]
    native.restype = ctypes.c_int
    seed = bytearray(ram)
    context, node = 0x060ff000, 0x060ff100
    flags, points, indices, scratch = 0x060ff200, 0x060ff300, 0x060ff402, 0x060ff800
    matrix, source, direction = 0x06096a18, 0x06097070, 0x06097070
    records = []
    for offset in range(0x60000, 0x70000, 2):
        record = ram[offset:offset+12]
        a, b = int.from_bytes(record[:2], "big"), int.from_bytes(record[2:4], "big")
        if a < 8 and b < 8 and record not in records:
            records.append(record)
            if len(records) == 3:
                break
    if len(records) != 3:
        raise ValueError("Retail index records missing")

    def store(address, value):
        seed[address-BASE:address-BASE+4] = value.to_bytes(4, "big")

    for offset, value in ((40, points), (64, direction), (68, matrix), (72, matrix)):
        store(context+offset, value)
    for offset, value in ((0, 8), (4, 3), (8, indices), (12, source),
                          (16, source), (32, flags), (40, points)):
        store(node+offset, value)
    seed[indices-BASE:indices-BASE+36] = b"".join(records)
    # Execute the point batch before the normal dispatcher, which indexes
    # the transformed vertices through the fixed work-RAM context.
    dispatch_seed = bytearray(seed)
    fixed_context = 0x06096880
    dispatch_seed[fixed_context-BASE:fixed_context-BASE+76] = seed[context-BASE:context-BASE+76]
    point = PointMachine(dispatch_seed)
    for reg, value in {4: matrix, 5: source, 6: 8, 7: points}.items():
        point.r[reg] = value
    point.run(0x0608ee7c, {0x0608eec8})
    expected = bytearray(dispatch_seed)
    for _, address, width, value in point.stores:
        expected[address-BASE:address-BASE+width] = value.to_bytes(width, "big")
    face_input = bytearray(expected)
    machine = DispatchMachine(expected)
    machine.r[4], machine.r[15], machine.pr = node, scratch, 0x060ff900
    machine.dispatch(0x0608a376, 0x060ff900)
    for _, address, width, value in machine.stores:
        if not scratch-0x100 <= address < scratch:
            expected[address-BASE:address-BASE+width] = value.to_bytes(width, "big")
    dest = ctypes.create_string_buffer(bytes(dispatch_seed), len(dispatch_seed))
    if not native(dest, len(dispatch_seed), 1, node, fixed_context) or dest.raw != expected:
        raise ValueError("Native bounds transform differs from retail dispatcher")
    # 0608A376 only writes flags. The point destination remains untouched
    # even when node +40 is nonzero.
    face_native = ctypes.CDLL(str(args.native_library.resolve())).nexus_v1_scene_bounds_face_flags
    face_native.argtypes = native.argtypes
    face_native.restype = ctypes.c_int
    dest = ctypes.create_string_buffer(bytes(face_input), len(face_input))
    if not face_native(dest, len(face_input), 1, node, fixed_context) or dest.raw != expected:
        raise ValueError("Native face-only dispatcher differs from retail SH-2")
    untransformed = ctypes.create_string_buffer(bytes(dispatch_seed), len(dispatch_seed))
    if not face_native(untransformed, len(dispatch_seed), 1, node, fixed_context) or \
            untransformed.raw[points-BASE:points-BASE+96] != dispatch_seed[points-BASE:points-BASE+96]:
        raise ValueError("Face-only dispatcher changed the point destination")
    # A nonzero first vertex leaves the second index unread in SH-2.
    unused = bytearray(seed)
    unused[context-BASE+40:context-BASE+44] = source.to_bytes(4, "big")
    unused[indices-BASE:indices-BASE+4] = b"\x00\x00\xff\xff"
    if int.from_bytes(unused[source-BASE+8:source-BASE+12], "big") == 0:
        raise ValueError("Expected a nonzero retail vertex depth")
    dispatch_unused = bytearray(unused)
    dispatch_unused[fixed_context-BASE:fixed_context-BASE+76] = \
        unused[context-BASE:context-BASE+76]
    machine = DispatchMachine(dispatch_unused)
    machine.r[4], machine.r[15], machine.pr = node, scratch, 0x060ff900
    machine.dispatch(0x0608a376, 0x060ff900)
    dest = ctypes.create_string_buffer(bytes(unused), len(unused))
    expected_flag = machine.read(flags, 4)
    if not native(dest, len(unused), 1, node, context) or \
            int.from_bytes(dest.raw[flags-BASE:flags-BASE+4], "big") != expected_flag:
        raise ValueError("Unused second vertex index was incorrectly evaluated")
    # An out-of-range index must leave both destinations unchanged.
    seed[indices-BASE:indices-BASE+2] = b"\xff\xff"
    dest = ctypes.create_string_buffer(bytes(seed), len(seed))
    if native(dest, len(seed), 1, node, context) or dest.raw != seed:
        raise ValueError("Invalid vertex index changed RAM")
    print("PASS: bounds normal and point batches match retail SH-2")


if __name__ == "__main__":
    main()
