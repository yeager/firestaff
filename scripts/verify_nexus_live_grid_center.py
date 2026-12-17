#!/usr/bin/env python3
"""Verify normalized live grid centers against authentic Nexus snapshots."""
import argparse
import ctypes
import hashlib
from pathlib import Path
import struct

BASE = 0x06000000
HASHES = (
    "f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39",
    "d8036407493ffe6d59f2dde638b1f4b5396dacf80919c12e8d8da15249eb1fb0",
    "eda35f726a9f41f53b50e517fdd065c33ebcfe046f5088013eeec9bad228d6a2",
)
DM_HASH = "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124"
ANCHORS = {
    0x0601ABC0: "2fe62fd62fc66d43de144f22",
    0x0601ABD4: "63d10e37951b0e1a420b54d2",
    0x0601ABE0: "d30f303cdc0d3e0c951385d1",
    0x060197D6: "d72cd62c534233738d0be500",
    0x06019812: "624172012421534233681432",
    0x06019826: "53433373890a854120088905",
    0x0601985E: "854170018141534333681433",
}


def checked(path, expected):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != expected:
        raise ValueError(f"Unexpected SHA-256: {path}")
    return data


def u32(data, address):
    offset = address - BASE
    if not 0 <= offset <= len(data) - 4:
        raise ValueError("Invalid WRAM pointer")
    return struct.unpack_from(">I", data, offset)[0]


def verify(args):
    dm = checked(args.dm, DM_HASH)
    for address, expected in ANCHORS.items():
        offset = address - 0x06010000
        if dm[offset:offset + len(bytes.fromhex(expected))].hex() != expected:
            raise ValueError(f"Opcode anchor mismatch at {address:#x}")
    library = ctypes.CDLL(str(args.library.resolve()))
    center = library.nexus_v1_live_grid_center
    center.argtypes = [ctypes.POINTER(ctypes.c_int32), ctypes.c_uint8,
                       ctypes.c_uint8, ctypes.POINTER(ctypes.c_int16)]
    center.restype = ctypes.c_int
    for path, digest in zip(args.wram, HASHES):
        ram = checked(path, digest)
        if len(ram) != 0x100000:
            raise ValueError("Unexpected high WRAM size")
        entity = u32(ram, 0x0606455C)
        placement = u32(ram, 0x06064564)
        level = u32(ram, 0x0606457C)
        width, height = struct.unpack_from(">2B", ram, level - BASE + 2)
        grid = struct.unpack_from(">2h", ram, placement - BASE)
        offsets = struct.unpack_from(">2i", ram, placement - BASE + 8)
        x, _, z = struct.unpack_from(">3i", ram, entity - BASE)
        if any(not -0x280000 <= value < 0x280000 for value in offsets):
            raise ValueError("Placement offsets are not normalized")
        expected = tuple(g * 0x14000 + 0xA000 + off // 64
                         for g, off in zip(grid, offsets))
        if expected != (x, z):
            raise ValueError("Entity position does not match source placement")
        world = (ctypes.c_int32 * 2)(x, z)
        output = (ctypes.c_int16 * 2)()
        if not center(world, width, height, output) or tuple(output) != grid:
            raise ValueError(f"Grid center mismatch: {path}")
        sentinel = (ctypes.c_int16 * 2)(-1, -1)
        if center(world, 0, height, sentinel) or tuple(sentinel) != (-1, -1):
            raise ValueError("Invalid dimensions accepted")
        outside = (ctypes.c_int32 * 2)(-1, z)
        if center(outside, width, height, sentinel):
            raise ValueError("Negative coordinate accepted")
        outside[0] = width * 0x14000
        if center(outside, width, height, sentinel):
            raise ValueError("Out-of-map coordinate accepted")
    print("Three normalized centers match authentic placements; bounds and 7 SH2 anchors verified")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--wram", type=Path, nargs=3, required=True,
                        metavar=("TITLE", "CONTROL", "UP"))
    parser.add_argument("--dm", type=Path, required=True)
    parser.add_argument("--library", type=Path, required=True)
    args = parser.parse_args()
    try:
        verify(args)
    except (ValueError, KeyError, OSError, struct.error) as error:
        parser.exit(1, str(error) + "\n")


if __name__ == "__main__":
    main()
