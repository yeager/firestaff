#!/usr/bin/env python3
"""Compare native JP font ordinals with the original System Card 3 routine."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys

from test_theron_v1_scene_jp_bios_glyph_source import bios_ordinal


def main():
    path = os.environ.get("FIRESTAFF_THERON_SYSCARD3_RAW")
    if len(sys.argv) != 2 or not path:
        print("An authenticated System Card 3 image is required")
        return 77
    with Path(path).open("rb") as source:
        card = source.read(262657)
    assert len(card) == 262656
    assert hashlib.md5(card).hexdigest() == "ff1a674273fe3540ccef576376407d1d"
    rom = card[512:]
    assert rom[0x60:0x63] == bytes.fromhex("4c24f1")
    assert rom[0x1124:0x1127] == bytes.fromhex("20e3f1")
    lines = subprocess.check_output(
        [sys.argv[1], "--dump-ordinals"], text=True).splitlines()
    assert len(lines) == 256 * 256
    seen = set()
    for pair, line in enumerate(lines):
        high, low = divmod(pair, 256)
        ordinal = None
        if 0x81 <= high <= 0x9f or 0xe0 <= high <= 0xef:
            ordinal = bios_ordinal(rom, high, low)
            if ordinal is not None and ordinal >= 3367:
                ordinal = None
        actual = int(line)
        assert actual == (-1 if ordinal is None else ordinal), (
            f"{high:02x}{low:02x}: native {actual}, BIOS {ordinal}")
        if ordinal is not None:
            seen.add(ordinal)
    assert seen == set(range(3367))
    print("PASS: 65536 pairs and 3367 glyph ordinals against System Card 3")
    return 0


if __name__ == "__main__":
    sys.exit(main())
