#!/usr/bin/env python3
"""Verify Structure3 header relocation for all authenticated Nexus levels."""
import ctypes as C
import hashlib
import os
from pathlib import Path
import runpy
import struct
import sys


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_DATA_DIR")
    if not root or len(sys.argv) != 2:
        return 77
    hashes = runpy.run_path(str(Path(__file__).resolve().parents[1] /
                                "scripts/fixtures/nexus_v1_disc_file_hashes.py"))["DISC_HASH"]
    lib = C.CDLL(str(Path(sys.argv[1]).resolve()))
    relocate = lib.nexus_v1_scene_directory_relocate_headers
    relocate.argtypes = [C.c_void_p, C.c_size_t, C.c_uint32, C.c_void_p, C.c_size_t]
    address = lib.nexus_v1_scene_directory_entry_address
    address.argtypes = [C.c_void_p, C.c_size_t, C.c_uint32, C.c_uint32,
                        C.POINTER(C.c_uint32)]
    total = 0
    for level in range(16):
        name = f"LEV{level:02}.DGN"
        data = (Path(root) / name).read_bytes()
        if hashlib.sha256(data).hexdigest() != hashes[name]:
            raise ValueError(f"Unexpected source hash for {name}")
        block, = struct.unpack_from(">H", data, 0x1c)
        size, = struct.unpack_from(">I", data, 0x20)
        payload = data[block * 2048:block * 2048 + size]
        if not block or len(payload) != size:
            raise ValueError(f"Invalid Structure3 span for {name}")
        count, = struct.unpack_from(">I", payload)
        for base in (0x060d0564, 0x07000000):
            expected = bytearray(payload)
            offsets = struct.unpack_from(f">{count}I", payload, 4)
            for index, offset in enumerate(offsets):
                struct.pack_into(">I", expected, 4 + index * 4, base + offset)
                for field in (8, 12, 16, 20):
                    pointer, = struct.unpack_from(">I", payload, offset + field)
                    struct.pack_into(">I", expected, offset + field,
                                     base + pointer if pointer else 0)
            output = C.create_string_buffer(size)
            if not relocate(payload, size, base, output, size) or output.raw != expected:
                raise ValueError(f"Relocation mismatch for {name} at {base:#x}")
            for index, offset in enumerate(offsets):
                resolved = C.c_uint32()
                if not address(output, size, base, index, C.byref(resolved)) or \
                        resolved.value != base + offset:
                    raise ValueError(f"Entry mismatch for {name} index {index}")
        total += count
    print(f"16 authenticated levels, {total} Structure3 entries relocated")
    return 0


if __name__ == "__main__":
    sys.exit(main())
