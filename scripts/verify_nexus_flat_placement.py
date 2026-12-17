#!/usr/bin/env python3
"""Check bounded flat placements against retained title scene nodes."""
import argparse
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
        if mesh not in directory or ram[offset + 4:offset + 10] != bytes(6):
            continue
        position = struct.unpack_from(">3i", ram, offset + 12)
        x, rx = divmod(position[0] - 0xA000, 0x14000)
        z, rz = divmod(position[2] - 0xA000, 0x14000)
        if rx or rz or not 0 <= x < 63 or not 0 <= z < 63:
            continue
        result = Placement()
        if not place(dgn, len(dgn), x, z, ctypes.byref(result)):
            continue
        if result.structure3_index == directory[mesh] and tuple(result.position) == position:
            matches.append((address, result.structure1a_index, x, z))
    expected = [
        (0x06067668, 3, 32, 26), (0x0606769C, 0, 32, 27),
        (0x06067738, 1, 31, 28), (0x060677D4, 2, 33, 28),
        (0x06067B7C, 22, 30, 31), (0x06067D50, 12, 31, 32),
        (0x0606805C, 14, 33, 34),
    ]
    if matches != expected:
        raise ValueError(f"Unexpected flat placement matches: {matches}")
    output = Placement()
    output.structure1a_index = 0xFFFFFFFF
    if place(dgn, len(dgn), 63, 0, ctypes.byref(output)) or output.structure1a_index != 0xFFFFFFFF:
        raise ValueError("Out-of-range placement was accepted")
    print(f"{len(matches)} flat source placements match captured nodes")


if __name__ == "__main__":
    main()
