#!/usr/bin/env python3
"""Verify the Nexus traversal matrix publication against retail SH-2."""
import argparse
import ctypes
import hashlib
import random
import struct
from pathlib import Path

from verify_nexus_scene_transform_point_sh2 import PointMachine
from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH

RAM_HASH = "68a7162dc7befd35f67d9f9d7e8e929dadcd961a7e9c52fa4a9e618bbdeca702"


class MatrixMachine(PointMachine):
    def __init__(self, ram):
        super().__init__(ram)
        self.mac = 0

    def plain(self, pc):
        op = self.read(pc, 2)
        n = (op >> 8) & 15
        if op in (0x4f02, 0x4f12):  # STS.L MACH/MACL,@-R15
            self.r[15] -= 4
            self.write(self.r[15], 4, self.mac >> 32 if op == 0x4f02 else self.mac)
        elif op in (0x4f06, 0x4f16):  # LDS.L @R15+,MACH/MACL
            value = self.read(self.r[15], 4)
            self.r[15] += 4
            self.mac = ((value << 32) | (self.mac & 0xffffffff)) if op == 0x4f06 else \
                ((self.mac & 0xffffffff00000000) | value)
        elif op & 0xff00 == 0xca00:
            self.r[0] ^= op & 255
        elif op & 0xf0ff == 0x4028:  # SHLL16
            self.r[n] = (self.r[n] << 16) & 0xffffffff
        elif op & 0xf0ff == 0x4015:  # CMP/PL
            self.t = 0 < self.r[n] < 0x80000000
        else:
            super().plain(pc)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("native_library", type=Path)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if hashlib.sha256(dm).hexdigest() != DM_HASH or hashlib.sha256(ram).hexdigest() != RAM_HASH:
        raise ValueError("Input identity mismatch")
    for start, end in ((0x06088c72, 0x06088dac), (0x0608d608, 0x0608d61a),
                       (0x06089cc8, 0x06089cda)):
        if ram[start-BASE:end-BASE] != dm[start-CODE:end-CODE]:
            raise ValueError("Retail instructions differ")
    library = ctypes.CDLL(str(args.native_library.resolve()))
    native = library.nexus_v1_scene_node_publish_bounds
    native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int,
                       ctypes.c_uint32, ctypes.POINTER(ctypes.c_int32)]
    node = int.from_bytes(ram[0x97110:0x97114], "big")
    current = int.from_bytes(ram[0x97050:0x97054], "big")
    for slot in (0, 1):
        for world in (current, 0x06097174, 0x060971a4):
            seed = bytearray(ram)
            struct.pack_into(">I", seed, 0x971d4, slot)
            machine = MatrixMachine(seed)
            machine.r[15] = 0x060ff800
            view_dest = 0x06097114 + slot * 48
            world_dest = 0x06097174 + slot * 48
            machine.r[4:7] = [0x060969d4, world, view_dest]
            machine.run(0x06088c72, {0x06088da8})
            machine.plain(0x06088daa)  # RTS delay slot stores the final word.
            machine.r[4:7] = [world_dest, world, 12]
            machine.run(0x0608d608, {0x0608d616})
            machine.r[13] = node
            machine.run(0x06089cc8, {0x06089cda})
            expected = bytearray(seed)
            for address, length in ((view_dest, 48), (world_dest, 48), (0x06097110, 4),
                                    (0x060971d4, 4), (0x060971d8, 4)):
                offset = address - BASE
                expected[offset:offset+length] = bytes(machine.read(address+i, 1)
                                                      for i in range(length))
            source = struct.unpack_from(">12i", seed, world - BASE)
            dest = ctypes.create_string_buffer(bytes(seed), len(seed))
            if not native(dest, len(seed), 1, node, (ctypes.c_int32 * 12)(*source)) or dest.raw != expected:
                raise ValueError(f"Native publication differs for slot {slot}, world {world:08x}")
    compose = library.nexus_v1_fixed_compose_sh2
    pointer = ctypes.POINTER(ctypes.c_int32)
    compose.argtypes = [pointer, pointer, pointer]
    rng = random.Random(0x06088c72)
    edges = (0, 1, -1, 0x7fffffff, -0x80000000, 0x10000, -0x10000)
    for case in range(32):
        # Controlled operands exercise MAC overflow in the real instructions.
        operands = [[rng.choice(edges) if case < 16 else rng.randint(-0x80000000, 0x7fffffff)
                     for _ in range(12)] for _ in range(2)]
        machine = MatrixMachine(ram)
        machine.r[15] = 0x060ff800
        left, right, output = 0x060ff000, 0x060ff100, 0x060ff200
        for address, values in zip((left, right), operands):
            for i, value in enumerate(values):
                machine.write(address + 4*i, 4, value & 0xffffffff)
        machine.r[4:7] = [left, right, output]
        machine.run(0x06088c72, {0x06088da8})
        machine.plain(0x06088daa)
        a, b = ((ctypes.c_int32 * 12)(*values) for values in operands)
        if not compose(a, b, a):
            raise ValueError("SH-2 composition rejected valid operands")
        expected = [machine.read(output + 4*i, 4) for i in range(12)]
        if [value & 0xffffffff for value in a] != expected:
            raise ValueError(f"Wrapped composition differs from SH-2 for case {case}")
    print("PASS: matrix composition, stack publication and traversal globals match retail SH-2")


if __name__ == "__main__":
    main()
