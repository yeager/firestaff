#!/usr/bin/env python3
"""Compare terrain normals with execution of the captured SH-2 routine.

Requires Capstone and a built Nexus test bridge. All game inputs stay local.
The interpreter implements only instructions used by 06088e3c and 06088f70.
"""

import argparse
import ctypes as C
import hashlib
import re
import struct
from pathlib import Path
from capstone import Cs, CS_ARCH_SH, CS_MODE_SH4, CS_MODE_BIG_ENDIAN

ram = bytearray(0x200000)
base = 0x06000000
cs = Cs(CS_ARCH_SH, CS_MODE_SH4 | CS_MODE_BIG_ENDIAN)
code = {}


def signed(n):
    return (n + 0x80000000) % 0x100000000 - 0x80000000


def read(a):
    off = a - base
    if not 0 <= off <= len(ram) - 4:
        raise ValueError(hex(a))
    return int.from_bytes(ram[off : off + 4], "big")


def write(a, v):
    off = a - base
    if not 0 <= off <= len(ram) - 4:
        raise ValueError(hex(a))
    ram[off : off + 4] = (v & 0xFFFFFFFF).to_bytes(4, "big")


def run(vertices):
    regs = [0] * 16
    regs[4] = 0x80000
    regs[5] = base + 0x100000
    regs[6] = regs[5] + 12
    regs[7] = regs[6] + 12
    regs[15] = base + 0x1F0000
    out = base + 0x100100
    write(regs[15], out)
    for i, v in enumerate(vertices):
        for j, x in enumerate(v):
            write(regs[5] + 12 * i + 4 * j, x)
    pc = base + 0x88E3C
    pr = 0
    mach = macl = 0
    t = 0
    pending = None

    def reg(s):
        return int(s[1:])

    def val(s):
        if re.fullmatch(r"r\d+", s):
            return regs[reg(s)]
        if s.startswith("#"):
            return int(s[1:], 0) & 0xFFFFFFFF
        raise ValueError(s)

    def addr(s):
        if s.startswith("@("):
            d, r = s[2:-1].split(",")
            return (int(d, 0) + regs[reg(r)]) & 0xFFFFFFFF
        return regs[reg(s[1:].rstrip("+"))]

    for step in range(1000):
        if pc == 0:
            return [signed(read(out + 4 * i)) for i in range(3)]
        op, ss = code[pc]
        args = re.split(r",(?![^()]*\))", ss) if ss else []
        old = pending
        pending = None
        if op in ("mov", "mov.l"):
            src, dst = args
            if dst.startswith("@"):
                if dst == "@-r15":
                    regs[15] = (regs[15] - 4) & 0xFFFFFFFF
                write(regs[15] if dst == "@-r15" else addr(dst), val(src))
            elif src.startswith("@"):
                regs[reg(dst)] = read(addr(src))
                if src.endswith("+"):
                    regs[reg(src[1:-1])] += 4
            elif src.startswith("0x"):
                regs[reg(dst)] = read(int(src, 0))
            else:
                regs[reg(dst)] = val(src)
        elif op in ("sts.l", "lds.l"):
            src, dst = args
            if op == "sts.l":
                regs[15] -= 4
                write(regs[15], {"pr": pr, "mach": mach, "macl": macl}[src])
            else:
                x = read(regs[15])
                regs[15] += 4
                if dst == "pr":
                    pr = x
                elif dst == "mach":
                    mach = x
                elif dst == "macl":
                    macl = x
        elif op == "sts":
            regs[reg(args[1])] = {"mach": mach, "macl": macl}[args[0]]
        elif op == "dmuls.l":
            x = signed(val(args[0])) * signed(val(args[1]))
            mach = (x >> 32) & 0xFFFFFFFF
            macl = x & 0xFFFFFFFF
        elif op == "mul.l":
            macl = (val(args[0]) * val(args[1])) & 0xFFFFFFFF
        elif op == "xtrct":
            a, b = map(reg, args)
            regs[b] = ((regs[a] << 16) | (regs[b] >> 16)) & 0xFFFFFFFF
        elif op in ("add", "sub", "xor", "or", "and"):
            a = val(args[0])
            i = reg(args[1])
            b = regs[i]
            regs[i] = {
                "add": lambda: b + a,
                "sub": lambda: b - a,
                "xor": lambda: b ^ a,
                "or": lambda: b | a,
                "and": lambda: b & a,
            }[op]() & 0xFFFFFFFF
        elif op == "neg":
            regs[reg(args[1])] = (-val(args[0])) & 0xFFFFFFFF
        elif op in ("cmp/pz", "cmp/pl"):
            t = int(signed(val(args[0])) >= (0 if op == "cmp/pz" else 1))
        elif op == "cmp/ge":
            t = int(signed(val(args[1])) >= signed(val(args[0])))
        elif op == "tst":
            t = int((val(args[0]) & val(args[1])) == 0)
        elif op == "dt":
            i = reg(args[0])
            regs[i] = (regs[i] - 1) & 0xFFFFFFFF
            t = int(regs[i] == 0)
        elif op in ("shlr", "shlr2", "shll", "shll2", "shar"):
            i = reg(args[0])
            v = regs[i]
            regs[i] = (
                {
                    "shlr": lambda: v >> 1,
                    "shlr2": lambda: v >> 2,
                    "shll": lambda: v << 1,
                    "shll2": lambda: v << 2,
                    "shar": lambda: signed(v) >> 1,
                }[op]()
            ) & 0xFFFFFFFF
        elif op in ("bt", "bf", "bt/s", "bf/s", "bra"):
            take = op == "bra" or (t == 1 if op.startswith("bt") else t == 0)
            if "/s" in op or op == "bra":
                pending = int(args[0], 0) if take else pc + 4
            elif take:
                pc = int(args[0], 0) - 2
        elif op == "jsr":
            pr = pc + 4
            pending = val(args[0][1:])
        elif op == "rts":
            pending = pr
        elif op == "nop":
            pass
        else:
            raise ValueError((hex(pc), op, ss))
        pc = old if old is not None else pc + 2
    raise ValueError("timeout")


class Vertex(C.Structure):
    _fields_ = [(name, C.c_int32) for name in ("x", "y", "z")]


class Face(C.Structure):
    _fields_ = [("vertex", C.c_uint16 * 4), ("normal", C.c_int32 * 3)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ram", type=Path)
    parser.add_argument("dgn", type=Path)
    parser.add_argument("bridge", type=Path)
    args = parser.parse_args()
    captured = args.ram.read_bytes()
    if hashlib.sha256(captured).hexdigest() != (
        "f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39"
    ):
        raise ValueError("Unexpected captured RAM hash")
    data = args.dgn.read_bytes()
    digest = hashlib.sha256(data).hexdigest()
    if digest not in {
        "b359a89ffa344439b6d0d15de223f3211caa7725b13dfdb4461b579c48f06723",
        "59e8145166cfa3350f09c23141aad7ff5641c4d49b96eff1d898193646aa589e",
    }:
        raise ValueError("Unexpected level hash")
    ram[: len(captured)] = captured
    for start, end in [(0x88E3C, 0x88F6C), (0x88F70, 0x88FCC)]:
        for instruction in cs.disasm(bytes(ram[start:end]), base + start):
            code[instruction.address] = instruction.mnemonic, instruction.op_str
    start = struct.unpack_from(">H", data, 12)[0] * 2048
    grid = start + struct.unpack_from(">I", data, start + 0x14)[0]
    lib = C.CDLL(str(args.bridge.resolve()))
    geometry = lib.nexus_v1_grid_geometry
    geometry.argtypes = [
        C.c_void_p,
        C.c_size_t,
        C.c_uint32,
        C.c_uint32,
        C.c_uint32,
        C.c_uint32,
        C.POINTER(Vertex),
        C.c_size_t,
        C.POINTER(Face),
        C.c_size_t,
    ]
    count = 0
    for z in range(63):
        for x in range(63):
            if not data[grid + 8 * (z * 64 + x) + 1] & 0x20:
                continue
            vertices, faces = (Vertex * 4)(), (Face * 1)()
            if not geometry(data, len(data), x, z, 1, 1, vertices, 4, faces, 1):
                raise ValueError(f"Geometry rejected at {(x, z)}")
            points = [
                tuple(getattr(v, axis) for axis in ("x", "y", "z"))
                for v in vertices[:3]
            ]
            expected = run(points)
            if list(faces[0].normal) != expected:
                raise ValueError(
                    f"Normal mismatch at {(x, z)}: {list(faces[0].normal)} != {expected}"
                )
            count += 1
    if not count:
        raise ValueError("No stepped cells found")
    print(f"PASS: {count} source terrain normals match SH-2 execution")


if __name__ == "__main__":
    main()
