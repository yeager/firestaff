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
    for begin, stop in ((0x0601391c, 0x0601393c), (0x060139f8, 0x06013a18),
                        (0x06013a32, 0x06013a40), (0x06013ac0, 0x06013afa)):
        if ram[begin-BASE:stop-BASE] != dm[begin-CODE:stop-CODE]:
            raise ValueError("Position code differs")
    native = C.CDLL(str(args.native_library.resolve())).nexus_v1_floor_texture_node_initialize
    native.argtypes = [C.c_void_p, C.c_int16, C.c_int16, C.c_void_p]
    native.restype = C.c_int
    position = C.CDLL(str(args.native_library.resolve())).nexus_v1_floor_texture_node_position_xz
    position.argtypes = [C.c_void_p, C.c_uint, C.c_uint, C.POINTER(C.c_int32)]
    position.restype = C.c_int
    library = C.CDLL(str(args.native_library.resolve()))
    flat = library.nexus_v1_floor_texture_node_position_flat
    flat.argtypes = [C.c_void_p, C.c_uint, C.c_uint, C.c_void_p, C.c_void_p,
                     C.POINTER(C.c_int32)]
    flat.restype = C.c_int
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
            dest[20] = b"\x00"
            # The builder's flat branch takes Y from the selected terrain bound.
            # Exercise both captured bytes and signed boundary values.
            for height in (None, 0x80000000, 0x7fffffff, 0xffffc000):
                cell_addr, bound_addr, temporary = 0x060fd100, 0x060fd200, 0x060fd300
                cell = bytes(machine.read(0x060cbff8 + j, 1) for j in range(8))
                cell = cell[:1] + bytes([cell[1] & ~0x20]) + cell[2:]
                bound = bytearray(machine.read(0x0606d918 + j, 1) for j in range(48))
                if height is not None:
                    bound[4:8] = height.to_bytes(4, "big")
                for address, data in ((cell_addr, cell), (bound_addr, bound)):
                    for j, byte in enumerate(data):
                        machine.write(address + j, 1, byte)
                machine.r[8], machine.r[11], machine.r[12] = cell_addr, bound_addr, temporary
                machine.run(0x06013a32, {0x06013ac0})
                expected_y = machine.read(temporary + 4, 4)
                xyz = (C.c_int32 * 3)()
                if (not flat(dest, gx, gz, C.create_string_buffer(cell),
                             C.create_string_buffer(bytes(bound)), xyz) or
                        [v & MASK for v in xyz] != [expected_xz[0], expected_y, expected_xz[1]]):
                    raise ValueError("Flat position differs from retail SH-2")
                before_xyz = bytes(xyz)
                slope = bytearray(cell)
                slope[1] |= 0x20
                if flat(dest, gx, gz, C.create_string_buffer(bytes(slope)),
                        C.create_string_buffer(bytes(bound)), xyz) or bytes(xyz) != before_xyz:
                    raise ValueError("Sloped cell was not rejected atomically")
    verify_bounds(ram, library)
    print("PASS: live floor texture initialization and flat position match retail SH-2")


def verify_bounds(ram, library):
    resolve = library.nexus_v1_floor_texture_bound_from_work_ram
    resolve.argtypes = [C.c_void_p, C.c_size_t, C.c_int, C.c_uint32, C.c_uint, C.c_void_p]
    resolve.restype = C.c_int
    parent, directory, table, cell, stack = (
        0x060f9000, 0x060f9100, 0x060f8000, 0x060fa000, 0x060fe000)
    for index in (0, 1, 7, 23):
        machine = FloorMachine(ram)
        seed = bytearray(ram)
        for address, width, value in ((parent + 24, 4, directory), (directory + 8, 4, table),
                                      (stack + 20, 4, parent), (stack + 24, 4, index),
                                      (cell + 1, 1, 0)):
            machine.write(address, width, value)
            seed[address-BASE:address-BASE+width] = value.to_bytes(width, "big")
        machine.r[15], machine.r[8] = stack, cell
        machine.run(0x0601391c, {0x06013960})
        if machine.r[11] != table + index * 48:
            raise ValueError("Unexpected SH-2 terrain bound address")
        expected = bytes(machine.read(machine.r[11] + j, 1) for j in range(48))
        memory = C.create_string_buffer(bytes(seed), len(seed))
        output = C.create_string_buffer(48)
        if not resolve(memory, len(seed), 1, parent, index, output) or output.raw != expected:
            raise ValueError("Native terrain bound differs from retail SH-2")
        before = output.raw
        for verified, address, invalid_index in ((0, parent, index), (1, parent + 1, index),
                                                  (1, parent, 4096), (1, 0, index)):
            if resolve(memory, len(seed), verified, address, invalid_index, output) or output.raw != before:
                raise ValueError("Invalid terrain bound was not rejected atomically")
        memory[directory-BASE+8:directory-BASE+12] = b"\xff" * 4
        if resolve(memory, len(seed), 1, parent, index, output) or output.raw != before:
            raise ValueError("Invalid terrain table was not rejected atomically")


if __name__ == "__main__":
    main()
