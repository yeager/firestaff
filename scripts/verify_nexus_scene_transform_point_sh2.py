#!/usr/bin/env python3
"""Compare the native point transform with the retail SH-2 bounds transform."""
import argparse
import ctypes
import hashlib
from pathlib import Path

from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH, RAM_HASH
from verify_nexus_title_render_context_sh2 import ContextMachine


class PointMachine(ContextMachine):
    def plain(self, pc):
        op = self.read(pc, 2)
        n, m = (op >> 8) & 15, (op >> 4) & 15
        r = self.r
        if op == 0x0028:  # CLRMAC
            self.mac = 0
        elif op & 0xf00f == 0x000f:  # MAC.L @Rm+,@Rn+
            def signed(v):
                return v if v < 0x80000000 else v - 0x100000000
            self.mac = (self.mac + signed(self.read(r[m], 4)) *
                        signed(self.read(r[n], 4))) & 0xffffffffffffffff
            r[m] += 4
            r[n] += 4
        elif op & 0xf0ff == 0x000a:  # STS MACH,Rn
            r[n] = self.mac >> 32
        elif op & 0xf0ff == 0x001a:  # STS MACL,Rn
            r[n] = self.mac & 0xffffffff
        elif op & 0xf00f == 0x200d:  # XTRCT Rm,Rn
            r[n] = ((r[n] >> 16) | (r[m] << 16)) & 0xffffffff
        elif op & 0xf0ff == 0x4010:  # DT Rn
            r[n] = (r[n] - 1) & 0xffffffff
            self.t = r[n] == 0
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
        raise ValueError("Retail source identity differs")
    start, stop = 0x0608ee7c, 0x0608eec8
    if ram[start-BASE:stop-BASE] != dm[start-CODE:stop-CODE]:
        raise ValueError("Transform instructions differ")
    transform = ctypes.CDLL(str(args.native_library.resolve())).nexus_v1_scene_transform_point
    pointer = ctypes.POINTER(ctypes.c_int32)
    transform.argtypes = [pointer, pointer, pointer]
    transform.restype = ctypes.c_int
    batch = ctypes.CDLL(str(args.native_library.resolve())).nexus_v1_scene_transform_points
    batch.argtypes = [pointer, pointer, ctypes.c_size_t, pointer]
    batch.restype = ctypes.c_int
    for matrix, point in ((0x060968cc, 0x06096924), (0x060968f8, 0x06096954),
                          (0x06096924, 0x06096954)):
        machine = PointMachine(ram)
        machine.r[4], machine.r[5], machine.r[6], machine.r[7] = matrix, point, 1, 0x060ff000
        machine.run(start, {stop})
        def words(address, count):
            return (ctypes.c_int32 * count)(*(ctypes.c_int32(
                int.from_bytes(ram[address-BASE+i*4:address-BASE+i*4+4], "big")).value
                for i in range(count)))
        m, p = words(matrix, 12), words(point, 3)
        if not transform(m, p, p):
            raise ValueError("Native transform rejected a retail point")
        expected = [machine.read(0x060ff000+i*4, 4) for i in range(3)]
        if [v & 0xffffffff for v in p] != expected:
            raise ValueError("Native point transform differs from SH-2")
    # Read consecutive records from the same captured work RAM.
    machine = PointMachine(ram)
    machine.r[4], machine.r[5], machine.r[6], machine.r[7] = (
        0x060968cc, 0x06096924, 3, 0x060ff000)
    machine.run(start, {stop})
    matrix = words(0x060968cc, 12)
    points = words(0x06096924, 9)
    if not batch(matrix, points, 3, points):
        raise ValueError("Native in-place batch was rejected")
    expected = [machine.read(0x060ff000+i*4, 4) for i in range(9)]
    if [v & 0xffffffff for v in points] != expected:
        raise ValueError("Native point batch differs from SH-2")
    print("PASS: native point transforms match retail SH-2, including in-place output")


if __name__ == "__main__":
    main()
