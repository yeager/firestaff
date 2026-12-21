#!/usr/bin/env python3
"""Compare local bounds preparation with retail SH-2 instructions."""
import argparse
import ctypes
import hashlib
from pathlib import Path

from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH, RAM_HASH
from verify_nexus_title_render_context_sh2 import ContextMachine


class BoundsMachine(ContextMachine):
    def plain(self, pc):
        op = self.read(pc, 2)
        n = (op >> 8) & 15
        if op & 0xf0ff == 0x4021:  # SHAR
            value = self.r[n]
            self.t = bool(value & 1)
            self.r[n] = (value >> 1) | (value & 0x80000000)
        else:
            super().plain(pc)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("native_library", type=Path)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    start, stop = 0x06089eac, 0x06089fe4
    if (hashlib.sha256(dm).hexdigest() != DM_HASH or
            hashlib.sha256(ram).hexdigest() != RAM_HASH or
            ram[start-BASE:stop-BASE] != dm[start-CODE:stop-CODE]):
        raise ValueError("Retail source identity differs")
    native = ctypes.CDLL(str(args.native_library.resolve())).nexus_v1_scene_bounds_prepare
    native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int] + [ctypes.c_uint32]*4
    native.restype = ctypes.c_int
    # Relocate the output pointers into unused test workspace. Node bytes
    # come from the authentic snapshot and are left unchanged.
    seed = bytearray(ram)
    context = 0x060ff000
    for offset, value in ((4, 0x060615a0), (8, 0x0605cef0),
                          (12, 0x0605b944), (16, 0x060615a0),
                          (20, 0x060ff100), (24, 0x060ff200),
                          (28, 0x060ff300), (32, 0x060ff400),
                          (36, 0x060ff500)):
        seed[context-BASE+offset:context-BASE+offset+4] = value.to_bytes(4, "big")
    for node, optional_base in ((0x060615a0, None), (0x0605cef0, None),
                                (0x0605b944, None), (0x060615a0, 0)):
        case = bytearray(seed)
        if optional_base is not None:
            case[context-BASE+16:context-BASE+20] = optional_base.to_bytes(4, "big")
        machine = BoundsMachine(case)
        machine.r[4:8] = [node, 0x060615a0, 0x0605cef0, context]
        machine.r[15] = 0x060ff800
        machine.run(start, {stop})
        expected = bytearray(case)
        for pc, addr, width, value in machine.stores:
            if not 0x060ff700 <= addr < 0x060ff800:
                expected[addr-BASE:addr-BASE+width] = value.to_bytes(width, "big")
        dest = ctypes.create_string_buffer(bytes(case), len(case))
        if not native(dest, len(case), 1, node, context, 0x060615a0, 0x0605cef0):
            raise ValueError("Native bounds preparation rejected retail inputs")
        if dest.raw != expected:
            differences = [(hex(i), dest.raw[i:i+4].hex(), expected[i:i+4].hex())
                           for i in range(0xff100, 0xff600, 4)
                           if dest.raw[i:i+4] != expected[i:i+4]]
            raise ValueError(f"Native bounds preparation differs at {differences}")
    for node, ctx, verified in ((0x060615a1, context, 1),
                                (0x060615a0, 0x060ffff0, 1),
                                (0x060615a0, context, 0)):
        dest = ctypes.create_string_buffer(bytes(seed), len(seed))
        if native(dest, len(seed), verified, node, ctx, 0, 0) or dest.raw != seed:
            raise ValueError("Invalid bounds input changed RAM")
    print("PASS: local bounds preparation matches retail SH-2 on snapshot nodes and null base")


if __name__ == "__main__":
    main()
