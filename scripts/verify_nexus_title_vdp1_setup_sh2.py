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
    def __init__(self, ram, edsr=0):
        super().__init__(ram)
        self.registers = bytearray([0x5a] * 12)
        self.edsr, self.status_read, self.fbcr_written = edsr, False, False

    def read(self, address, size):
        if address == VDP + 0x10 and size == 2:
            self.status_read = True
            return self.edsr
        return super().read(address, size)

    def write(self, address, size, value):
        if VDP <= address <= VDP + len(self.registers) - size:
            offset = address - VDP
            if offset == 2:
                self.fbcr_written = True
            self.registers[offset:offset+size] = (value & ((1 << (size*8))-1)).to_bytes(size, "big")
        else:
            super().write(address, size, value)

    def plain(self, pc):
        op = self.read(pc, 2)
        if op >> 8 == 0x88:
            self.t = self.r[0] == ((op & 255) if op & 128 == 0 else (op & 255) - 256) & 0xffffffff
        elif op >> 8 == 0xcb:
            self.r[0] |= op & 255
        elif op >> 8 == 0xc8:
            self.t = (self.r[0] & (op & 255)) == 0
        else:
            super().plain(pc)


class Transition(ctypes.Structure):
    _fields_ = [("framebuffer_control", ctypes.c_uint16),
                ("status_read", ctypes.c_int), ("framebuffer_written", ctypes.c_int)]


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
        lib = ctypes.CDLL(library)
        native = lib.nexus_v1_title_vdp1_registers_initialize
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
            ctypes.c_size_t, ctypes.c_int, ctypes.c_uint32, ctypes.c_void_p, ctypes.c_size_t]
        native.restype = ctypes.c_int
        transition = lib.nexus_v1_title_framebuffer_transition
        transition.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
            ctypes.c_size_t, ctypes.c_int, ctypes.c_uint16, ctypes.POINTER(Transition)]
        transition.restype = ctypes.c_int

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
    # Exercise the title's mode-two path with explicit pending and hardware
    # status inputs. The alternate display path is disabled for these cases.
    for pending, operation, check, edsr in (
            (1, 0, 1, 0), (1, 0, 1, 2), (1, 0, 0, 0),
            (0, 0, 1, 2), (0, 2, 1, 0), (0, 2, 1, 2)):
        seed = bytearray(ram)
        for offset, width, value in ((0x97424, 2, 2), (0x972c0, 2, 0),
                (0x97434, 4, pending), (0x967fc, 4, operation),
                (0x9747c, 4, check), (0x972be, 2, 0x10)):
            seed[offset:offset+width] = value.to_bytes(width, "big")
        m = RegisterMachine(seed, edsr)
        m.r[15], m.pr = 0x060ff000, 0x060ff100
        m.run(0x06086ffc, {0x060870f2})
        if native:
            source = ctypes.create_string_buffer(dm)
            dest = ctypes.create_string_buffer(bytes(seed), len(seed))
            result = Transition()
            if not transition(source, len(dm), dest, len(seed), 1, edsr, ctypes.byref(result)):
                raise ValueError("Native transition rejected")
            expected = bytearray(seed)
            for offset, width in ((0x967fc, 4), (0x97434, 4), (0x97438, 4)):
                expected[offset:offset+width] = m.read(BASE+offset, width).to_bytes(width, "big")
            if dest.raw != expected or bool(result.status_read) != m.status_read or \
                    bool(result.framebuffer_written) != m.fbcr_written or \
                    (m.fbcr_written and result.framebuffer_control != int.from_bytes(m.registers[2:4], "big")):
                raise ValueError("Native framebuffer transition differs")
    print("PASS: VDP1 setup and mode-two framebuffer transition stores")
    print("The external setup call remainder and alternate display path remain unverified.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
