#!/usr/bin/env python3
"""Compare type-0x12 procedural records with the retail SH-2 initializer."""
import argparse
import ctypes as C
import hashlib
from pathlib import Path

from verify_nexus_floor_texture_node_sh2 import FloorMachine
from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH, signed

RAM_HASH = "13af92b1433b8755a2a571fe15d5b4a4f3e0aa94262696faf100655a114db9e0"


class Type12Machine(FloorMachine):
    def plain(self, pc):
        op = self.read(pc, 2)
        if op & 0xf0ff == 0x4021:  # SHAR
            n = (op >> 8) & 15
            value = self.r[n]
            self.t = bool(value & 1)
            self.r[n] = (signed(value, 32) >> 1) & 0xffffffff
        elif op & 0xf00f == 0x600b:  # NEG
            self.r[(op >> 8) & 15] = (-self.r[(op >> 4) & 15]) & 0xffffffff
        elif op & 0xf00f == 0x200b:  # OR
            self.r[(op >> 8) & 15] |= self.r[(op >> 4) & 15]
        else:
            super().plain(pc)


class Geometry(C.Structure):
    _fields_ = [("vertices", (C.c_int32 * 3) * 4), ("face", C.c_uint16 * 6)]


class Cache(C.Structure):
    _fields_ = [("flags", C.c_uint16), ("vertex_count", C.c_uint16),
                ("face_count", C.c_uint16), ("auxiliary", C.c_int32 * 3), ("geometry", Geometry)]


def verify_cache(ram, temporary, native, kind):
    machine = Type12Machine(ram)
    for i, byte in enumerate(temporary):
        machine.write(0x060ff000 + i, 1, byte)
    machine.write(0x060fe000, 4, 0)
    machine.write(0x060fe004, 4, 0)
    machine.write(0x060fa002, 2, 0x0100)
    machine.r[4], machine.r[5], machine.r[7] = 0x060fd000, 0x060fc000, 0
    machine.r[6] = 0x060fa000
    machine.r[0] = 1
    machine.r[12], machine.r[13], machine.r[14], machine.r[15] = kind, 0x060fb000, 0x060ff000, 0x060fe000
    machine.run(0x0601aec6, {0x0601b004})
    cache = Cache()
    if not native(C.create_string_buffer(temporary, 24), C.byref(cache)):
        raise ValueError("Native procedural cache rejected")
    if cache.flags != machine.read(0x060fa002, 2):
        raise ValueError("Procedural descriptor flags differ")
    for i in range(12):
        if cache.geometry.vertices[i // 3][i % 3] & 0xffffffff != machine.read(0x060fc000 + i * 4, 4):
            raise ValueError("Procedural vertex differs")
    for i in range(6):
        if cache.geometry.face[i] != machine.read(0x060fd000 + i * 2, 2):
            raise ValueError("Procedural face differs")
    for i in range(3):
        if cache.auxiliary[i] & 0xffffffff != machine.read(0x060fb000 + i * 4, 4):
            raise ValueError("Procedural normal differs")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("native_library", type=Path)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if hashlib.sha256(dm).hexdigest() != DM_HASH or hashlib.sha256(ram).hexdigest() != RAM_HASH:
        raise ValueError("Input identity mismatch")
    start, stop = 0x060160ac, 0x060162b2
    if ram[start-BASE:stop-BASE] != dm[start-CODE:stop-CODE]:
        raise ValueError("Initializer code differs")
    library = C.CDLL(str(args.native_library.resolve()))
    native = library.nexus_v1_structure1f12_initialize
    native.argtypes = [C.c_void_p, C.c_int16, C.c_int16, C.c_void_p]
    native.restype = C.c_int
    live = library.nexus_v1_structure1f12_from_work_ram
    live.argtypes = [C.c_void_p, C.c_size_t, C.c_int, C.c_uint32, C.c_void_p]
    live.restype = C.c_int
    ram_buffer = C.create_string_buffer(ram, len(ram))
    ground = library.nexus_v1_structure1f12_ground_cache
    ground.argtypes = [C.c_void_p, C.POINTER(Cache)]
    ground.restype = C.c_int
    vertical = library.nexus_v1_structure1f12_vertical_cache
    vertical.argtypes = [C.c_void_p, C.POINTER(Cache)]
    vertical.restype = C.c_int
    mesh_fields = library.nexus_v1_structure1f12_mesh_fields
    mesh_fields.argtypes = [C.c_void_p, C.c_uint32, C.c_void_p, C.POINTER(C.c_uint32)]
    mesh_fields.restype = C.c_int
    count = meshes = null_mesh_cases = 0
    slots = int.from_bytes(ram[0x6457c:0x64580], "big") - BASE
    slots = int.from_bytes(ram[slots+0x28:slots+0x2c], "big")
    for i in range(40):
        address = slots + i * 20
        slot = ram[address-BASE:address-BASE+20]
        if slot[0] != 0x12:
            continue
        seed = bytes([0xa5] * 20 + [0, 0, 0xa5, 0xa5])
        if slot[9] & 0x60 == 0x60:
            output = C.create_string_buffer(seed, 24)
            if native(C.create_string_buffer(slot, 20), 0, 0, output) or output.raw != seed:
                raise ValueError("Unsupported mesh kind was accepted")
            for alternate in (False, True):
                machine = Type12Machine(ram)
                machine.write(address + 9, 1, (slot[9] & ~8) | (8 if alternate else 0))
                machine.write(address + (7 if alternate else 6), 1, 255)
                for j, byte in enumerate(seed):
                    machine.write(0x060ff000 + j, 1, byte)
                machine.r[4], machine.r[5], machine.r[15] = address, 0x060ff000, 0x060fe000
                machine.run(start, {0x060162b0})
                result = bytes(machine.read(0x060ff000 + j, 1) for j in range(24))
                offsets = b"".join(signed(slot[j], 8).to_bytes(2, "big", signed=True)
                                   for j in (4, 5))
                if (result[:6] != offsets + b"\0\3" or
                        result[10:12] != bytes((slot[8], 0)) or
                        result[16:20] != bytes(4) or result[22:24] != b"\xff\xff"):
                    raise ValueError("Special mesh selector does not produce a null pointer")
                null_mesh_cases += 1
            selector = slot[7] if slot[9] & 8 else slot[6]
            if selector != 255:
                index = C.c_uint32()
                if not mesh_fields(C.create_string_buffer(slot, 20), 0x100, output, C.byref(index)):
                    raise ValueError("Mesh fields rejected")
                machine = Type12Machine(ram)
                for j, byte in enumerate(seed):
                    machine.write(0x060ff000 + j, 1, byte)
                machine.r[4], machine.r[5], machine.r[15] = address, 0x060ff000, 0x060fe000
                machine.run(start, {0x060162b0})
                expected = bytes(machine.read(0x060ff000 + j, 1) for j in range(24))
                table = machine.read(machine.read(0x06016328, 4), 4)
                if (index.value != selector or output.raw[:6] != expected[:6] or
                        output.raw[10:12] != expected[10:12] or
                        int.from_bytes(expected[16:20], "big") != machine.read(table + selector * 4, 4)):
                    raise ValueError("Mesh fields differ from retail SH-2")
                meshes += 1
            continue
        for variant in (None, 0x88, 0xa8, 0xc8):
            machine = Type12Machine(ram)
            if variant is not None:
                # Exercise the alternate selector and signed offset branches.
                for offset, value in ((4, 0x80), (5, 0x7f), (7, 0x7f), (9, variant),
                                      (10, 0x14), (11, 0x50)):
                    machine.write(address + offset, 1, value)
                machine.write(0x06049b0a, 2, 0xffe0)
                machine.write(machine.read(0x06064630, 4), 2, 0x7fff)
            resource = signed(machine.read(0x06049b0a, 2), 16)
            texture = signed(machine.read(machine.read(0x06064630, 4), 2), 16)
            source = bytes(machine.read(address + j, 1) for j in range(20))
            for j, byte in enumerate(seed):
                machine.write(0x060ff000 + j, 1, byte)
            machine.r[4], machine.r[5], machine.r[15] = address, 0x060ff000, 0x060fe000
            machine.run(start, {0x060162b0})
            expected = bytes(machine.read(0x060ff000 + j, 1) for j in range(24))
            output = C.create_string_buffer(seed, 24)
            if not native(C.create_string_buffer(source, 20), resource, texture, output) or output.raw != expected:
                raise ValueError(f"Initializer differs for slot {i}: {output.raw.hex()} != {expected.hex()}")
            if variant is None:
                live_output = C.create_string_buffer(seed, 24)
                if not live(ram_buffer, len(ram), 1, address, live_output) or live_output.raw != expected:
                    raise ValueError("Live slot binding differs from retail initializer")
            if expected[4:6] == b"\0\0":
                verify_cache(ram, output.raw, ground, 0)
            # Controlled kind-one geometry uses the authenticated slot dimensions.
            vertical_input = bytearray(output.raw)
            vertical_input[4:6] = b"\0\1"
            verify_cache(ram, bytes(vertical_input), vertical, 1)
            count += 1
    if not count:
        raise ValueError("No procedural type-0x12 slots found")
    print(f"Verified {count} procedural cases, {meshes} mesh slots and "
          f"{null_mesh_cases} null mesh selector cases")


if __name__ == "__main__":
    main()
