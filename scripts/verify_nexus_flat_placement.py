#!/usr/bin/env python3
"""Compare flat-ground local offsets and angles with retained title nodes."""
import argparse
import collections
import ctypes
import hashlib
from pathlib import Path
import struct

BASE = 0x06000000
ROOT = 0x06049B10
DIRECTORY = 0x060D0564
HASHES = (
    "f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39",
    "24e3b3cdf2496b53f489df456d822ba85593a67325f90dd414c6af26bf683d9a",
)


class Placement(ctypes.Structure):
    _fields_ = [
        ("structure1a_index", ctypes.c_uint32),
        ("structure3_index", ctypes.c_uint32),
        ("position", ctypes.c_int32 * 3),
        ("angles", ctypes.c_uint16 * 3),
        ("grid_rotation", ctypes.c_uint32),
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
    for name in ("wram", "lev00", "library"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    ram = checked(args.wram, HASHES[0])
    dgn = checked(args.lev00, HASHES[1])
    library = ctypes.CDLL(str(args.library.resolve()))
    place = library.nexus_v1_flat_scene_placement
    place.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint,
                      ctypes.c_uint, ctypes.POINTER(Placement)]
    place.restype = ctypes.c_int
    directory = {
        u32(ram, DIRECTORY - BASE + 4 + 4 * i): i
        for i in range(u32(ram, DIRECTORY - BASE))
    }
    structure = struct.unpack_from(">H", dgn, 12)[0] * 2048
    model_start = structure + u32(dgn, structure + 16)
    model_count = u32(dgn, structure + 12)
    models = [
        struct.unpack_from(">3i", dgn, model_start + 24 * i + 4)
        for i in range(model_count)
    ]
    pending, visited, matches = [ROOT], set(), []
    while pending:
        address = pending.pop()
        if not address:
            continue
        if address in visited or address % 4 or not BASE <= address <= BASE + len(ram) - 36:
            raise ValueError("Invalid scene node")
        visited.add(address)
        offset = address - BASE
        pending.extend((u32(ram, offset + 28), u32(ram, offset + 32)))
        mesh = u32(ram, offset + 24)
        if mesh not in directory:
            continue
        position = struct.unpack_from(">3i", ram, offset + 12)
        angles = struct.unpack_from(">3H", ram, offset + 4)
        candidates = set()
        for index, (dx, _, dz) in enumerate(models):
            x, rx = divmod(position[0] - 0xA000 - dx, 0x14000)
            z, rz = divmod(position[2] - 0xA000 - dz, 0x14000)
            if rx or rz or not 0 <= x < 63 or not 0 <= z < 63:
                continue
            result = Placement()
            if not place(dgn, len(dgn), x, z, ctypes.byref(result)):
                continue
            if (result.structure1a_index == index
                    and result.structure3_index == directory[mesh]
                    and tuple(result.position) == position
                    and tuple(result.angles) == angles):
                candidates.add((index, x, z, result.grid_rotation))
        if len(candidates) > 1:
            raise ValueError(f"Ambiguous source placement for {address:#x}")
        if candidates:
            matches.append((address, *candidates.pop()))
    rotations = collections.Counter(row[-1] for row in matches)
    if len(matches) != 25 or rotations != {0: 18, 1: 1, 2: 4, 3: 2}:
        raise ValueError(f"Unexpected placements: {len(matches)}, rotations {rotations}")
    print(f"{len(matches)} exact flat-ground placements, grid rotations {dict(rotations)}")


if __name__ == "__main__":
    main()
