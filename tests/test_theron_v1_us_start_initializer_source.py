#!/usr/bin/env python3
"""Verify the bounded US initializer projection against private original media."""
import hashlib
import os
from pathlib import Path


def main():
    path = os.environ.get("FIRESTAFF_THERON_TRACK02_RAW")
    if not path:
        print("SKIP: authenticated US Track 02 not staged")
        return 77
    raw = Path(path).read_bytes()
    if hashlib.md5(raw).hexdigest() != "f23601102138f87c33025877767ebf76" or len(raw) % 2352:
        raise ValueError("Unexpected US Track 02 identity")
    ud = b"".join(raw[i + 16:i + 2064] for i in range(0, len(raw), 2352))

    def code(pc, length):
        return ud[0x82000 + pc:0x82000 + pc + length]

    def word(b):
        return int.from_bytes(b, "little")

    init = bytes.fromhex("a901853fa2008640a0008441")
    for bank in range(7):
        assert ud[0x821f3 + bank * 0x40000:0x821ff + bank * 0x40000] == init
    assert code(0xc203, 4) == bytes.fromhex("a90285b3")
    assert code(0xc249, 3) == bytes.fromhex("4c32c3")
    assert code(0xc25d, 3) == bytes.fromhex("209353")
    assert code(0xc27a, 3) == bytes.fromhex("20a653")
    assert code(0xc2af, 7) == bytes.fromhex("73b42040200200")
    assert code(0xc2c6, 3) == bytes.fromhex("20ab53")
    assert code(0xc2ca, 3) == bytes.fromhex("20b253")
    assert code(0xc2d5, 3) == bytes.fromhex("20e345")
    assert code(0xc2da, 1) == bytes.fromhex("80")
    displacement = int.from_bytes(code(0xc2db, 1), "little", signed=True)
    assert 0xc2dc + displacement == 0xc328
    assert code(0xc32c, 3) == bytes.fromhex("4c46c4")
    assert code(0xc32f, 3) == bytes.fromhex("4c35c4")
    assert code(0xc443, 3) == bytes.fromhex("4c3bc2")

    base = 225 * 2048
    assert list(ud[base + 0x2a0f1:base + 0x2a0f9]) == [5, 18, 18, 12, 7, 12, 16, 11]
    assert ud[base + 0x2a2d7] == 0xb8
    assert ud[base + 0x2a2d7 + 2 * 7 + 3] == 0xb4
    assert word(ud[base + 0x2a831:base + 0x2a833]) == 0x0400
    doors = word(ud[base + 0x2a0f1 + 36:base + 0x2a0f1 + 38])
    record = base + 0x2ad0f + 4 * doors
    assert ud[record:record + 6] == bytes.fromhex("000862740000")
    print("PASS: US initializer, candidate teleporter route and authentic first pad")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
