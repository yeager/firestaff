#!/usr/bin/env python3
"""Compare native angle responses with the captured SH-2 instructions.

Capstone and the authenticated high-WRAM capture are required. Generated
inputs exercise the source instructions only and are not game assets.
"""

import argparse
import ctypes
import hashlib
import random
import re
from pathlib import Path

from capstone import Cs, CS_ARCH_SH, CS_MODE_SH4, CS_MODE_BIG_ENDIAN

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("wram", type=Path)
parser.add_argument("library", type=Path)
args = parser.parse_args()
raw = args.wram.read_bytes()
if (
    hashlib.sha256(raw).hexdigest()
    != "343fe9d7cc597aa6011943cd191d0a16970e15831e833101933afea7286a73d7"
):
    raise ValueError("Unexpected high-WRAM capture")
cs = Cs(CS_ARCH_SH, CS_MODE_SH4 | CS_MODE_BIG_ENDIAN)
code = {}
for pc in list(range(0x19262, 0x19418, 2)) + list(range(0x17BAC, 0x17BC8, 2)):
    ins = list(cs.disasm(raw[pc : pc + 2], 0x6000000 + pc))
    if ins:
        code[0x6000000 + pc] = (ins[0].mnemonic, ins[0].op_str)


def signed(v, b=32):
    v &= (1 << b) - 1
    return v - (1 << b) if v & (1 << (b - 1)) else v


def run(results, stack):
    mask = sum(1 << i for i, v in enumerate(results) if v != -1)
    if not mask:
        raise ValueError("zero mask")
    mem = {}
    base = 0x60FFE70

    def read(a, n):
        v = 0
        for i in range(n):
            x = a + i
            if x in mem:
                b = mem[x]
            elif 0x6000000 <= x < 0x6100000:
                b = raw[x - 0x6000000]
            else:
                raise Exception(("read", hex(x)))
            v = (v << 8) | b
        return v

    def write(a, n, v):
        if not base - 256 <= a <= base + 256 - n:
            raise Exception(("write", hex(a)))
        for i in range(n):
            mem[a + i] = (v >> (8 * (n - 1 - i))) & 255

    for i, v in enumerate(stack):
        mem[base + i] = v
    r = [0] * 16
    r[9] = base + 24
    r[11] = 0x1555
    r[12] = mask
    r[13] = base + 36
    r[15] = base
    t = 0
    pc = 0x6019262
    pending = None
    pr = 0

    def rv(s):
        if re.fullmatch(r"r\d+", s):
            return r[int(s[1:])]
        if s.startswith("#"):
            return int(s[1:], 0) & 0xFFFFFFFF
        raise Exception(("val", s))

    def addr(s):
        if s.startswith("@("):
            d, reg = s[2:-1].split(",")
            return (
                (rv(d) + rv(reg)) & 0xFFFFFFFF
                if d.startswith("r")
                else (int(d, 0) + rv(reg)) & 0xFFFFFFFF
            )
        return rv(s[1:])

    for _ in range(400):
        if pc == 0x6019416:
            return r[14]
        op, ss = code[pc]
        a = re.split(r",(?![^()]*\))", ss) if ss else []
        old = pending
        pending = None
        if op in ("mov", "mov.w", "mov.l", "mov.b"):
            s, d = a
            n = {"mov": 0, "mov.w": 2, "mov.l": 4, "mov.b": 1}[op]
            if d.startswith("@"):
                if d == "@-r15":
                    r[15] = (r[15] - n) & 0xFFFFFFFF
                    write(r[15], n, rv(s))
                else:
                    write(addr(d), n, rv(s))
            else:
                if s.startswith("@"):
                    v = read(addr(s.rstrip("+")), n)
                    if s.endswith("+"):
                        r[int(s[2:-1])] = (r[int(s[2:-1])] + n) & 0xFFFFFFFF
                    v = signed(v, n * 8) if n < 4 else v
                elif s.startswith("0x"):
                    v = read(int(s, 0), n)
                    v = signed(v, n * 8) if n < 4 else v
                else:
                    v = rv(s)
                r[int(d[1:])] = v & 0xFFFFFFFF
        elif op == "neg":
            r[int(a[1][1:])] = (-rv(a[0])) & 0xFFFFFFFF
        elif op == "cmp/pz":
            t = int(signed(rv(a[0])) >= 0)
        elif op == "cmp/gt":
            t = int(signed(rv(a[1])) > signed(rv(a[0])))
        elif op in ("add", "sub", "or"):
            s, d = a
            j = int(d[1:])
            v = rv(s)
            r[j] = (
                {
                    "add": lambda: r[j] + v,
                    "sub": lambda: r[j] - v,
                    "or": lambda: r[j] | v,
                }[op]()
            ) & 0xFFFFFFFF
        elif op == "exts.w":
            r[int(a[1][1:])] = signed(rv(a[0]), 16) & 0xFFFFFFFF
        elif op == "shll16":
            j = int(a[0][1:])
            r[j] = (r[j] << 16) & 0xFFFFFFFF
        elif op == "cmp/eq":
            t = int(rv(a[0]) == rv(a[1]))
        elif op == "cmp/ge":
            t = int(signed(rv(a[1])) >= signed(rv(a[0])))
        elif op in ("bt", "bf", "bt/s", "bf/s"):
            take = t == (1 if op.startswith("bt") else 0)
            if op.endswith("/s"):
                pending = int(a[0], 0) if take else pc + 4
            elif take:
                pc = int(a[0], 0)
                continue
        elif op == "bra":
            pending = int(a[0], 0)
        elif op == "jsr":
            pr = pc + 4
            pending = rv(a[0][1:])
        elif op == "rts":
            pending = pr
        elif op == "nop":
            pass
        else:
            raise Exception(("op", hex(pc), op, ss))
        pc += 2
        if old is not None:
            pc = old
    raise Exception("timeout")


lib = ctypes.CDLL(str(args.library.resolve()))
response = lib.nexus_v1_saturn_collision_angle_response
word = ctypes.c_uint16
response.argtypes = [
    ctypes.c_uint,
    word,
    ctypes.POINTER(word),
    ctypes.POINTER(word),
    ctypes.c_size_t,
    word,
    ctypes.POINTER(ctypes.c_uint32),
]
response.restype = ctypes.c_int
rng = random.Random(938)
cases = 0
for mask in (1, 2, 3, 8, 16, 24):
    for _ in range(5000):
        angle = rng.randrange(65536)
        hits = [rng.randrange(65535) if mask & (1 << i) else 65535 for i in range(5)]
        secondary = [rng.choice([65535, 0, rng.randrange(65535)]) for _ in range(5)]
        scratch = rng.choice([65535, 0, rng.randrange(65535)])
        stack = bytearray(48)
        stack[20:22] = angle.to_bytes(2, "big")
        for i in range(5):
            stack[24 + 2 * i : 26 + 2 * i] = secondary[i].to_bytes(2, "big")
            stack[36 + 2 * i : 38 + 2 * i] = hits[i].to_bytes(2, "big")
        stack[34:36] = scratch.to_bytes(2, "big")
        expected = run([-1 if x == 65535 else x for x in hits], stack)
        actual = ctypes.c_uint32()
        if (
            response(
                mask,
                angle,
                (word * 5)(*hits),
                (word * 5)(*secondary),
                5,
                scratch,
                ctypes.byref(actual),
            )
            != 1
            or actual.value != expected
        ):
            raise ValueError(f"Source response mismatch for mask {mask:#x}")
        cases += 1
print(f"Verified {cases} source angle responses")
