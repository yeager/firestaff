#!/usr/bin/env python3
"""Exercise the native pair model with values from a pinned Ymir WRAM capture."""

import argparse
import ctypes as c
import hashlib
from pathlib import Path
import struct

HIGH_HASH = "8028c4bda7b150ee75212c7c11965029df1a89c411f498f7a354dfded748c44f"
LOW_HASH = "b163c66f0768718cdfe54e85b87525523a2c30235eab1a4194910ea4ee7c20e3"


class Pair(c.Structure):
    _fields_ = [("item", c.c_int16), ("data", c.c_uint16)]


class Result(c.Structure):
    _fields_ = [("slot", Pair), ("staged", Pair), ("effects", c.c_int * 4),
                ("effect_count", c.c_uint), ("handled", c.c_int)]


def checked(path, digest):
    data = path.read_bytes()
    if len(data) != 0x100000 or hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f"Unexpected WRAM capture: {path}")
    return data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("high", type=Path)
    parser.add_argument("low", type=Path)
    parser.add_argument("library", type=Path)
    args = parser.parse_args()
    high = checked(args.high, HIGH_HASH)
    low = checked(args.low, LOW_HASH)
    lib = c.CDLL(str(args.library.resolve()))
    run = lib.nexus_v1_inventory_pair_transaction
    run.argtypes = [c.c_uint, Pair, Pair, c.c_uint8, c.c_uint32, c.POINTER(Result)]
    run.restype = c.c_int

    table = struct.unpack_from(">I", high, 0x64610)[0]
    pairs = [struct.unpack_from(">hH", high, 0x7fba0 + 0x110 + 4 * slot)
             for slot in range(7)]
    count = 0
    for slot, target in enumerate(pairs):
        r = Result()
        assert run(slot, Pair(-1, 0), Pair(*target), 0, 0, c.byref(r))
        assert (r.slot.item, r.slot.data) == (-1, target[1])
        assert bool(r.handled) == (target[0] >= 0)
        expected = [0, 2, 3] if target[0] >= 0 else [0]
        assert list(r.effects[:r.effect_count]) == expected
        count += 1
    for incoming, data in pairs:
        if incoming < 0:
            continue
        address = table - 0x200000 + 40 * incoming + 2
        if not 0 <= address < len(low):
            raise ValueError("Item metadata pointer outside captured low WRAM")
        compatibility = low[address]
        for slot, target in enumerate(pairs):
            mask = struct.unpack_from(">I", high, 0x48874 + 4 * slot)[0]
            r = Result()
            if not run(slot, Pair(incoming, data), Pair(*target),
                       compatibility, mask, c.byref(r)):
                raise AssertionError("Valid captured pair rejected")
            accepted = slot <= 1 or bool(compatibility & mask)
            if accepted:
                expected = [0, 1] + ([2] if target[0] >= 0 else []) + [3]
                assert (r.slot.item, r.slot.data) == (incoming, data)
            else:
                expected = [2]
                assert (r.slot.item, r.slot.data) == target
            assert bool(r.handled) == accepted
            assert (r.staged.item, r.staged.data) == (-1, 0)
            assert list(r.effects[:r.effect_count]) == expected
            count += 1
    assert count > 0
    print(f"Captured-value hypothetical transactions checked: {count}")


if __name__ == "__main__":
    main()
