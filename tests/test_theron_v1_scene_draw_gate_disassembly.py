#!/usr/bin/env python3
"""Verify the bounded draw-gate paths against private original Track 02 BINs."""
import hashlib
import os
from pathlib import Path

EDITIONS = (
    ("JP", "FIRESTAFF_THERON_TRACK02_JP_RAW", "b7afb338ad31be1025b53f9aff12d73a",
     0x81800, 0xcc9a, 0xcd3f, 0x45dd, 0x2efb, 0x2df9, 0x50af),
    ("US", "FIRESTAFF_THERON_TRACK02_RAW", "f23601102138f87c33025877767ebf76",
     0x82000, 0xccad, 0xcd52, 0x45e3, 0x2efc, 0x2dfa, 0x50b4),
)


def verify(path, edition):
    name, _, md5, base, entry, dispatch, far_call, mode, busy, next_call = edition
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != md5:
        raise ValueError(f"{name}: unexpected Track 02 identity")

    def check(pc, expected, bank=0x6a):
        start = base + (bank - 0x68) * 8192 + (pc & 8191)
        actual = bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                       for i in range(start, start + len(expected)))
        if actual != expected:
            raise ValueError(f"{name}: unexpected instruction span at {pc:04x}")

    def word(value):
        return bytes((value & 255, value >> 8))

    # Fixed-bank startup increments the mode around the far call to CB9A/CBAD.
    cold_pc = 0x41f4 if name == "JP" else 0x41f7
    check(cold_pc, bytes.fromhex("a2 00 86 40 a0 00 84 41 ee") + word(mode)
          + b"\x62\x20" + word(far_call) + word(0x4000 | ((0xcb9a if name == "JP" else 0xcbad) & 8191))
          + b"\x9c" + word(mode), 0x68)
    # Entry: LDA mode, BNE local dispatch, LDX $BA, JSR $C002, RTS,
    # LDA #$A0, JSR dispatch, RTS.
    check(entry, b"\xad" + word(mode) + bytes.fromhex("d0 06 a6 ba 20 02 c0 60 a9 a0 20")
          + word(dispatch) + b"\x60")
    # The bank wrapper's inline $03 precedes STA $BB.
    wrapper = 0x453a if name == "JP" else 0x4540
    check(dispatch, b"\x20" + word(wrapper) + bytes.fromhex(
        "03 85 bb a5 da 38 e9 01 85 ba a5 bb c9 a2 d0 3a 20 00 c0 9c") + word(busy))
    # Branch target is STZ busy, followed by LDX $40, LDY $41,
    # LDA $3F, JSR regional scene lookup.
    clear = dispatch + 0x4d
    check(clear, b"\x9c" + word(busy) + bytes.fromhex("a6 40 a4 41 a5 3f 20")
          + word(next_call))
    # The $03 wrapper saves A/Y and obtains the inline bank selector.
    check(wrapper, bytes.fromhex("85 d8 84 d9 68 18 69 01 85 d4"), 0x68)


def main():
    count = 0
    for edition in EDITIONS:
        path = os.environ.get(edition[1])
        if path:
            verify(path, edition)
            print(f"PASS: {edition[0]} original scene draw gate")
            count += 1
    if not count:
        print("SKIP: private Theron Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
