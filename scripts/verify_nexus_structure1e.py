#!/usr/bin/env python3
"""Verify the bounded Structure1E placement against authentic Nexus data."""
import argparse
import ctypes
import hashlib
from pathlib import Path
import struct

BASE = 0x06000000
DM_BASE = 0x06010000
DIRECTORY = 0x060D0564
HASHES = (
    "f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39",
    "24e3b3cdf2496b53f489df456d822ba85593a67325f90dd414c6af26bf683d9a",
    "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124",
)
ANCHORS = {
    0x06013150: "60c38401c801890f",
    0x06013172: "410b342c7e3060c3",
    0x06019E6C: "2fe66043d34388ff2fd62fc6",
    0x0601A276: "bdf96b636e039a4d",
    0x0601A2FC: "013e60d314168143",
    0x0601A34E: "88018b028543309c8143",
    0x0601A3B6: "430b452164039541",
    0x0601A3D4: "84d3600c20588903",
}


class Placement(ctypes.Structure):
    _fields_ = [
        ("record_index", ctypes.c_uint32),
        ("structure3_index", ctypes.c_uint32),
        ("position", ctypes.c_int32 * 3),
        ("angles", ctypes.c_uint16 * 3),
    ]


def checked(path, expected):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != expected:
        raise ValueError(f"Unexpected SHA-256: {path}")
    return data


def u32(data, offset):
    return struct.unpack_from(">I", data, offset)[0]


def verify(args):
    ram = checked(args.wram, HASHES[0])
    dgn = checked(args.lev00, HASHES[1])
    dm = checked(args.dm, HASHES[2])
    for address, expected in ANCHORS.items():
        offset = address - DM_BASE
        opcode = bytes.fromhex(expected)
        if dm[offset:offset + len(opcode)] != opcode:
            raise ValueError(f"Opcode anchor mismatch at {address:#x}")
    if ram[0x873B0:0x873C2].hex() != "010a021a354d030a001a410a421a000b203d":
        raise ValueError("Fixed-point multiply anchor mismatch")

    lib = ctypes.CDLL(str(args.library.resolve()))
    decode = lib.nexus_v1_structure1e_placement
    decode.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint,
                       ctypes.c_uint, ctypes.POINTER(Placement)]
    decode.restype = ctypes.c_int
    output = (Placement * 2)()
    if not decode(dgn, len(dgn), 32, 27, output):
        raise ValueError("Retail placement rejected")
    structure = struct.unpack_from(">H", dgn, 12)[0] * 2048
    first = structure + u32(dgn, structure + 0x30)
    if first != 0x8B8C:
        raise ValueError("Unexpected source table")
    directory = {
        u32(ram, DIRECTORY - BASE + 4 + 4 * i): i
        for i in range(u32(ram, DIRECTORY - BASE))
    }
    for i, address in enumerate((0x060676D0, 0x06067704)):
        offset = address - BASE
        item = output[i]
        mesh = directory[u32(ram, offset + 24)]
        position = struct.unpack_from(">3i", ram, offset + 12)
        angles = struct.unpack_from(">3H", ram, offset + 4)
        if (item.record_index != i or item.structure3_index != mesh
                or tuple(item.position) != position or tuple(item.angles) != angles):
            raise ValueError(f"Captured node mismatch at {address:#x}")

    def rejected(data, size, x, z):
        output[0].record_index = 0xFFFFFFFF
        if decode(bytes(data), size, x, z, output) or output[0].record_index != 0xFFFFFFFF:
            raise ValueError("Invalid input accepted or output changed")

    rejected(dgn, 16, 32, 27)
    rejected(dgn, len(dgn), 64, 27)
    rejected(dgn, len(dgn), 31, 27)
    damaged = bytearray(dgn)
    damaged[first + 6] = 0
    rejected(damaged, len(damaged), 32, 27)
    damaged = bytearray(dgn)
    damaged[first + 16 + 8] = 1
    rejected(damaged, len(damaged), 32, 27)
    damaged = bytearray(dgn)
    damaged[first + 16 + 4] = 255
    rejected(damaged, len(damaged), 32, 27)
    damaged = bytearray(dgn)
    damaged[first + 16:first + 32] = damaged[first:first + 16]
    rejected(damaged, len(damaged), 32, 27)
    print("Both Structure1E nodes match; malformed inputs rejected; 9 SH2 anchors verified")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("wram", "lev00", "dm", "library"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    try:
        verify(args)
    except (ValueError, KeyError, OSError, struct.error) as error:
        parser.exit(1, str(error) + "\n")


if __name__ == "__main__":
    main()
