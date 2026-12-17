#!/usr/bin/env python3
"""Verify the bounded live pose handoff against independent Saturn snapshots."""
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


class Camera(ctypes.Structure):
    _fields_ = [
        ("first", ctypes.c_int32 * 3), ("origin", ctypes.c_int32 * 3),
        ("angles", ctypes.c_uint16 * 3), ("order", ctypes.c_uint32),
    ]


def checked(path, expected):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != expected:
        raise ValueError(f"Unexpected SHA-256: {path}")
    return data


def u32(data, address):
    offset = address - BASE
    if not 0 <= offset <= len(data) - 4:
        raise ValueError("Pointer outside high WRAM")
    return struct.unpack_from(">I", data, offset)[0]


def verify(args):
    dm = checked(args.dm, DM_HASH)
    for address, expected in {
        0x06010142: "6822",
        0x06010D00: "63226032d261240250311401",
        0x06010D14: "51415334313c1411d1596312",
        0x06010D24: "8583400853414000",
        0x06010D38: "d3502fd66632760cd551d254",
        0x06089372: "60612e01856181e1856281e2856381e3",
    }.items():
        offset = address - 0x06010000
        if address < 0x06020000 and dm[offset:offset + len(bytes.fromhex(expected))].hex() != expected:
            raise ValueError(f"Opcode anchor mismatch at {address:#x}")

    lib = ctypes.CDLL(str(args.library.resolve()))
    bind = lib.nexus_v1_live_scene_pose
    bind.argtypes = [ctypes.POINTER(Camera), ctypes.POINTER(ctypes.c_int32),
                     ctypes.POINTER(ctypes.c_uint16), ctypes.c_int32, ctypes.c_int16,
                     ctypes.POINTER(Camera)]
    bind.restype = ctypes.c_int
    for path, digest in zip(args.wram, HASHES):
        ram = checked(path, digest)
        if len(ram) != 0x100000:
            raise ValueError("Unexpected high WRAM size")
        entity = u32(ram, 0x0606455C)
        config = u32(ram, 0x06064564)
        position = (ctypes.c_int32 * 3)(*struct.unpack_from(">3i", ram, entity - BASE))
        angles = (ctypes.c_uint16 * 3)(*struct.unpack_from(">3H", ram, entity - BASE + 12))
        height = struct.unpack_from(">i", ram, config - BASE + 16)[0]
        step_pointer = u32(ram, 0x06064568)
        step = struct.unpack_from(">h", ram, step_pointer - BASE + 6)[0]
        expected = struct.unpack_from(">3i", ram, 0x97088)
        if struct.unpack_from(">3i", ram, 0x4BE38) != expected:
            raise ValueError("Entity and player-state positions differ")
        camera = Camera()
        camera.first[:] = struct.unpack_from(">3i", ram, 0x9707C)
        camera.order = 0xFFFFFFFF
        if not bind(ctypes.byref(camera), position, angles, height, step, ctypes.byref(camera)):
            raise ValueError("Pose binding failed")
        if (tuple(camera.origin) != expected
                or tuple(camera.angles) != struct.unpack_from(">3H", ram, 0x97094)
                or camera.order != u32(ram, 0x0609709C)):
            raise ValueError(f"Camera mismatch: {path}")
        wrapper = ram[0x49B10:0x49B34]
        child = u32(ram, 0x06049B30)
        if wrapper[:4] != bytes.fromhex("40000000") or any(wrapper[4:32]):
            raise ValueError("Unexpected scene wrapper transform")
        if not BASE <= child < BASE + len(ram) or child % 4:
            raise ValueError("Invalid scene child")
    print("Three authentic camera poses and world-space scene wrappers verified")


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
