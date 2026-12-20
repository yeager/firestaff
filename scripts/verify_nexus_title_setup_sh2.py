#!/usr/bin/env python3
"""Verify the bounded title setup path. External calls are explicit boundaries."""
import argparse
import ctypes
import hashlib
from pathlib import Path
from verify_nexus_title_camera_sh2 import Machine, BASE, CODE, DM_HASH, signed

RAM_HASHES = {
    # Authenticated Japanese retail title/menu frame 8037.
    "35d111b479c41dfe8bd24ec598c250231f85fcb5500122adb451b690d1eccaad",
    "f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39",
    "84f75085d95d00c241b5f7b3c749cf5e261443a7a6474e29241d82c79845d82a",
    "bd54f62e57055e59794a4f6772edf47398aba72d04800a910c220ebaa8b52d52",
    "e457ac2f08d2769e4887a0712036a3368693248c085acd3de8fd1f5e4ea6ae49",
    "16456fb8c017a6005dfd46eb7604983ddc08f9cf9d08218a5c761e8e09d7ae38",
    "523f222550b1f25d079147a36b93c4077645b05231fd8b67a53d0ccadcb798d8",
    "36df500744412359105c65262da362fd37fa7f7fa053e924a720fcc5ae17bbd4",
}
SLOT = 0x060746c0

class SetupMachine(Machine):
    def plain(self, pc):
        op = self.read(pc, 2)
        n, m, d = (op >> 8) & 15, (op >> 4) & 15, op & 15
        if op >> 8 == 0x88:
            self.t = self.r[0] == (op & 255)
        elif op >> 8 == 0x80:
            addr = (self.r[m] + d) & 0xffffffff
            self.write(addr, 1, self.r[0])
            self.stores.append((pc, addr, 1, self.r[0] & 255))
        elif op >> 12 == 0 and d in (4, 5):
            addr = (self.r[0] + self.r[n]) & 0xffffffff
            width = 1 if d == 4 else 2
            self.write(addr, width, self.r[m])
            self.stores.append((pc, addr, width, self.r[m] & ((1 << (width * 8)) - 1)))
        elif op >> 12 == 2 and d == 0:
            self.write(self.r[n], 1, self.r[m])
            self.stores.append((pc, self.r[n], 1, self.r[m] & 255))
        else:
            super().plain(pc)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("--native-library", type=Path)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if hashlib.sha256(dm).hexdigest() != DM_HASH or hashlib.sha256(ram).hexdigest() not in RAM_HASHES:
        raise ValueError("Input identity mismatch")
    if len(ram) != 0x100000:
        raise ValueError("Unexpected RAM size")
    if args.native_library:
        native = ctypes.CDLL(str(args.native_library.resolve())).nexus_v1_title_slot_initialize_prefix
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                           ctypes.c_int, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32]
        native.restype = ctypes.c_int
        prepare = ctypes.CDLL(str(args.native_library.resolve())).nexus_v1_title_zero_slot_prepare
        prepare.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                            ctypes.c_int, ctypes.c_uint32, ctypes.POINTER(ctypes.c_uint32)]
        prepare.restype = ctypes.c_int
        for index, angle in ((0, 0), (0x5678, 0x1234abcd), (0xffffffff, 0xffffffff)):
            machine = SetupMachine(ram)
            machine.r[4], machine.r[6], machine.r[7] = SLOT, index, angle
            machine.r[15], machine.pr = 0x060ff000, 0x060ff100
            machine.run(0x06018930, {0x06018960})
            source = ctypes.create_string_buffer(dm)
            destination = ctypes.create_string_buffer(ram, len(ram))
            if not native(source, len(dm), destination, len(ram), 1, SLOT, index, angle):
                raise ValueError("Native slot prefix rejected")
            expected = bytearray(ram)
            for pc, addr, width, value in machine.stores:
                if SLOT <= addr < SLOT + 20:
                    offset = addr - BASE
                    expected[offset:offset+width] = value.to_bytes(width, "big")
            if destination.raw != expected:
                raise ValueError(f"Native slot prefix differs for {index:x}, {angle:x}")
        print("PASS: native slot stores match SH-2 for three caller inputs")
        for angle in (0, 0x1234abcd, 0xffffffff):
            machine = SetupMachine(ram)
            machine.r[4], machine.r[6] = 0, angle
            machine.r[15], machine.pr = 0x060ff000, 0x060ff100
            machine.run(0x06018890, {0x060188c8})
            if machine.r[4] != SLOT:
                raise ValueError("Unexpected zero-index slot")
            machine.run(0x06018930, {0x06018960})
            expected = bytearray(ram)
            for pc, addr, width, value in machine.stores:
                if SLOT <= addr < SLOT + 20:
                    offset = addr - BASE
                    expected[offset:offset+width] = value.to_bytes(width, "big")
            source = ctypes.create_string_buffer(dm)
            destination = ctypes.create_string_buffer(ram, len(ram))
            slot = ctypes.c_uint32()
            if not prepare(source, len(dm), destination, len(ram), 1, angle, ctypes.byref(slot)):
                raise ValueError("Native zero-index preparation rejected")
            if slot.value != SLOT or destination.raw != expected:
                raise ValueError(f"Native zero-index preparation differs for {angle:x}")
        print("PASS: native zero-index allocation and prefix match SH-2")
        copy_position = ctypes.CDLL(str(args.native_library.resolve())).nexus_v1_title_slot_copy_position
        copy_position.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p,
                                  ctypes.c_size_t, ctypes.c_int, ctypes.c_uint32, ctypes.c_uint32]
        copy_position.restype = ctypes.c_int
        position_source = int.from_bytes(ram[0x6455c:0x64560], "big")
        machine = SetupMachine(ram)
        machine.r[4], machine.r[5], machine.r[6], machine.r[7] = SLOT, position_source, 0, 0x8000
        machine.r[15], machine.pr = 0x060ff000, 0x060ff100
        machine.run(0x06018930, {0x0601897c})
        expected = bytearray(ram)
        for pc, addr, width, value in machine.stores:
            if SLOT + 40 <= addr < SLOT + 60:
                offset = addr - BASE
                expected[offset:offset+width] = value.to_bytes(width, "big")
        source = ctypes.create_string_buffer(dm)
        destination = ctypes.create_string_buffer(ram, len(ram))
        if not copy_position(source, len(dm), destination, len(ram), 1, SLOT, position_source):
            raise ValueError("Native position copy rejected")
        if destination.raw != expected:
            raise ValueError("Native position copy differs from SH-2")
        print("PASS: native zero-index position copy matches SH-2")
        finish = ctypes.CDLL(str(args.native_library.resolve())).nexus_v1_title_slot_finish_zero
        finish.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t,
                           ctypes.c_int, ctypes.c_uint32]
        finish.restype = ctypes.c_int
        machine = SetupMachine(ram)
        machine.r[12], machine.r[13], machine.r[14] = 0, 0, SLOT
        machine.run(0x06018982, {0x060189f6})
        expected = bytearray(ram)
        for pc, addr, width, value in machine.stores:
            if SLOT <= addr < SLOT + 64:
                offset = addr - BASE
                expected[offset:offset+width] = value.to_bytes(width, "big")
        destination = ctypes.create_string_buffer(ram, len(ram))
        if not finish(source, len(dm), destination, len(ram), 1, SLOT) or destination.raw != expected:
            raise ValueError("Native zero-index completion differs from SH-2")
        print("PASS: native zero-index completion matches SH-2")
    for start, end in ((0x0601f584, 0x0601f5b6),
                       (0x06018890, 0x060188cc),
                       (0x06018930, 0x06018960)):
        if ram[start-BASE:end-BASE] != dm[start-CODE:end-CODE]:
            raise ValueError(f"Code differs at {start:08x}")
    m = SetupMachine(ram)
    # Explicit caller inputs. The angle is taken from the captured slot
    # solely to check the initializer's copy, not to infer its producer.
    angle = m.read(SLOT+16, 2)
    m.r[4], m.r[5], m.r[7] = 0x060ff200, angle, 0x1234
    m.r[15], m.pr = 0x060ff000, 0x060ff100
    m.run(0x0601f584, {0x0601f59c})
    m.plain(0x0601f59e)  # JSR delay slot
    if (m.r[3], m.r[4], m.r[5], m.r[6]) != (0x06018890, 0, 0x060ff200, signed(angle,16)&0xffffffff):
        raise ValueError("Setup call arguments mismatch")
    # Execute the zero-index allocator up to its call to the slot initializer.
    m.run(0x06018890, {0x060188c8})
    if (m.r[4], m.r[6], m.r[7]) != (SLOT, 0, signed(angle,16)&0xffffffff):
        raise ValueError("Zero-index allocation mismatch")
    # Independently execute the initializer prefix; stop before external calls.
    m.run(0x06018930, {0x06018960})
    if m.read(SLOT+6,2) != 0 or m.read(SLOT+16,2) != angle:
        raise ValueError("Slot angle initialization mismatch")
    # Summarize the allocator return at its documented boundary. Its body
    # has external calls, so their effects are deliberately not emulated.
    m.r[0], m.r[14] = SLOT, 0x0606455c  # restore caller R14
    for address in (0x06064568,0x0606455c,0x06064560,0x06064564):
        m.write(address,4,0)
    m.run(0x0601f5a0, {0x0601f5b6})
    if (m.read(0x06064568,4), m.read(0x0606455c,4),
        m.read(0x06064560,4), m.read(0x06064564,4)) != (SLOT,0x060792b0,0x060792b0,SLOT+40):
        raise ValueError("Global pointer setup mismatch")
    for address, width in ((0x06064568,4),(0x0606455c,4),(0x06064560,4),
                           (0x06064564,4),(SLOT+6,2),(SLOT+16,2)):
        original = int.from_bytes(ram[address-BASE:address-BASE+width], "big")
        if m.read(address,width) != original:
            raise ValueError(f"Captured value mismatch at {address:08x}: {m.read(address,width):x} vs {original:x}")
    print(f"PASS: zero-index slot {SLOT:08x}, angle {angle:04x}, global pointer stores verified")
    print("Caller angle is an explicit input; external calls and historical execution are unverified.")

if __name__ == "__main__":
    main()
