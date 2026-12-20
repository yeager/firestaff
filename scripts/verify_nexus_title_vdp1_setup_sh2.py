#!/usr/bin/env python3
"""Compare the bounded VDP1 setup stores with authenticated Nexus SH-2 code."""
import ctypes
import hashlib
import os
from pathlib import Path
import sys

from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH, Machine
from verify_nexus_title_setup_sh2 import RAM_HASHES

VDP = 0x25d00000


class RegisterMachine(Machine):
    def __init__(self, ram):
        super().__init__(ram)
        self.registers = bytearray([0x5a] * 12)

    def write(self, address, size, value):
        if VDP <= address <= VDP + len(self.registers) - size:
            offset = address - VDP
            self.registers[offset:offset+size] = (value & ((1 << (size*8))-1)).to_bytes(size, "big")
        else:
            super().write(address, size, value)


def main():
    dm_path = os.environ.get("FIRESTAFF_NEXUS_JAPANESE_DM_BIN")
    ram_path = os.environ.get("FIRESTAFF_NEXUS_TITLE_WORK_RAM")
    if not dm_path or not ram_path:
        return 77
    dm, ram = Path(dm_path).read_bytes(), Path(ram_path).read_bytes()
    if (hashlib.sha256(dm).hexdigest() != DM_HASH or
            hashlib.sha256(ram).hexdigest() not in RAM_HASHES or len(ram) != 0x100000):
        raise ValueError("Input identity mismatch")
    for start, end in ((0x0608d3a6, 0x0608d3d8), (0x0608d41c, 0x0608d42e)):
        if ram[start-BASE:end-BASE] != dm[start-CODE:end-CODE]:
            raise ValueError("Captured code differs from retail")

    native = None
    if library := os.environ.get("FIRESTAFF_NEXUS_TITLE_NATIVE_LIBRARY"):
        native = ctypes.CDLL(library).nexus_v1_title_vdp1_registers_initialize
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
            ctypes.c_size_t, ctypes.c_int, ctypes.c_uint32, ctypes.c_void_p, ctypes.c_size_t]
        native.restype = ctypes.c_int

    for mode in (0, 3, 0x105, 0xffffffff):
        m = RegisterMachine(ram)
        m.r[15], m.pr = 0x060ff000, 0x060ff100
        m.run(0x0608d3a6, {0x0608d3b0})
        # The BSR calls 0608d41c with R4 zero. Execute its register prefix
        # and model the remaining call as preserving R13 and the FBCR shadow.
        m.plain(0x0608d3b2)
        if m.r[4] != 0:
            raise ValueError("Initial TVMR argument differs")
        m.run(0x0608d41c, {0x0608d42e})
        m.run(0x0608d3b4, {0x0608d3d8})
        m.r[4] = mode
        m.run(0x0608d41c, {0x0608d42e})
        expected = bytes.fromhex("00000000000280000000ffff")
        expected = (mode & 7).to_bytes(2, "big") + expected[2:]
        if m.registers != expected:
            raise ValueError(f"Register stores differ for mode {mode:x}")
        if native:
            source = ctypes.create_string_buffer(dm)
            dest = ctypes.create_string_buffer(ram, len(ram))
            registers = ctypes.create_string_buffer(bytes([0x5a]*12), 12)
            if not native(source, len(dm), dest, len(ram), 1, mode, registers, 12):
                raise ValueError("Native setup rejected")
            for offset in (0x972bc, 0x972be):
                if dest.raw[offset:offset+2] != m.read(BASE+offset, 2).to_bytes(2, "big"):
                    raise ValueError("Native shadow differs")
            if registers.raw != m.registers:
                raise ValueError("Native registers differ")
    print("PASS: VDP1 setup register and shadow stores for four modes")
    print("The external call remainder and later framebuffer transitions remain unverified.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
