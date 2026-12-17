#!/usr/bin/env python3
"""Verify flat resource keys and mesh selection against authenticated retail data."""
import argparse
import ctypes as C
import hashlib
from pathlib import Path
import struct

RAM_HASH = "f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39"
MANIFEST_HASH = "ea1ed75879587b1408b7625b603e856e6209b6d0158057f41a7077ea5791c82c"


class Placement(C.Structure):
    _fields_ = [
        ("source", C.c_uint32), ("mesh", C.c_uint32),
        ("position", C.c_int32 * 3), ("angles", C.c_uint16 * 3),
        ("rotation", C.c_uint32),
    ]


def checked(path, expected):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != expected:
        raise ValueError(f"Unexpected SHA-256 for {path}")
    return data


def word(data, offset):
    return struct.unpack_from(">H", data, offset)[0]


def longword(data, offset):
    return struct.unpack_from(">I", data, offset)[0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--wram", required=True, type=Path)
    parser.add_argument("--levels", required=True, type=Path)
    parser.add_argument("--library", required=True, type=Path)
    args = parser.parse_args()
    ram = checked(args.wram, RAM_HASH)
    manifest = checked(args.levels / "SHA256SUMS.txt", MANIFEST_HASH).decode()
    hashes = {line.split()[1]: line.split()[0] for line in manifest.splitlines()}
    # mov.b @(1,r2),r0; load global; zero extend; scale by four;
    # load directory entry; store pointer at descriptor +24.
    if ram[0x1312A:0x13136] != bytes.fromhex("84216212600c4008002e1306"):
        raise ValueError("Unexpected SH-2 directory binding instructions")
    directory_first = longword(ram, 0x64584)
    directory = directory_first - 0x06000000 - 4
    if directory < 0 or longword(ram, directory) != 19:
        raise ValueError("Unexpected captured directory")
    lib = C.CDLL(str(args.library.resolve()))
    place = lib.nexus_v1_flat_scene_placement_keyed
    place.argtypes = [C.c_void_p, C.c_size_t, C.c_uint, C.c_uint,
                      C.POINTER(Placement), C.POINTER(C.c_uint16)]
    place.restype = C.c_int
    total = extended = 0
    for level in range(16):
        name = f"LEV{level:02d}.DGN"
        data = checked(args.levels / name, hashes[name])
        start = word(data, 12) * 2048
        models = start + longword(data, start + 16)
        model_count = longword(data, start + 12)
        grid = start + longword(data, start + 20)
        directory_offset = word(data, 28) * 2048
        mesh_count = longword(data, directory_offset)
        buffer = C.create_string_buffer(data)
        for z in range(64):
            for x in range(64):
                cell = grid + (z * 64 + x) * 8
                if not data[cell + 4] & 0x80:
                    continue
                index = ((data[cell + 5] << 4) | (data[cell + 6] >> 4)) & 0xFFF
                if index >= model_count:
                    raise ValueError(f"{name} invalid source record {index}")
                key = word(data, models + 24 * index)
                placement, actual_key = Placement(), C.c_uint16()
                if (key & 255) >= mesh_count or not place(buffer, len(data), x, z,
                        C.byref(placement), C.byref(actual_key)):
                    raise ValueError(f"{name} rejected placement {x},{z}")
                if (placement.source, placement.mesh, actual_key.value) != (index, key & 255, key):
                    raise ValueError(f"{name} binding mismatch at {x},{z}")
                total += 1
                extended += bool(key >> 8)
    if not extended:
        raise ValueError("No extended resource keys tested")
    print(f"PASS: {total} retail flat placements across 16 levels, {extended} extended keys")


if __name__ == "__main__":
    main()
