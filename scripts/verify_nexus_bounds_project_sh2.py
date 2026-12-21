#!/usr/bin/env python3
"""Replay the complete 0608A308 bounds path with retail scene inputs."""
import argparse
import ctypes
import hashlib
from pathlib import Path

from verify_nexus_scene_bounds_transform_sh2 import DispatchMachine
from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH

RAM_HASH = "c3278e328ec0278b73aaa48819ef74194ea29f32a0b8705b9aec192ccca28ab3"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("library", type=Path)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if hashlib.sha256(dm).hexdigest() != DM_HASH or hashlib.sha256(ram).hexdigest() != RAM_HASH:
        raise ValueError("Input identity mismatch")
    for start, end in ((0x608a308, 0x608a376), (0x608ed00, 0x608eec8),
                       (0x608efb8, 0x608f040)):
        if ram[start-BASE:end-BASE] != dm[start-CODE:end-CODE]:
            raise ValueError("Retail instructions differ")
    def read(address, size=4):
        offset = address-BASE
        if not 0 <= offset <= len(ram)-size:
            raise ValueError("Unmapped retail input")
        return int.from_bytes(ram[offset:offset+size], "big")
    mesh = read(0x6067634+24)
    source, normal = read(mesh+8), read(mesh+20)
    if read(mesh+6, 2) != 121:
        raise ValueError("Unexpected retail mesh")
    node, params, camera, screen = 0x60ff000, 0x60ff100, 0x60ff200, 0x60ff300
    shades, points, stack, ret = 0x60ff400, 0x60ff500, 0x60ff800, 0x60ff900
    context, matrix = 0x6096880, 0x6096a18
    native = ctypes.CDLL(str(args.library.resolve())).nexus_v1_scene_bounds_project
    native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int,
                       ctypes.c_uint32, ctypes.c_uint32]
    native.restype = ctypes.c_int
    for use_normals, use_points in ((True, True), (True, False), (False, True), (False, False)):
        seed = bytearray(ram)
        def store(address, value):
            seed[address-BASE:address-BASE+4] = (value & 0xffffffff).to_bytes(4, "big")
        for address, value in ((node, 3), (node+12, source), (node+20, normal if use_normals else 0),
                (node+24, camera), (node+28, screen), (node+36, shades),
                (node+40, points if use_points else 0), (context+20, params+16),
                (context+24, params+8), (context+28, params), (context+64, matrix),
                (context+68, matrix), (context+72, matrix),
                (params, 0x7fffffff), (params+4, 0), (params+8, 0xffff0000),
                (params+12, 0xffff0000), (params+16, 0x100), (params+20, 0x100)):
            store(address, value)
        # Force the depth-reject path to avoid emulating Saturn's hardware
        # divider. The source vertices, normals and matrix remain retail data.
        machine = DispatchMachine(seed)
        machine.r[4], machine.r[15], machine.pr = node, stack, ret
        machine.dispatch(0x608a308, ret)
        expected = bytearray(seed)
        for _, address, width, value in machine.stores:
            if not stack-256 <= address < stack:
                expected[address-BASE:address-BASE+width] = value.to_bytes(width, "big")
        dest = ctypes.create_string_buffer(bytes(seed), len(seed))
        if not native(dest, len(seed), 1, node, context) or dest.raw != expected:
            raise ValueError(f"Native bounds path differs, normals={use_normals}, points={use_points}")
    print("PASS: four retail bounds projection paths match SH-2 with clipped vertices")


if __name__ == "__main__":
    main()
