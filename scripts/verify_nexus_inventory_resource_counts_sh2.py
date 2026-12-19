#!/usr/bin/env python3
"""Compare bounded SH-2 resource-count updates with the native pure subset.

Execute the retail helper until its epilogue. Stub the notification at
06023cd8 and reject categories requiring external resource operations.
The capture supplies actual metadata and initial counter bytes. Multipliers
are hypothetical clear/write calls, not recorded inventory events.
"""
import argparse
import ctypes as C
import hashlib
from pathlib import Path

DM_HASH = "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124"
HIGH_HASH = "8028c4bda7b150ee75212c7c11965029df1a89c411f498f7a354dfded748c44f"
BASE, META, CTX, STACK = 0x06010000, 0x0604abc8, 0x11000000, 0x12000000
U32 = 0xffffffff


class Counts(C.Structure):
    _fields_ = [("bytes", (C.c_uint8 * 3) * 7), ("category7", C.c_uint32)]


def checked(path, digest):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f"Unverified input {path}")
    return data


def signed(v, bits):
    v &= (1 << bits) - 1
    return v - (1 << bits) if v & (1 << (bits - 1)) else v


def execute(dm, high, item, multiplier):
    # Sparse memory is restricted to the helper's stack, context and metadata.
    mem = {}
    def store(a, n, v):
        if not (STACK - 128 <= a <= STACK and a+n <= STACK+4 or
                CTX <= a and a+n <= CTX+128):
            raise ValueError(f"Unmapped write {a:08x}")
        for i in range(n):
            mem[a+i] = (v >> (8*(n-1-i))) & 255
    def load(a, n):
        if META <= a and a+n <= META+0x10000:
            off = a-0x06000000
            return int.from_bytes(high[off:off+n], "big")
        if BASE <= a and a+n <= BASE+len(dm):
            return int.from_bytes(dm[a-BASE:a-BASE+n], "big")
        try:
            return int.from_bytes(bytes(mem[a+i] for i in range(n)), "big")
        except KeyError:
            raise ValueError(f"Unmapped read {a:08x}") from None
    for i in range(128):
        store(CTX+i, 1, high[0x64610+i])
    store(STACK, 4, multiplier)
    r = [0]*16
    r[4], r[6], r[7], r[15] = CTX, item & U32, multiplier & U32, STACK
    pc, pr, macl, t = 0x06036f70, 0, 0, False
    notifications = []
    def step(p):
        nonlocal pr, macl, t
        op = load(p, 2)
        n, m, imm = (op >> 8) & 15, (op >> 4) & 15, op & 255
        top = op >> 12
        if op == 0x0009: pass
        elif top == 0xe: r[n] = signed(imm, 8)
        elif top == 7: r[n] += signed(imm, 8)
        elif op & 0xf00f == 0x6003: r[n] = r[m]
        elif op & 0xf00f == 0x6000: r[n] = signed(load(r[m], 1), 8)
        elif op & 0xf00f == 0x6001: r[n] = signed(load(r[m], 2), 16)
        elif op & 0xf00f == 0x6002: r[n] = load(r[m], 4)
        elif op & 0xf00f == 0x600c: r[n] = r[m] & 255
        elif op & 0xf00f == 0x600f: r[n] = signed(r[m], 16)
        elif op & 0xf00f == 0x2006:
            r[n] -= 4; store(r[n], 4, r[m])
        elif op & 0xf00f == 0x2000: store(r[n], 1, r[m])
        elif op & 0xf00f == 0x2002: store(r[n], 4, r[m])
        elif op & 0xf00f == 0x200b: r[n] |= r[m]
        elif op & 0xf00f == 0x2008: t = (r[n] & r[m]) == 0
        elif op & 0xf00f == 0x300c: r[n] += r[m]
        elif op & 0xf00f == 0x3003: t = signed(r[n], 32) >= signed(r[m], 32)
        elif op & 0xf00f == 0x2009: r[n] &= r[m]
        elif op & 0xf00f == 0x0007: macl = (r[n]*r[m]) & U32
        elif op & 0xf00f == 0x000f: raise ValueError("Unexpected MAC instruction")
        elif op & 0xf0ff == 0x4000:
            t = bool(r[n] & 0x80000000); r[n] <<= 1
        elif op & 0xf0ff == 0x4008: r[n] <<= 2
        elif op & 0xf0ff == 0x4021:
            t = bool(r[n] & 1); r[n] = signed(r[n], 32) >> 1
        elif op & 0xf0ff == 0x4011: t = signed(r[n], 32) >= 0
        elif op & 0xf0ff == 0x001a: r[n] = macl
        elif op & 0xf0ff == 0x0012: r[n] = macl
        elif op == 0x4f12:
            r[15] -= 4; store(r[15], 4, macl)
        elif op == 0x4f22:
            r[15] -= 4; store(r[15], 4, pr)
        elif op & 0xff00 == 0x8800: t = r[0] == (signed(imm, 8) & U32)
        elif top == 0xd: r[n] = load(((p+4) & ~3)+imm*4, 4)
        elif top == 9: r[n] = signed(load(p+4+imm*2, 2), 16)
        elif top == 5: r[n] = load(r[m]+(op & 15)*4, 4)
        elif top == 1: store(r[n]+(op & 15)*4, 4, r[m])
        elif top == 8 and n == 0: store(r[m]+(op & 15), 1, r[0])
        elif top == 8 and n == 4: r[0] = signed(load(r[m]+(op & 15), 1), 8)
        elif top == 8 and n == 5: r[0] = signed(load(r[m]+(op & 15)*2, 2), 16)
        elif top == 8 and n == 1: store(r[m]+(op & 15)*2, 2, r[0])
        else: raise ValueError(f"Unsupported instruction {op:04x} at {p:08x}")
        r[:] = [v & U32 for v in r]
    for _ in range(500):
        if pc == 0x06037022:
            raw = bytes(load(CTX+90+i, 1) for i in range(21))
            return raw, load(CTX+20, 4), notifications
        op = load(pc, 2)
        if op >> 12 == 0xa:
            dest = pc+4+signed(op, 12)*2
            step(pc+2); pc = dest
        elif op & 0xf0ff == 0x400b:
            dest = r[(op >> 8) & 15]; pr = pc+4
            step(pc+2)
            if dest != 0x06023cd8:
                raise ValueError(f"External category operation {dest:08x}")
            notifications.append((r[4], r[5], r[6], r[7]))
            # Notification is modeled as preserving registers and memory.
            pc = pr
        elif op >> 8 in (0x89, 0x8b, 0x8d, 0x8f):
            kind = op >> 8
            take = t if kind in (0x89, 0x8d) else not t
            dest = pc+4+signed(op, 8)*2
            if kind in (0x8d, 0x8f):
                step(pc+2); pc = dest if take else pc+4
            else: pc = dest if take else pc+2
        else:
            try: step(pc)
            except ValueError as e: raise ValueError(f"{pc:08x}: {e}") from e
            pc += 2
    raise ValueError("Instruction budget exceeded")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("high", type=Path)
    parser.add_argument("library", type=Path)
    args = parser.parse_args()
    dm, high = checked(args.dm, DM_HASH), checked(args.high, HIGH_HASH)
    run = C.CDLL(str(args.library.resolve())).nexus_v1_inventory_resource_counts_apply
    run.argtypes = [C.c_int16, C.POINTER(C.c_uint8), C.c_int32, C.POINTER(Counts)]
    run.restype = C.c_int
    tested = skipped = 0
    covered = set()
    # Inspect a bounded 256-entry window of the captured metadata. These are
    # byte-level probes, including entries not present in the observed slots.
    # This window does not assert the complete retail item-table length.
    for item in range(256):
        metadata = high[0x4abc8+2*item:0x4abc8+2*item+2]
        if any((v >> 4) > 8 and (v & 15) != 5 for v in metadata):
            skipped += 1
            continue
        covered.update((v >> 4) - 1 for v in metadata
                       if 1 <= (v >> 4) <= 8 and (v & 15) != 5)
        for multiplier in (-1, 1):
            raw, category7, notifications = execute(dm, high, item, multiplier)
            counts = Counts()
            C.memmove(C.addressof(counts), high[0x64610+90:0x64610+111], 21)
            counts.category7 = int.from_bytes(high[0x64610+20:0x64610+24], "big")
            md = (C.c_uint8*2)(*metadata)
            if not run(item, md, multiplier, C.byref(counts)):
                raise AssertionError(f"Native rejected item {item}")
            actual = bytes(counts.bytes)
            if actual != raw or counts.category7 != category7:
                raise AssertionError(f"Mismatch for item {item}, multiplier {multiplier}")
            expected_calls = sum(bool(v >> 4) and (v & 15) != 5 for v in metadata)
            if len(notifications) != expected_calls:
                raise AssertionError(f"Notification count differs for item {item}")
            tested += 1
    if covered != set(range(8)):
        raise AssertionError(f"Missing captured category coverage: {covered}")
    print(f"PASS: {tested} captured-metadata SH-2/native updates, {skipped} external items skipped")


if __name__ == "__main__":
    main()
