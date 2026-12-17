#!/usr/bin/env python3
"""Verify flat floor-decoration placements against retained Nexus title nodes."""
import argparse
import ctypes
import hashlib
from pathlib import Path
import struct

BASE = 0x06000000
ROOT = 0x06049B10
DIRECTORY = 0x060D0564
DM_BASE = 0x06010000
HASHES = (
    "f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39",
    "24e3b3cdf2496b53f489df456d822ba85593a67325f90dd414c6af26bf683d9a",
    "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124",
)
# Opcode bytes at the descriptor builder and node position/angle stores.
ANCHORS = {
    0x060166BE: "2fe62fd62fc62fb62fa62f96",
    0x06016754: "84e3e610650c84e2bee2640c",
    0x06013888: "2fe6e064d3392fd62fc62fb6",
    0x06013A00: "03fde02243184308334c2c32",
    0x06013A18: "81e2e02a00fd81e360a381e4",
    0x06013AF0: "1e3353c11e3453c21e3500fd",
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


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("wram", "lev00", "dm", "library"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    ram = checked(args.wram, HASHES[0])
    dgn = checked(args.lev00, HASHES[1])
    dm = checked(args.dm, HASHES[2])
    for address, expected in ANCHORS.items():
        offset = address - DM_BASE
        opcode = bytes.fromhex(expected)
        if dm[offset:offset + len(opcode)] != opcode:
            raise ValueError(f"Opcode anchor mismatch at {address:#x}")

    lib = ctypes.CDLL(str(args.library.resolve()))
    match = lib.nexus_v1_floor_decoration_match
    match.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32,
                      ctypes.POINTER(ctypes.c_int32), ctypes.POINTER(ctypes.c_uint16),
                      ctypes.POINTER(Placement)]
    match.restype = ctypes.c_int
    directory = {
        u32(ram, DIRECTORY - BASE + 4 + 4 * i): i
        for i in range(u32(ram, DIRECTORY - BASE))
    }
    # Confirm the captured directory is a relocation of this retail directory.
    mesh_start = struct.unpack_from(">H", dgn, 28)[0] * 2048
    for pointer, index in directory.items():
        if pointer != DIRECTORY + u32(dgn, mesh_start + 4 + 4 * index):
            raise ValueError("Relocated directory mismatch")

    pending, visited, records, unmatched = [ROOT], set(), set(), []
    while pending:
        address = pending.pop()
        if not address:
            continue
        if address in visited or address % 4 or not BASE <= address <= BASE + len(ram) - 36:
            raise ValueError("Invalid scene node")
        visited.add(address)
        offset = address - BASE
        pending.extend((u32(ram, offset + 28), u32(ram, offset + 32)))
        mesh = directory.get(u32(ram, offset + 24))
        if mesh is None or mesh < 10:
            continue
        position = (ctypes.c_int32 * 3)(*struct.unpack_from(">3i", ram, offset + 12))
        angles = (ctypes.c_uint16 * 3)(*struct.unpack_from(">3H", ram, offset + 4))
        result = Placement()
        result.record_index = 0xFFFFFFFF
        if match(dgn, len(dgn), mesh, position, angles, ctypes.byref(result)):
            if result.record_index in records:
                raise ValueError("Source record bound twice")
            records.add(result.record_index)
        else:
            if result.record_index != 0xFFFFFFFF:
                raise ValueError("Failure changed output")
            unmatched.append(address)
    if records != set(range(34)) - {20, 27} or set(unmatched) != {0x060676D0, 0x06067704}:
        raise ValueError(f"Unexpected matches: {sorted(records)}, {unmatched}")

    # Duplicate a real record and require the matcher to reject both candidates.
    structure = struct.unpack_from(">H", dgn, 12)[0] * 2048
    table = structure + u32(dgn, structure + 0x34)
    first = table + 16 + 8 * struct.unpack_from(">H", dgn, table + 4)[0]
    damaged = bytearray(dgn)
    damaged[first + 12:first + 24] = damaged[first:first + 12]
    pos = (ctypes.c_int32 * 3)(0x2a8000, 0, 0x28a000)
    ang = (ctypes.c_uint16 * 3)(0, 0, 0)
    # Use the first source record's captured placement.
    record = dgn[first:first + 12]
    signed = lambda value: value if value < 128 else value - 256
    pos = (ctypes.c_int32 * 3)(
        record[1] * 0x14000 + 0xA000 + signed(record[3]) * 1024, 0,
        record[2] * 0x14000 + 0xA000 + signed(record[4]) * 1024,
    )
    ang = (ctypes.c_uint16 * 3)(0, record[6] << 8, 0)
    result = Placement()
    result.record_index = 0xFFFFFFFF
    if match(bytes(damaged), len(damaged), record[5], pos, ang, ctypes.byref(result)):
        raise ValueError("Duplicate source records accepted")
    if result.record_index != 0xFFFFFFFF:
        raise ValueError("Duplicate rejection changed output")
    if match(dgn, 16, record[5], pos, ang, ctypes.byref(result)):
        raise ValueError("Truncated source accepted")
    print("32 unique source placements; 2 unmatched nodes; duplicates and truncation rejected")
    print(f"{len(ANCHORS)} SH2 opcode anchors verified")


if __name__ == "__main__":
    main()
