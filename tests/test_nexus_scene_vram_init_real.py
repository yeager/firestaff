#!/usr/bin/env python3
"""Check free-list initialization against the authenticated title configuration."""
import ctypes as C
import hashlib
import os
from pathlib import Path
import struct
import sys


def main():
    bundle = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_BUNDLE")
    if not bundle or len(sys.argv) != 2:
        print("Nexus title scene evidence not configured")
        return 77
    ram = (Path(bundle) / "wram-hi.bin").read_bytes()
    if hashlib.sha256(ram).hexdigest() != (
        "f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39"
    ):
        raise ValueError("Unexpected Nexus WRAM hash")
    config = ram[0x9520c:0x9520c + 26]
    address, blocks = struct.unpack_from(">IH", config, 20)
    if (address, blocks) != (0x25c19f20, 0x3307) or address - 0x25c00000 + blocks*32 != 0x80000:
        raise ValueError("Unexpected title pool configuration")
    lib = C.CDLL(str(Path(sys.argv[1]).resolve()))
    fn = lib.nexus_v1_scene_vram_init
    fn.argtypes = [C.c_void_p, C.c_size_t, C.c_void_p, C.c_size_t, C.POINTER(C.c_uint32)]
    vram = (C.c_uint8 * 0x80000)()
    C.memset(vram, 0x55, len(vram))
    head = C.c_uint32()
    if not fn(vram, len(vram), config, len(config), C.byref(head)):
        raise ValueError("Pool initialization failed")
    offset = address - 0x25c00000
    if (head.value != address or bytes(vram[offset:offset+6]) != struct.pack(">IH", 0, blocks)
            or vram[offset-1] != 0x55 or vram[offset+6] != 0x55
            or struct.unpack_from(">I", ram, 0x95248)[0] != address):
        raise ValueError("Pool initialization mismatch")
    before = bytes(vram)
    invalid = bytearray(config)
    struct.pack_into(">I", invalid, 20, address + 1)
    if fn(vram, len(vram), bytes(invalid), len(invalid), C.byref(head)) or (
            bytes(vram) != before or head.value != address):
        raise ValueError("Invalid configuration changed output")
    struct.pack_into(">IH", invalid, 20, 0, 0)
    if not fn(vram, len(vram), bytes(invalid), len(invalid), C.byref(head)) or (
            head.value or bytes(vram) != before):
        raise ValueError("Empty pool initialization failed")
    print("Authenticated title VRAM pool configuration and bounds verified")
    return 0


if __name__ == "__main__":
    sys.exit(main())
