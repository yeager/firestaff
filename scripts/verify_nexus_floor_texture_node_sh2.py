#!/usr/bin/env python3
"""Compare live Nexus floor texture records with the retail SH-2 initializer."""
import argparse
import ctypes as C
import hashlib
from pathlib import Path

from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH, signed
from verify_nexus_title_render_context_sh2 import ContextMachine

RAM_HASH = "e395e3eae867b650afd0021563794abbf914902a056bcac1f45c64fc1d78086f"
MASK = 0xffffffff


class FloorMachine(ContextMachine):
    def plain(self, pc):
        op = self.read(pc, 2)
        n, m, d = (op >> 8) & 15, (op >> 4) & 15, op & 15
        r = self.r
        if op & 0xf00f == 0x6000:
            r[n] = signed(self.read(r[m], 1), 8) & MASK
        elif op & 0xf00f == 0x600c:
            r[n] = r[m] & 255
        elif op & 0xff00 == 0x8400:
            r[0] = signed(self.read(r[m] + d, 1), 8) & MASK
        elif op & 0xff00 == 0x8000:
            self.write(r[m] + d, 1, r[0])
        elif op & 0xf00f == 0x2000:
            self.write(r[n], 1, r[m])
        elif op & 0xf0ff == 0x4018:
            r[n] = (r[n] << 8) & MASK
        elif op & 0xff00 == 0xc900:
            r[0] &= op & 255
        elif op & 0xff00 == 0xc800:
            self.t = not (r[0] & (op & 255))
        elif op & 0xff00 == 0x8800:
            self.t = r[0] == (signed(op & 255, 8) & MASK)
        elif op & 0xf00f == 0x3000:
            self.t = r[n] == r[m]
        elif op & 0xf00f == 0x600f:
            r[n] = signed(r[m] & 65535, 16) & MASK
        elif op & 0xf00f == 0x000d:
            r[n] = signed(self.read((r[0] + r[m]) & MASK, 2), 16) & MASK
        else:
            super().plain(pc)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("native_library", type=Path)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if (hashlib.sha256(dm).hexdigest() != DM_HASH or
            hashlib.sha256(ram).hexdigest() != RAM_HASH or len(ram) != 0x100000):
        raise ValueError("Input identity mismatch")
    start, end = 0x060160ac, 0x060162b2
    if ram[start-BASE:end-BASE] != dm[start-CODE:end-CODE]:
        raise ValueError("Initializer code differs")
    for begin, stop in ((0x060139f8, 0x06013a18), (0x06013ac0, 0x06013afa)):
        if ram[begin-BASE:stop-BASE] != dm[begin-CODE:stop-CODE]:
            raise ValueError("Position code differs")
    native = C.CDLL(str(args.native_library.resolve())).nexus_v1_floor_texture_node_initialize
    native.argtypes = [C.c_void_p, C.c_int16, C.c_int16, C.c_void_p]
    native.restype = C.c_int
    position = C.CDLL(str(args.native_library.resolve())).nexus_v1_floor_texture_node_position_xz
    position.argtypes = [C.c_void_p, C.c_uint, C.c_uint, C.POINTER(C.c_int32)]
    position.restype = C.c_int
    for slot_index in (23, 24):
        for variant in (False, True):
            machine = FloorMachine(ram)
            slot = 0x06064dd4 + slot_index * 20
            if variant:
                # Change the captured inputs to exercise signed offsets and wrapping.
                for offset, value in ((2, 63), (3, 0), (4, 0x80), (5, 0x7f), (6, 21), (7, 0xe2),
                                      (8, 24), (9, 40)):
                    machine.write(slot + offset, 1, value)
                machine.write(0x06049b0a, 2, 0xfff0)
                pointer = machine.read(0x06064630, 4)
                machine.write(pointer, 2, 0x7fff)
            resource = signed(machine.read(0x06049b0a, 2), 16)
            texture = signed(machine.read(machine.read(0x06064630, 4), 2), 16)
            slot_bytes = bytes(machine.read(slot + i, 1) for i in range(20))
            seed = bytes([0xa5] * 20 + [0, 0, 0xa5, 0xa5])
            for i, byte in enumerate(seed):
                machine.write(0x060ff000 + i, 1, byte)
            machine.r[4], machine.r[5], machine.r[15] = slot, 0x060ff000, 0x060fe000
            machine.run(start, {0x060162b0})
            expected = bytes(machine.read(0x060ff000 + i, 1) for i in range(24))
            dest = C.create_string_buffer(seed, 24)
            source = C.create_string_buffer(slot_bytes, 20)
            if not native(source, resource, texture, dest) or dest.raw != expected:
                raise ValueError(f"Native initializer differs for slot {slot_index}")
            stack, target = 0x060fe000, 0x060fd000
            gx, gz = slot_bytes[2], slot_bytes[3]
            machine.write(stack + 32, 4, int.from_bytes(expected[:4], "big"))
            machine.write(stack + 8, 4, gx)
            machine.write(stack + 12, 4, gz)
            machine.r[15], machine.r[14], machine.r[10] = stack, target, 0
            machine.run(0x060139f8, {0x06013a18})
            machine.run(0x06013ac0, {0x06013afa})
            expected_xz = [machine.read(target + offset, 4) for offset in (12, 20)]
            xz = (C.c_int32 * 2)()
            if not position(dest, gx, gz, xz) or [v & MASK for v in xz] != expected_xz:
                raise ValueError("Native horizontal position differs from SH-2")
            before_xz = bytes(xz)
            if position(dest, 64, gz, xz) or bytes(xz) != before_xz:
                raise ValueError("Invalid grid cell was not rejected atomically")
            dest[20] = b"\x01"
            before = dest.raw
            if native(source, resource, texture, dest) or dest.raw != before:
                raise ValueError("Occupied destination was not rejected atomically")
    print("PASS: live floor texture initialization matches retail SH-2")


if __name__ == "__main__":
    main()
