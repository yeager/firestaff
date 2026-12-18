#!/usr/bin/env python3
"""Compare the initial collision rejection with captured SH-2 instructions.

Capstone and the authenticated high-WRAM capture are required. Generated
inputs exercise the original instructions and are not game assets.
"""

import argparse
import ctypes
import hashlib
import random
import re
from pathlib import Path

from capstone import Cs, CS_ARCH_SH, CS_MODE_SH4, CS_MODE_BIG_ENDIAN


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("wram", type=Path)
    parser.add_argument("library", type=Path)
    args = parser.parse_args()
    raw = args.wram.read_bytes()
    if hashlib.sha256(raw).hexdigest() != (
        "343fe9d7cc597aa6011943cd191d0a16970e15831e833101933afea7286a73d7"
    ):
        raise ValueError("Unexpected high-WRAM capture")
    cs = Cs(CS_ARCH_SH, CS_MODE_SH4 | CS_MODE_BIG_ENDIAN)
    code = {}
    for start, end in ((0x1947C, 0x194A0), (0x1950A, 0x19528)):
        for ins in cs.disasm(raw[start:end], 0x6000000 + start):
            code[ins.address] = (ins.mnemonic, ins.op_str)

    def source(cell, destination, origin):
        memory = cell + destination + origin
        bases = (0x1000, 0x1008, 0x1018)
        r = [0] * 16
        r[0], r[13], r[14] = bases
        t, pc = 0, 0x601947C

        def value(operand):
            if operand.startswith("#"):
                return int(operand[1:], 0) & 0xFFFFFFFF
            return r[int(operand[1:])]

        def read(operand, size):
            match = re.fullmatch(r"@\((\d+),r(\d+)\)", operand)
            address = (r[int(match[2])] + int(match[1])) if match else value(operand[1:])
            offset = address - bases[0]
            if not 0 <= offset <= len(memory) - size:
                raise ValueError("Unexpected source memory read")
            result = int.from_bytes(memory[offset:offset + size], "big", signed=True)
            return result & 0xFFFFFFFF

        for _ in range(40):
            if pc in (0x60194A0, 0x6019528, 0x6019594):
                return 0
            op, operands = code[pc]
            # Memory operands contain an internal comma.
            a = re.split(r",(?![^()]*\))", operands) if operands else []
            if op in ("mov.b", "mov.w"):
                r[int(a[1][1:])] = read(a[0], 1 if op == "mov.b" else 2)
            elif op == "mov":
                r[int(a[1][1:])] = value(a[0])
            elif op == "add":
                r[int(a[1][1:])] = (value(a[1]) + value(a[0])) & 0xFFFFFFFF
            elif op == "tst":
                t = int((value(a[0]) & value(a[1])) == 0)
            elif op == "cmp/eq":
                t = int(value(a[0]) == value(a[1]))
            elif op in ("bt", "bf"):
                if t == (op == "bt"):
                    pc = int(a[0], 0)
                    continue
            elif op == "bra" and int(a[0], 0) == 0x601973E:
                delay_op, delay_args = code[pc + 2]
                if delay_op != "mov" or delay_args != "#-1,r0":
                    raise ValueError("Unexpected source return delay")
                return 1
            else:
                raise ValueError(f"Unexpected instruction at {pc:x}: {op} {operands}")
            pc += 2
        raise ValueError("Source did not reach a decision")

    lib = ctypes.CDLL(str(args.library.resolve()))
    native = lib.nexus_v1_saturn_collision_cell_rejected
    native.argtypes = [ctypes.c_void_p, ctypes.c_size_t] * 3
    native.restype = ctypes.c_int
    rng = random.Random(1947)
    count = 0
    outcomes = [0, 0]
    for flag in range(256):
        for byte4 in (0, 1, 128, 255):
            for byte5 in (0, 1, 128, 255):
                for same in (False, True):
                    cell = bytearray(rng.randbytes(8))
                    destination = bytearray(rng.randbytes(16))
                    origin = bytearray(rng.randbytes(16))
                    cell[1], origin[4], origin[5] = flag, byte4, byte5
                    if same:
                        destination[:4] = origin[:4]
                    else:
                        destination[0] = origin[0] ^ 1
                    inputs = tuple(map(bytes, (cell, destination, origin)))
                    expected = source(*inputs)
                    actual = native(inputs[0], 8, inputs[1], 16, inputs[2], 16)
                    if actual != expected:
                        raise ValueError(f"Mismatch at case {count}")
                    outcomes[expected] += 1
                    count += 1
    print(f"Verified {count} source cases, outcomes {outcomes}")


if __name__ == "__main__":
    main()
