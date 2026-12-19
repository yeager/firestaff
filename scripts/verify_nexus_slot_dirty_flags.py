#!/usr/bin/env python3
"""Verify the bounded dirty-flag projection of Nexus SH-2 slot helpers.

This models only the context flag word. Resource release, counters, display
notifications and slot storage are caller-owned effects and are not executed.
"""
import argparse
import ctypes
import hashlib
from pathlib import Path


def dirty_flags(flags, slot_first_word, mode_or_index):
    """Project the flag stores for a nonempty slot in either helper.

    At 0603705c the third argument here is the slot index (R5).
    At 060371ac it is the release mode (R6). The helpers have different
    calling conventions. The first slot word is compared as a signed word
    against -1 before either path reaches the flag stores.
    """
    if not 0 <= flags <= 0xffffffff or not 0 <= slot_first_word <= 0xffff:
        raise ValueError("invalid flag or slot word")
    if slot_first_word == 0xffff:
        return flags
    if mode_or_index in (0, 1):
        flags |= 0x00100000
    return flags | 0x0200


def verify(dm):
    if hashlib.sha256(dm).hexdigest() != (
        "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124"
    ):
        raise ValueError("DM.BIN does not match the verified Japanese source")
    # DM.BIN offsets correspond to runtime addresses minus 06010000.
    # Check the literal values that determine the stores and context stride.
    def word(address):
        offset = address - 0x06010000
        return int.from_bytes(dm[offset:offset + 2], "big")

    def longword(address):
        return (word(address) << 16) | word(address + 2)

    for address, expected in {
        0x060371a0: 0x00100000,
        0x06037184: 0x00a1,
        0x06037186: 0x0200,
        0x060372e0: 0x00100000,
        0x060372c4: 0x0607fba0,
        0x060372d8: 0x06064610,
        0x060372bc: 0x00a1,
        0x060372c0: 0x0200,
    }.items():
        actual = longword(address) if expected > 0xffff else word(address)
        if actual != expected:
            raise ValueError(f"Unexpected literal at {address:08x}")
    # Instruction witnesses for sentinel branch, conditional OR and final OR.
    for address, expected in {
        0x0603709e: 0x88ff,
        0x060370a0: 0x8f0c,
        0x06037134: 0x02ce,
        0x06037136: 0x223b,
        0x0603713a: 0x0c26,
        0x0603714e: 0x02ce,
        0x06037152: 0x223b,
        0x06037154: 0x0c26,
        0x060371c2: 0x88ff,
        0x060371c4: 0x8d70,
        0x06037264: 0x02ce,
        0x06037266: 0x223b,
        0x0603726a: 0x0c26,
        0x0603727e: 0x02ce,
        0x06037282: 0x223b,
        0x06037284: 0x0c26,
    }.items():
        if word(address) != expected:
            raise ValueError(f"Unexpected instruction at {address:08x}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm_bin", type=Path)
    parser.add_argument("native_library", type=Path)
    args = parser.parse_args()
    verify(args.dm_bin.read_bytes())
    native = ctypes.CDLL(str(args.native_library.resolve())).nexus_v1_inventory_slot_dirty_flags
    native.argtypes = [ctypes.c_uint32, ctypes.c_int16, ctypes.c_uint]
    native.restype = ctypes.c_uint32
    # Arithmetic checks of the decoded bit operations, not game-state fixtures.
    for mode in range(8):
        for flags in (0, 0x80000001, 0xffffffff):
            assert dirty_flags(flags, 0xffff, mode) == flags
            expected = flags | 0x200 | (0x100000 if mode in (0, 1) else 0)
            assert dirty_flags(flags, 0, mode) == expected
            assert native(flags, -1, mode) == flags
            assert native(flags, 0, mode) == expected
    print("PASS: verified helper literals, instruction witnesses and flag projection")


if __name__ == "__main__":
    main()
