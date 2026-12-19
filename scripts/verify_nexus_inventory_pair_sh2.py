#!/usr/bin/env python3
"""Compare the bounded retail SH-2 inventory handler with the native pair model.

Helper bodies are stubbed at their call boundaries. This checks caller control
flow, pair values and helper order, excluding slot 7 and resource side effects.
Inputs come from the pinned stat-bars capture. Cross-products are hypothetical
transactions, not recorded input events.
"""
import argparse
import ctypes as C
import hashlib
from pathlib import Path
import struct

DM_HASH = "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124"
HIGH_HASH = "8028c4bda7b150ee75212c7c11965029df1a89c411f498f7a354dfded748c44f"
LOW_HASH = "b163c66f0768718cdfe54e85b87525523a2c30235eab1a4194910ea4ee7c20e3"
BASE = 0x06010000
STACK, CTX, SLOT, META, MASK = 0x10000000, 0x11000000, 0x12000000, 0x13000000, 0x14000000


class Pair(C.Structure):
    _fields_ = [("item", C.c_int16), ("data", C.c_uint16)]


class Result(C.Structure):
    _fields_ = [("slot", Pair), ("staged", Pair), ("effects", C.c_int * 4),
                ("effect_count", C.c_uint), ("handled", C.c_int)]


def checked(path, digest, size=None):
    data = path.read_bytes()
    if (size is not None and len(data) != size) or hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f"Unverified input {path}")
    return data


def signed(v, bits):
    return v - (1 << bits) if v & (1 << (bits - 1)) else v


def execute(dm, slot, incoming, target, compatibility, mask):
    if not 0 <= slot <= 6 or min(incoming[0], target[0]) < -1:
        raise ValueError("Unsupported slot or item")
    memory = {}
    def put(addr, size, value):
        for i in range(size):
            memory[addr + i] = (value >> (8 * (size - i - 1))) & 255
    def get(addr, size):
        if BASE <= addr and addr + size <= BASE + len(dm):
            return int.from_bytes(dm[addr-BASE:addr-BASE+size], "big")
        try:
            return int.from_bytes(bytes(memory[addr+i] for i in range(size)), "big")
        except KeyError:
            raise ValueError(f"Unmapped read {addr:08x} size {size}") from None
    def pair_at(addr):
        return signed(get(addr, 2), 16), get(addr+2, 2)
    def write_pair(addr, pair):
        put(addr, 2, pair[0]); put(addr+2, 2, pair[1])
    write_pair(SLOT, target)
    put(CTX+84, 4, 0)
    put(META, 4, META + 0x1000)
    put(META + 0x1000 + max(incoming[0], 0)*40 + 2, 1, compatibility)
    put(MASK+4*slot, 4, mask)
    # Override pointer literals only for these three data sources.
    # All executable instructions still come directly from the pinned binary.
    literals = {0x06036f20: CTX, 0x06036f28: META, 0x06036f2c: MASK}
    def read(addr, n):
        if addr in literals and n == 4:
            return literals[addr]
        return get(addr, n)
    regs = [0] * 16
    regs[4], regs[5], regs[15] = CTX, slot, STACK
    pc, pr, t = 0x06036e58, 0, False
    effects = []
    def step(p):
        nonlocal pr, t
        op = read(p, 2)
        n, m, imm = (op >> 8) & 15, (op >> 4) & 15, op & 255
        top = op >> 12
        if op == 0x0009: pass
        elif top == 0xe: regs[n] = signed(imm, 8)
        elif top == 0x7: regs[n] += signed(imm, 8)
        elif op & 0xf00f == 0x6003: regs[n] = regs[m]
        elif op & 0xf00f == 0x6001: regs[n] = signed(read(regs[m], 2), 16)
        elif op & 0xf00f == 0x6002: regs[n] = read(regs[m], 4)
        elif op & 0xf00f == 0x600c: regs[n] = regs[m] & 255
        elif op & 0xf00f == 0x2006:
            regs[n] -= 4; put(regs[n], 4, regs[m])
        elif op & 0xf00f == 0x2008: t = (regs[n] & regs[m]) == 0
        elif op & 0xf00f == 0x200b: regs[n] |= regs[m]
        elif op & 0xf00f == 0x300c: regs[n] += regs[m]
        elif op & 0xf00f == 0x3007: t = signed(regs[n] & 0xffffffff, 32) > signed(regs[m] & 0xffffffff, 32)
        elif op & 0xf0ff == 0x4011: t = signed(regs[n] & 0xffffffff, 32) >= 0
        elif op & 0xf0ff == 0x4008: regs[n] <<= 2
        elif op & 0xf0ff == 0x4000: regs[n] <<= 1
        elif op & 0xff00 == 0x8800: t = (regs[0] & 0xffffffff) == (signed(imm, 8) & 0xffffffff)
        elif top == 0xd: regs[n] = read(((p + 4) & ~3) + imm*4, 4)
        elif top == 0x9: regs[n] = signed(read(p+4+imm*2, 2), 16)
        elif top == 0x5: regs[n] = read(regs[m]+(op & 15)*4, 4)
        elif top == 0x8 and n == 4: regs[0] = signed(read(regs[m]+(op & 15), 1), 8)
        elif top == 0x8 and n == 5: regs[0] = signed(read(regs[m]+(op & 15)*2, 2), 16)
        elif op & 0xf00f == 0x000e: regs[n] = read(regs[0]+regs[m], 4)
        elif op & 0xf00f == 0x0006: put(regs[0]+regs[n], 4, regs[m])
        elif op == 0x4f22:
            regs[15] -= 4; put(regs[15], 4, pr)
        else:
            raise ValueError(f"Unsupported instruction {op:04x} at {p:08x}")
        regs[:] = [v & 0xffffffff for v in regs]
    local = STACK - 24
    def helper(dest):
        if dest == 0x06036b58:  # resolve context and ordinary slot
            if regs[4] != CTX or regs[5] != slot:
                raise ValueError("Unexpected resolver arguments")
            regs[0] = CTX
        elif dest == 0x06036a4c:  # initialize staged pair
            if regs[4] != CTX or regs[5] != slot:
                raise ValueError("Unexpected initializer arguments")
            write_pair(local, incoming)
        elif dest == 0x0603705c:  # clear target into caller's output
            out = get(regs[15], 4)
            if regs[4] != CTX or regs[5] != slot or out != local + 4:
                raise ValueError(f"Unexpected clear arguments {regs[4]:x} {regs[5]:x} {out:x} local {local:x}")
            effects.append(0)
            write_pair(out, pair_at(SLOT))
            put(SLOT, 2, -1)  # clear preserves the second word
        elif dest == 0x060371ac:  # write input and consume it
            if regs[4] != CTX or regs[5] != local or regs[6] != slot:
                raise ValueError("Unexpected write arguments")
            effects.append(1)
            write_pair(SLOT, pair_at(local))
            write_pair(local, (-1, 0))
        elif dest == 0x06036af0:  # stage pair into external held state
            if regs[4] not in (local, local + 4):
                raise ValueError("Unexpected stage arguments")
            effects.append(2)
            write_pair(regs[4], (-1, 0))
        else:
            raise ValueError(f"Unsupported helper {dest:08x}")
        return pr
    for _ in range(500):
        op = read(pc, 2)
        if pc == 0x06036f64:
            return (regs[0] & 0xffffffff, pair_at(SLOT), pair_at(local), effects + ([3] if get(CTX+84, 4) & 0x1000 else []))
        if op >> 12 in (0xa, 0xb):
            dest = pc + 4 + signed(op & 4095, 12)*2
            call = op >> 12 == 0xb
            if call: pr = pc + 4
            step(pc+2)
            if call: dest = helper(dest)
            pc = dest
        elif op & 0xf0ff == 0x400b:
            dest = regs[(op >> 8) & 15]; pr = pc+4
            step(pc+2); pc = helper(dest)
        elif op >> 8 in (0x89, 0x8b, 0x8d, 0x8f):
            kind = op >> 8
            take = t if kind in (0x89, 0x8d) else not t
            dest = pc+4+signed(op & 255, 8)*2
            if kind in (0x8d, 0x8f):
                step(pc+2); pc = dest if take else pc+4
            else:
                pc = dest if take else pc+2
        else:
            try: step(pc)
            except ValueError as e: raise ValueError(f"{pc:08x}: {e}") from e
            pc += 2
    raise ValueError("Instruction budget exceeded")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm", type=Path)
    parser.add_argument("high", type=Path)
    parser.add_argument("low", type=Path)
    parser.add_argument("library", type=Path)
    args = parser.parse_args()
    dm = checked(args.dm, DM_HASH)
    high = checked(args.high, HIGH_HASH, 0x100000)
    low = checked(args.low, LOW_HASH, 0x100000)
    run = C.CDLL(str(args.library.resolve())).nexus_v1_inventory_pair_transaction
    run.argtypes = [C.c_uint, Pair, Pair, C.c_uint8, C.c_uint32, C.POINTER(Result)]
    run.restype = C.c_int
    pairs = [struct.unpack_from(">hH", high, 0x7fba0 + 0x110 + 4*i)
             for i in range(7)]
    table = struct.unpack_from(">I", high, 0x64610)[0]
    count = 0
    for incoming in pairs:
        compatibility = 0
        if incoming[0] >= 0:
            addr = table - 0x200000 + 40*incoming[0] + 2
            if not 0 <= addr < len(low):
                raise ValueError("Unmapped captured item metadata")
            compatibility = low[addr]
        for slot, target in enumerate(pairs):
            mask = struct.unpack_from(">I", high, 0x48874 + 4*slot)[0]
            actual = execute(dm, slot, incoming, target, compatibility, mask)
            result = Result()
            if not run(slot, Pair(*incoming), Pair(*target), compatibility, mask, C.byref(result)):
                raise AssertionError("Native model rejected captured values")
            expected = (result.handled, (result.slot.item, result.slot.data),
                        (result.staged.item, result.staged.data),
                        list(result.effects[:result.effect_count]))
            if actual != expected:
                raise AssertionError(f"slot {slot} incoming {incoming} target {target}: "
                                     f"SH2 {actual} != native {expected}")
            count += 1
    print(f"PASS: {count} captured-value SH-2/native hypothetical transactions")


if __name__ == "__main__":
    main()
