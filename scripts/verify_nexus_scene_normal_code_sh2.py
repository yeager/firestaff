#!/usr/bin/env python3
"""Verify the native normal-code entry against retail SH-2 instructions."""
import argparse
import ctypes
import hashlib
from pathlib import Path

from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH, RAM_HASH
from verify_nexus_scene_transform_point_sh2 import PointMachine


class NormalMachine(PointMachine):
    def plain(self, pc):
        op = self.read(pc, 2)
        n, m = (op >> 8) & 15, (op >> 4) & 15
        r = self.r
        if op & 0xf00f == 0x200e:  # MULU.W
            self.mac = (r[n] & 65535) * (r[m] & 65535)
        elif op & 0xf00f == 0x300d:  # DMULS.L
            def signed(v):
                return v if v < 0x80000000 else v - 0x100000000
            self.mac = (signed(r[n]) * signed(r[m])) & 0xffffffffffffffff
        elif op & 0xf00f == 0x3006:  # CMP/HI
            self.t = r[n] > r[m]
        elif op & 0xf00f == 0x600b:  # NEG
            r[n] = -r[m] & 0xffffffff
        elif op & 0xf0ff == 0x4015:  # CMP/PL
            self.t = 0 < r[n] < 0x80000000
        elif op & 0xf00f == 0x200b:  # OR
            r[n] |= r[m]
        elif op & 0xf0ff == 0x4029:  # SHLR16
            r[n] >>= 16
        elif op & 0xff00 == 0x8800:  # CMP/EQ #imm,R0
            imm = op & 255
            self.t = r[0] == (imm if imm < 128 else imm | 0xffffff00)
        elif op & 0xf00f == 0x3008:  # SUB
            r[n] = (r[n] - r[m]) & 0xffffffff
        else:
            super().plain(pc)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("native_library", type=Path)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    start, stop = 0x0608eef0, 0x0608ef94
    if (hashlib.sha256(dm).hexdigest() != DM_HASH or
            hashlib.sha256(ram).hexdigest() != RAM_HASH or
            ram[start-BASE:stop-BASE] != dm[start-CODE:stop-CODE]):
        raise ValueError("Retail source identity differs")
    native = ctypes.CDLL(str(args.native_library.resolve())).nexus_v1_scene_normal_code
    pointer = ctypes.POINTER(ctypes.c_int32)
    native.argtypes = [pointer]*5 + [ctypes.POINTER(ctypes.c_uint32)]
    native.restype = ctypes.c_int

    def words(address, count):
        return (ctypes.c_int32 * count)(*(ctypes.c_int32(int.from_bytes(
            ram[address-BASE+i*4:address-BASE+i*4+4], "big")).value for i in range(count)))

    # Select index pairs and vertices from the authenticated RAM snapshot.
    # Scratch addresses only relocate the input indices and output word.
    vertices = 0x060615a0
    pairs = []
    for offset in range(0x60000, 0x70000, 2):
        first = int.from_bytes(ram[offset:offset+2], "big")
        second = int.from_bytes(ram[offset+2:offset+4], "big")
        if first < 8 and second < 8 and (first, second) not in pairs:
            pairs.append((first, second))
            if len(pairs) == 12:
                break
    if len(pairs) != 12:
        raise ValueError("Insufficient retail index pairs")
    identity = b"".join(v.to_bytes(4, "big") for v in
                        (65536, 0, 0, 0, 0, 65536, 0, 0, 0, 0, 65536, 0))
    matrix_offset = ram.find(identity)
    if matrix_offset < 0:
        raise ValueError("Retail identity matrix missing")
    codes = set()
    cases = list(
            (matrix, vertices, position, direction, pair)
            for matrix in (BASE + matrix_offset, 0x06096a18)
            for vertices, position, direction in ((0x06097070, 0x06097070, 0x06097070),
                                                   (0x060615a0, 0x0609707c, 0x06096a00),
                                                   (0x06096a00, 0x06097070, 0x06096a18))
            for pair in pairs)
    # This snapshot record has Z=1 followed by a non-marker vertex.
    cases.append((BASE + matrix_offset, 0x0606ee40, 0x06097070, 0x06097070, (0, 1)))
    for matrix, vertices, position, direction, (first, second) in cases:
        machine = NormalMachine(ram)
        indices, out, scratch = 0x060ff000, 0x060ff100, 0x060ff200
        machine.write(indices, 2, first)
        machine.write(indices+2, 2, second)
        for reg, value in {3: 16, 4: matrix, 5: indices, 6: position, 7: out,
                           8: direction, 9: 1, 11: scratch, 12: 0xffff0000,
                           13: vertices, 14: 32}.items():
            machine.r[reg] = value
        machine.run(start, {stop})
        result = ctypes.c_uint32()
        if not native(words(matrix, 12), words(position, 3), words(direction, 3),
                      words(vertices+12*first, 3), words(vertices+12*second, 3),
                      ctypes.byref(result)) or result.value != machine.read(out, 4):
            raise ValueError(f"Native normal code differs for matrix {matrix:x}, indices "
                             f"{first}, {second}: {result.value:08x} versus {machine.read(out, 4):08x}")
        codes.add(result.value)
    if len(codes) < 4:
        raise ValueError("Snapshot pairs did not exercise distinct normal codes")
    print(f"PASS: {len(cases)} snapshot index pairs match retail SH-2 ({len(codes)} distinct codes)")


if __name__ == "__main__":
    main()
