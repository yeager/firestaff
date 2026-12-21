#!/usr/bin/env python3
"""Verify floor texture node assembly and scene-transform composition."""
import argparse
import ctypes as C
import hashlib
import random
from pathlib import Path

from verify_nexus_floor_slope_position_sh2 import BuilderMachine
from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH


class Position(C.Structure):
    _fields_ = [("xyz", C.c_int32 * 3), ("rotation", C.c_uint16), ("offset", C.c_uint8)]


class Rotation(C.Structure):
    _fields_ = [("angle", C.c_uint16), ("operation", C.c_uint8)]


class Node(C.Structure):
    _fields_ = [("kind", C.c_uint16), ("translation", C.c_int32 * 3),
                ("mesh", C.c_uint32), ("sibling", C.c_uint32), ("child", C.c_uint32),
                ("count", C.c_size_t), ("rotations", Rotation * 3)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("library", type=Path)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    for start, stop in ((0x060169d4, 0x060169de), (0x06013b2e, 0x06013b34)):
        if (hashlib.sha256(dm).hexdigest() != DM_HASH or len(ram) != 0x100000 or
                ram[start-BASE:stop-BASE] != dm[start-CODE:stop-CODE]):
            raise ValueError("Invalid retail code or memory identity")
    lib = C.CDLL(str(args.library.resolve()))
    encode = lib.nexus_v1_floor_texture_scene_node_fields
    encode.argtypes = [C.c_void_p, C.POINTER(Position), C.c_void_p]
    decode = lib.nexus_v1_scene_node_decode
    decode.argtypes = [C.c_void_p, C.c_size_t, C.POINTER(Node)]
    transform = lib.nexus_v1_scene_node_transform
    transform.argtypes = [C.POINTER(Node), C.c_void_p, C.c_size_t,
                          C.POINTER(C.c_int32), C.POINTER(C.c_int32)]
    floor = lib.nexus_v1_floor_texture_transform
    floor.argtypes = [C.c_void_p, C.POINTER(Position), C.c_void_p, C.c_size_t,
                      C.POINTER(C.c_int32), C.POINTER(C.c_int32)]
    procedural_fields = lib.nexus_v1_structure1f12_scene_node_fields
    procedural_fields.argtypes = encode.argtypes
    procedural = lib.nexus_v1_structure1f12_transform
    procedural.argtypes = floor.argtypes
    rng = random.Random(16974)
    dm_buffer = C.create_string_buffer(dm)
    parent = (C.c_int32 * 12)(65536,0,0,1234, 0,65536,0,-4321, 0,0,65536,777)
    for case in range(96):
        machine = BuilderMachine(ram)
        address = 0x060fd000
        machine.r[14], machine.r[0] = address, 0
        machine.build(0x060169d4, 0x060169de)
        if machine.read(address+2, 2) or machine.read(address+10, 2):
            raise ValueError("Unexpected retail node header")
        temp = bytearray(24)
        temp[5], temp[10], temp[11] = 2, rng.randrange(256), rng.randrange(256)
        position = Position((C.c_int32 * 3)(*(rng.randrange(-1000000, 1000001) for _ in range(3))),
                            rng.randrange(65536), (0, 4, 8)[case % 3])
        if not position.offset:
            position.rotation = 0
        fields = C.create_string_buffer(20)
        if not encode(C.create_string_buffer(bytes(temp)), C.byref(position), fields):
            raise ValueError("Node encoding failed")
        raw = C.create_string_buffer(b"\0" * 4 + fields.raw + b"\0" * 12, 36)
        node, expected, actual = Node(), (C.c_int32 * 12)(), (C.c_int32 * 12)()
        if (not decode(raw, 36, C.byref(node)) or
                not transform(C.byref(node), dm_buffer, len(dm), parent, expected) or
                not floor(C.create_string_buffer(bytes(temp)), C.byref(position), dm_buffer,
                          len(dm), parent, actual) or list(actual) != list(expected)):
            raise ValueError(f"Transform differs in case {case}")
        kind = case % 3
        temp[5] = kind
        machine.write(address + 10, 2, 0)
        machine.write(0x060fe024, 2, kind)
        machine.r[14], machine.r[15] = address, 0x060fe000
        machine.build(0x06013b26, 0x06013b34)
        marker = machine.read(address + 10, 2)
        if marker != (2 if kind == 2 else 0):
            raise ValueError("Unexpected procedural node marker")
        encoded = C.create_string_buffer(20)
        if not procedural_fields(C.create_string_buffer(bytes(temp)), C.byref(position), encoded):
            raise ValueError("Procedural node encoding failed")
        expected_fields = bytearray(fields.raw)
        expected_fields[6:8] = marker.to_bytes(2, "big")
        if encoded.raw != expected_fields:
            raise ValueError("Procedural fields differ")
        raw = C.create_string_buffer(b"\0" * 4 + encoded.raw + b"\0" * 12, 36)
        if (not decode(raw, 36, C.byref(node)) or
                not transform(C.byref(node), dm_buffer, len(dm), parent, expected) or
                not procedural(C.create_string_buffer(bytes(temp)), C.byref(position), dm_buffer,
                               len(dm), parent, actual) or list(actual) != list(expected)):
            raise ValueError("Procedural transform differs")
    print("PASS: 96 floor and procedural node transforms match assembled retail ordering")


if __name__ == "__main__":
    main()
