#!/usr/bin/env python3
"""Compare collision retry parameters with the captured SH-2 instructions.

Capstone and an authentic high-WRAM capture are required for this optional
source check. The interpreter supports only the instructions in the retry
parameter block and its fixed-point multiply helper.
"""

import argparse
import ctypes as C
import hashlib
import re
from pathlib import Path

from capstone import Cs, CS_ARCH_SH, CS_MODE_SH4, CS_MODE_BIG_ENDIAN

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("wram", type=Path)
parser.add_argument("library", type=Path)
args = parser.parse_args()
b = args.wram.read_bytes()
if (
    hashlib.sha256(b).hexdigest()
    != "343fe9d7cc597aa6011943cd191d0a16970e15831e833101933afea7286a73d7"
):
    raise ValueError("Unexpected high-WRAM capture")
cs = Cs(CS_ARCH_SH, CS_MODE_SH4 | CS_MODE_BIG_ENDIAN)
code = {}
for start, end in ((0x18D94, 0x18DD6), (0x873B0, 0x873C2)):
    for ins in cs.disasm(b[start:end], 0x6000000 + start):
        code[ins.address] = (ins.mnemonic, ins.op_str)


def signed(v, bits=32):
    v &= (1 << bits) - 1
    return v - (1 << bits) if v & (1 << (bits - 1)) else v


def run(angle, heading, offset, scale):
    mem = bytearray(b)
    base = 0x6000000
    actor = 0x60F0000

    def rd(a, n):
        i = a - base
        if not 0 <= i <= len(mem) - n:
            raise Exception(("read", hex(a)))
        return int.from_bytes(mem[i : i + n], "big")

    def wr(a, n, v):
        i = a - base
        if not 0 <= i <= len(mem) - n:
            raise Exception(("write", hex(a)))
        mem[i : i + n] = (v & ((1 << (8 * n)) - 1)).to_bytes(n, "big")

    wr(actor + 16, 2, heading)
    wr(actor + 18, 2, offset)
    r = [0] * 16
    r[13] = (angle << 16) | 0x12
    r[14] = actor
    r[10] = scale & 0xFFFFFFFF
    r[15] = 0x60EFF00
    mach = macl = pr = t = 0
    pc = 0x6018D94
    pending = None

    def reg(s):
        return int(s[1:])

    def value(s):
        if re.fullmatch(r"r\d+", s):
            return r[reg(s)]
        if s.startswith("#"):
            return int(s[1:], 0) & 0xFFFFFFFF
        raise Exception(("value", s))

    def addr(s):
        if s.startswith("@("):
            d, rr = s[2:-1].split(",")
            return (int(d, 0) + r[reg(rr)]) & 0xFFFFFFFF
        return r[reg(s[1:].rstrip("+"))]

    for _ in range(120):
        if pc == 0x6018DD6:
            return r[13] & 0xFFFF, r[5]
        if pc not in code:
            raise Exception(("pc", hex(pc)))
        op, ss = code[pc]
        a = re.split(r",(?![^()]*\))", ss) if ss else []
        old = pending
        pending = None
        if op in ("mov", "mov.l", "mov.w", "mov.b"):
            s, d = a
            n = {"mov": 0, "mov.l": 4, "mov.w": 2, "mov.b": 1}[op]
            if d.startswith("@"):
                if d == "@-r15":
                    r[15] = (r[15] - n) & 0xFFFFFFFF
                    dst = r[15]
                else:
                    dst = addr(d)
                wr(dst, n, value(s))
            else:
                if s.startswith("@"):
                    v = rd(addr(s), n)
                    if n < 4:
                        v = signed(v, n * 8)
                    if s.endswith("+"):
                        r[reg(s[1:-1])] = (r[reg(s[1:-1])] + n) & 0xFFFFFFFF
                elif s.startswith("0x"):
                    v = rd(int(s, 0), n)
                    if n == 2:
                        v = signed(v, 16)
                else:
                    v = value(s)
                r[reg(d)] = v & 0xFFFFFFFF
        elif op in ("shlr16", "shll16"):
            j = reg(a[0])
            r[j] = ((r[j] >> 16) if op == "shlr16" else (r[j] << 16)) & 0xFFFFFFFF
        elif op in ("exts.w", "extu.w"):
            s, d = a
            r[reg(d)] = (
                signed(value(s), 16) if op == "exts.w" else value(s) & 65535
            ) & 0xFFFFFFFF
        elif op in ("shll", "shll2", "shll8"):
            j = reg(a[0])
            r[j] = (r[j] << {"shll": 1, "shll2": 2, "shll8": 8}[op]) & 0xFFFFFFFF
        elif op in ("sub", "add", "neg", "or"):
            s, d = a
            j = reg(d)
            v = value(s)
            r[j] = (
                {
                    "sub": lambda: r[j] - v,
                    "add": lambda: r[j] + v,
                    "neg": lambda: -v,
                    "or": lambda: r[j] | v,
                }[op]()
            ) & 0xFFFFFFFF
        elif op == "cmp/pz":
            t = int(signed(value(a[0])) >= 0)
        elif op == "cmp/gt":
            t = int(signed(value(a[1])) > signed(value(a[0])))
        elif op == "tst":
            t = int((value(a[0]) & value(a[1])) == 0)
        elif op in ("bt", "bf"):
            if t == (1 if op == "bt" else 0):
                pc = int(a[0], 0)
                continue
        elif op == "bra":
            pending = int(a[0], 0)
        elif op == "jsr":
            pr = pc + 4
            pending = value(a[0][1:])
        elif op == "rts":
            pending = pr
        elif op == "sts":
            s, d = a
            r[reg(d)] = {"mach": mach, "macl": macl}[s]
        elif op == "lds":
            s, d = a
            v = value(s)
            if d == "mach":
                mach = v
            elif d == "macl":
                macl = v
            else:
                raise Exception(d)
        elif op == "dmuls.l":
            v = signed(value(a[0])) * signed(value(a[1]))
            mach = (v >> 32) & 0xFFFFFFFF
            macl = v & 0xFFFFFFFF
        elif op == "xtrct":
            s, d = a
            r[reg(d)] = ((value(s) << 16) | (value(d) >> 16)) & 0xFFFFFFFF
        else:
            raise Exception((hex(pc), op, ss))
        pc = old if old is not None else pc + 2
    raise Exception("timeout")


lib = C.CDLL(str(args.library.resolve()))
f = lib.nexus_v1_saturn_collision_retry_parameters
f.argtypes = [
    C.c_uint32,
    C.c_uint8,
    C.c_uint16,
    C.c_uint16,
    C.c_int32,
    C.POINTER(C.c_uint16),
    C.POINTER(C.c_int32),
]
f.restype = C.c_int


def native(a, h, o, s):
    angle = C.c_uint16()
    scale = C.c_int32()
    assert f((a << 16) | 0x12, 0, h, o, signed(s), C.byref(angle), C.byref(scale))
    return angle.value, scale.value & 0xFFFFFFFF


angles = sorted(
    set(range(0, 65536, 257))
    | {0x3FFF, 0x4000, 0x4001, 0x7FFF, 0x8000, 0xBFFF, 0xC000, 0xC001}
)
for a in angles:
    for h in (0, 0x3543, 0x8000, 0xC043):
        for o in (0, 0x24, 0xFFFF):
            for s in (0x400, 0x800, 0x10000, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF):
                got = run(a, h, o, s)
                want = native(a, h, o, s)
                if got != want:
                    raise Exception((hex(a), hex(h), hex(o), hex(s), got, want))
print("Verified source retry parameter cases:", len(angles) * 4 * 3 * 6)
