#!/usr/bin/env python3
"""Verify the bounded renderer-context initializer against retail SH-2 code."""
import argparse
import ctypes
import hashlib
from pathlib import Path

from verify_nexus_title_camera_sh2 import BASE, CODE, DM_HASH, RAM_HASH, Machine, signed


class ContextMachine(Machine):
    def run(self, start, stops):
        pc = start
        for _ in range(1024):
            if pc in stops:
                return pc
            op = self.read(pc, 2)
            high = op >> 8
            if high in (0x89, 0x8b, 0x8d, 0x8f):
                taken = self.t if high in (0x89, 0x8d) else not self.t
                dest = (pc + 4 + signed(op & 255, 8) * 2) & 0xffffffff if taken else \
                    pc + (4 if high in (0x8d, 0x8f) else 2)
                if high in (0x8d, 0x8f):
                    self.plain(pc + 2)
                pc = dest
            elif op >> 12 == 0xa:
                dest = (pc + 4 + signed(op & 4095, 12) * 2) & 0xffffffff
                self.plain(pc + 2)
                pc = dest
            else:
                self.plain(pc)
                pc += 2
        raise ValueError("Instruction budget exceeded")

    def plain(self, pc):
        op = self.read(pc, 2)
        n, m = (op >> 8) & 15, (op >> 4) & 15
        r = self.r
        if op & 0xf00f == 0x0006:  # MOV.L Rm,@(R0,Rn)
            addr = (r[0] + r[n]) & 0xffffffff
            self.write(addr, 4, r[m])
            self.stores.append((pc, addr, 4, r[m]))
        elif op & 0xf00f == 0x3008:  # SUB
            r[n] = (r[n] - r[m]) & 0xffffffff
        elif op & 0xf00f == 0x3003:  # CMP/GE
            self.t = signed(r[n], 32) >= signed(r[m], 32)
        elif op & 0xf00f == 0x3007:  # CMP/GT
            self.t = signed(r[n], 32) > signed(r[m], 32)
        elif op & 0xf0ff == 0x4011:  # CMP/PZ
            self.t = signed(r[n], 32) >= 0
        elif op & 0xf0ff == 0x4000:  # SHLL
            self.t = bool(r[n] & 0x80000000)
            r[n] = (r[n] << 1) & 0xffffffff
        elif op & 0xf00f == 0x2008:  # TST
            self.t = (r[n] & r[m]) == 0
        else:
            super().plain(pc)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("ram", type=Path)
    parser.add_argument("--native-library", type=Path)
    args = parser.parse_args()
    dm, ram = args.dm.read_bytes(), args.ram.read_bytes()
    if (hashlib.sha256(dm).hexdigest() != DM_HASH or
            hashlib.sha256(ram).hexdigest() != RAM_HASH or len(ram) != 0x100000):
        raise ValueError("Input identity mismatch")
    start, stop = 0x060899bc, 0x06089a42
    if ram[start-BASE:stop-BASE] != dm[start-CODE:stop-CODE]:
        raise ValueError("Context initializer code differs")
    if ram[0x06089968-BASE:start-BASE] != dm[0x06089968-CODE:start-CODE]:
        raise ValueError("Context finalization code differs")
    if ram[0x06089e32-BASE:0x06089e8e-BASE] != dm[0x06089e32-CODE:0x06089e8e-CODE]:
        raise ValueError("Depth endpoint code differs")
    if ram[0x06089078-BASE:0x060890dc-BASE] != dm[0x06089078-CODE:0x060890dc-CODE]:
        raise ValueError("Depth initializer code differs")
    native = None
    if args.native_library:
        library = ctypes.CDLL(str(args.native_library.resolve()))
        native = library.nexus_v1_scene_context_initialize
        native.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int]
        native.restype = ctypes.c_int
        endpoints = library.nexus_v1_scene_depth_store_endpoints
        endpoints.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int] + [ctypes.c_int32] * 4
        endpoints.restype = ctypes.c_int
        node_endpoints = library.nexus_v1_scene_depth_store_node_endpoints
        node_endpoints.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int]
        node_endpoints.restype = ctypes.c_int
        finalize = library.nexus_v1_scene_context_finalize
        finalize.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int]
        finalize.restype = ctypes.c_int
        begin = library.nexus_v1_scene_depth_begin
        begin.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int]
        begin.restype = ctypes.c_int
    verify_begin(ram, begin if native else None)
    verify_endpoints(ram, endpoints if native else None, node_endpoints if native else None)
    verify_finalize(ram, finalize if native else None)
    # Change only the live depth inputs. All other fields come from the capture.
    for low, high, base in ((-450677, -65433, 5), (0, 0, 0),
                            (-100, 100, 31), (-2147483648, -1, 0)):
        machine = ContextMachine(ram)
        for addr, value in ((0x060970c8, low), (0x060970cc, high), (0x060970d8, base)):
            machine.write(addr, 4, value)
        machine.r[7], machine.r[14] = 0x060970c0, 0x060970c4
        machine.r[13], machine.r[4] = 0x060970c8, 0x060970cc
        machine.run(start, {stop})
        expected = bytearray(ram)
        for addr, value in ((0x060970c8, low), (0x060970cc, high), (0x060970d8, base)):
            expected[addr-BASE:addr-BASE+4] = (value & 0xffffffff).to_bytes(4, "big")
        for pc, addr, width, value in machine.stores:
            expected[addr-BASE:addr-BASE+width] = value.to_bytes(width, "big")
        span = ((high - low) << 1) & 0xffffffff
        count = 0
        while not span & 0x80000000 and count < 32:
            span = (span << 1) & 0xffffffff
            count += 1
        shift = max(0, base + 17 - count)
        if int.from_bytes(expected[0x970dc:0x970e0], "big") != shift:
            raise ValueError("Depth shift differs from SH-2")
        if native:
            seed = bytearray(ram)
            for addr, value in ((0x060970c8, low), (0x060970cc, high), (0x060970d8, base)):
                seed[addr-BASE:addr-BASE+4] = (value & 0xffffffff).to_bytes(4, "big")
            dest = ctypes.create_string_buffer(bytes(seed), len(seed))
            if not native(dest, len(seed), 1) or dest.raw != expected:
                raise ValueError("Native context differs from SH-2")
    print("PASS: renderer context stores and depth shifts match retail SH-2")


def verify_endpoints(ram, native, node_native):
    start, stop = 0x06089e32, 0x06089e8e
    # Replay the untouched retail snapshot before exercising signed edge cases.
    # The caller loads the two lower words at 06089E2E and 06089E30.
    machine = ContextMachine(ram)
    machine.r[12], machine.r[13] = 0x06096924, 0x06096954
    machine.r[4] = machine.read(machine.r[13] + 12, 4)
    machine.r[5] = machine.read(machine.r[12] + 12, 4)
    machine.run(start, {stop})
    expected = bytearray(ram)
    for pc, addr, width, value in machine.stores:
        expected[addr-BASE:addr-BASE+width] = value.to_bytes(width, "big")
    words = [int.from_bytes(ram[offset:offset+4], "big", signed=True)
             for offset in (0x96930, 0x96960, 0x96934, 0x96964)]
    if (int.from_bytes(expected[0x970c0:0x970c4], "big", signed=True),
            int.from_bytes(expected[0x970c4:0x970c8], "big", signed=True)) != (
            min(words[:2]), max(words[2:])):
        raise ValueError("Retail snapshot endpoint selection differs from SH-2")
    if node_native:
        dest = ctypes.create_string_buffer(ram, len(ram))
        if not node_native(dest, len(ram), 1) or dest.raw != expected:
            raise ValueError("Native retail snapshot endpoint selection differs from SH-2")
    a = int.from_bytes(ram[0x970c8:0x970cc], "big", signed=True)
    b = int.from_bytes(ram[0x970cc:0x970d0], "big", signed=True)
    for lower_a, lower_b, upper_a, upper_b in (
            (a, b, b, a), (b, a, a, b), (0, 0, 0, 0),
            (-2147483648, 2147483647, -2147483648, 2147483647)):
        machine = ContextMachine(ram)
        machine.r[4], machine.r[5] = lower_a & 0xffffffff, lower_b & 0xffffffff
        machine.r[12], machine.r[13] = 0x06096924, 0x06096954
        machine.write(machine.r[12] + 12, 4, lower_b)
        machine.write(machine.r[13] + 12, 4, lower_a)
        machine.write(machine.r[12] + 16, 4, upper_a)
        machine.write(machine.r[13] + 16, 4, upper_b)
        seed = bytearray(ram)
        for addr, value in ((machine.r[12] + 12, lower_b), (machine.r[13] + 12, lower_a),
                            (machine.r[12] + 16, upper_a), (machine.r[13] + 16, upper_b)):
            seed[addr-BASE:addr-BASE+4] = (value & 0xffffffff).to_bytes(4, "big")
        machine.run(start, {stop})
        expected = bytearray(seed)
        for pc, addr, width, value in machine.stores:
            expected[addr-BASE:addr-BASE+width] = value.to_bytes(width, "big")
        if int.from_bytes(expected[0x970c0:0x970c4], "big", signed=True) != min(lower_a, lower_b) or \
                int.from_bytes(expected[0x970c4:0x970c8], "big", signed=True) != max(upper_a, upper_b):
            raise ValueError("Endpoint selection differs from SH-2")
        if native:
            dest = ctypes.create_string_buffer(bytes(seed), len(seed))
            if not native(dest, len(seed), 1, lower_a, lower_b, upper_a, upper_b) or dest.raw != expected:
                raise ValueError("Native endpoint selection differs from SH-2")
            dest = ctypes.create_string_buffer(bytes(seed), len(seed))
            if not node_native(dest, len(seed), 1) or dest.raw != expected:
                raise ValueError("Native node endpoint records differ from SH-2")
    print("PASS: signed depth endpoints match retail SH-2")


def verify_finalize(ram, native):
    start, stop = 0x06089968, 0x06089a42
    for low, high, base, override in ((-450677, -65433, 5, 0), (0, 0, 0, 0),
                                     (-100, 100, 31, 0), (-450677, -65433, 5, 1),
                                     (-100, 100, 31, 0xffffffff)):
        machine = ContextMachine(ram)
        seed = bytearray(ram)
        inputs = [(0x060970d4, override), (0x060970d8, base)]
        if override:
            inputs += [(0x060970b8, low), (0x060970bc, high),
                       (0x060970c0, 123), (0x060970c4, 456)]
        else:
            inputs += [(0x060970c0, low), (0x060970c4, high)]
        for addr, value in inputs:
            machine.write(addr, 4, value)
            seed[addr-BASE:addr-BASE+4] = (value & 0xffffffff).to_bytes(4, "big")
        machine.run(start, {stop})
        expected = bytearray(seed)
        for pc, addr, width, value in machine.stores:
            expected[addr-BASE:addr-BASE+width] = value.to_bytes(width, "big")
        if native:
            dest = ctypes.create_string_buffer(bytes(seed), len(seed))
            if not native(dest, len(seed), 1) or dest.raw != expected:
                raise ValueError("Native context finalization differs from SH-2")
            seed[0x970d8:0x970dc] = (32).to_bytes(4, "big")
            dest = ctypes.create_string_buffer(bytes(seed), len(seed))
            if native(dest, len(seed), 1) or dest.raw != seed:
                raise ValueError("Invalid depth base was not rejected atomically")
    print("PASS: context finalization and saved overrides match retail SH-2")


def verify_begin(ram, native):
    start, stop = 0x06089078, 0x060890dc
    for count in (0, 1, 2, 0x0200, 0x8000, 0xffff):
        machine = ContextMachine(ram)
        machine.r[7], machine.r[5], machine.r[4], machine.r[13] = (
            0x060951bc, 0x060970d0, 0x060970d8, 0x8000)
        machine.r[15] = 0x060ff000
        machine.write(0x060951bc, 4, count)
        seed = bytearray(ram)
        seed[0x951bc:0x951c0] = count.to_bytes(4, "big")
        machine.run(start, {stop})
        expected = bytearray(seed)
        for pc, addr, width, value in machine.stores:
            expected[addr-BASE:addr-BASE+width] = value.to_bytes(width, "big")
        if native:
            dest = ctypes.create_string_buffer(bytes(seed), len(seed))
            if not native(dest, len(seed), 1) or dest.raw != expected:
                raise ValueError(f"Native depth begin differs from SH-2 for {count:x}")
    print("PASS: depth accumulator initialization matches retail SH-2")


if __name__ == "__main__":
    main()
