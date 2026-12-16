#!/usr/bin/env python3
"""Compare the C projection to execution of the original BIOS $F1E3 routine."""
import os
import subprocess
import sys
from pathlib import Path


def game_entry(track):
    # $71:A144..A176 in the authenticated raw JP track.
    start = 0x81800 + 9 * 8192 + 0x144
    return bytes(track[(n // 2048) * 2352 + 16 + n % 2048]
                 for n in range(start, start + 0x33))


def game_route(code, first, second, flag):
    # Execute the game branch itself, stopping at $A172 or $A177.
    pc, a, x = 0xa144, (first if first < 128 else second), (0 if first < 128 else first)
    zero, carry = False, 0
    for _ in range(40):
        if pc == 0xa172:
            return None
        if pc == 0xa177:
            return x, a
        op = code[pc - 0xa144]
        pc += 1
        if op == 0x0f:  # BBR0 $A3
            zp, delta = code[pc - 0xa144:pc - 0xa144 + 2]
            assert zp == 0xa3
            pc += 2
            if not flag & 1:
                pc += delta if delta < 128 else delta - 256
        elif op in (0xd0, 0x80):
            delta = code[pc - 0xa144]
            pc += 1
            if op == 0x80 or not zero:
                pc += delta if delta < 128 else delta - 256
        elif op == 0x18:
            carry = 0
        elif op in (0xe0, 0xc9, 0xa9, 0xa2, 0x69):
            v = code[pc - 0xa144]
            pc += 1
            if op == 0xe0:
                zero, carry = x == v, int(x >= v)
            elif op == 0xc9:
                zero, carry = a == v, int(a >= v)
            elif op == 0xa9:
                a, zero = v, v == 0
            elif op == 0xa2:
                x, zero = v, v == 0
            else:
                n = a + v + carry
                a, carry = n & 255, int(n > 255)
                zero = a == 0
        else:
            raise AssertionError(f"unexpected game opcode {op:02x} at {pc-1:04x}")
    raise AssertionError("game entry instruction bound exceeded")


def bios_ordinal(rom, high, low):
    # Execute only the opcodes used by $F1E3–$F27D. C, Z and N are
    # sufficient here. The ROM supplies both instructions and row table.
    mem = bytearray(65536)
    mem[0xe000:] = rom[:8192]
    mem[0xf8], mem[0xf9] = low, high
    pc, a, y, carry, zero, negative = 0xf1e3, 0, 0, 0, False, False

    def flags(value):
        nonlocal zero, negative
        value &= 255
        zero, negative = value == 0, bool(value & 128)
        return value

    for _ in range(150):
        op = mem[pc]
        pc += 1
        if op == 0x60:  # RTS
            return None if carry else mem[0xf8] | mem[0xf9] << 8
        if op in (0x90, 0xb0, 0xf0, 0x80):
            displacement = mem[pc]
            pc += 1
            if (op == 0x90 and not carry or op == 0xb0 and carry or
                    op == 0xf0 and zero or op == 0x80):
                pc += displacement if displacement < 128 else displacement - 256
        elif op == 0x18:
            carry = 0
        elif op == 0x38:
            carry = 1
        elif op == 0x0a:
            carry, a = a >> 7, flags(a << 1)
        elif op == 0x1a:
            a = flags(a + 1)
        elif op == 0xa8:
            y = flags(a)
        elif op in (0xa5, 0x85, 0xe6, 0xc9, 0xe9, 0x69):
            v = mem[pc]
            pc += 1
            if op == 0xa5:
                a = flags(mem[v])
            elif op == 0x85:
                mem[v] = a
            elif op == 0xe6:
                mem[v] = flags(mem[v] + 1)
            elif op == 0xc9:
                carry = int(a >= v)
                flags(a - v)
            elif op == 0xe9:
                n = a - v - (1 - carry)
                carry, a = int(n >= 0), flags(n)
            else:
                n = a + v + carry
                carry, a = int(n > 255), flags(n)
        elif op in (0x79, 0xb9):
            address = mem[pc] | mem[pc + 1] << 8
            pc += 2
            v = mem[(address + y) & 65535]
            if op == 0xb9:
                a = flags(v)
            else:
                n = a + v + carry
                carry, a = int(n > 255), flags(n)
        else:
            raise AssertionError(f"unexpected opcode {op:02x} at {pc-1:04x}")
    raise AssertionError("BIOS instruction bound exceeded")


def main():
    if len(sys.argv) == 3 and sys.argv[1] == "--media":
        paths = [os.environ.get(name) for name in (
            "FIRESTAFF_THERON_TRACK02_JP_RAW", "FIRESTAFF_THERON_TRACK02_JP_ISO",
            "THERON_SYSTEM_CARD")]
        if not all(paths):
            print("JP BIN, ISO and System Card are required")
            return 77
        executable, track_bin, track_iso, firmware = [sys.argv[2], *paths]
    elif len(sys.argv) == 5:
        executable, track_bin, track_iso, firmware = sys.argv[1:]
    else:
        return 77
    card = Path(firmware).read_bytes()
    assert len(card) == 262656
    rom = card[512:]
    assert rom[0x60:0x63] == bytes.fromhex("4c24f1")
    assert rom[0x1124:0x1127] == bytes.fromhex("20e3f1")
    output = subprocess.check_output(
        [executable, track_bin, track_iso, firmware, "--dump"], text=True)
    entry = game_entry(Path(track_bin).read_bytes())
    count = 0
    for line in output.splitlines():
        code, flag, actual = line.split()
        first, second, flag = int(code[:2], 16), int(code[2:], 16), int(flag)
        route = game_route(entry, first, second, flag)
        if route is None:
            ordinal = None
        else:
            high, low = route
            ordinal = (bios_ordinal(rom, high, low) if
                       0x81 <= high <= 0x9f or 0xe0 <= high <= 0xef else None)
        offset = None if ordinal is None else 0x10000 + 32 * ordinal
        expected = ("-" if offset is None or offset + 32 > len(rom)
                    else rom[offset:offset + 32].hex())
        assert actual == expected, f"{code}: {actual} != {expected}"
        count += 1
    assert count == 2 * (128 - 32 + 128 * 256)
    print(f"PASS: {count} JP character inputs against original BIOS instructions")
    return 0


if __name__ == "__main__":
    sys.exit(main())
