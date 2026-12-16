#!/usr/bin/env python3
"""Check the System Card 3 control paths against private firmware."""
import hashlib
import os
from pathlib import Path


def main():
    path = os.environ.get("FIRESTAFF_THERON_SYSCARD3_RAW")
    if not path:
        print("SKIP: private System Card 3 firmware is not staged")
        return 77
    raw = Path(path).read_bytes()
    if hashlib.md5(raw).hexdigest() != "ff1a674273fe3540ccef576376407d1d":
        raise ValueError("Unexpected System Card 3 identity")

    def check(address, expected):
        start = 0x200 + (address & 0x1fff)
        expected = bytes.fromhex(expected)
        if raw[start:start + len(expected)] != expected:
            raise ValueError(f"Unexpected System Card instructions at {address:04x}")

    check(0xe018, "4c 94 ef")
    check(0xe01e, "4c bf ef")
    check(0xe02d, "4c 79 f3")
    check(0xef94, "a9 56 85 fa a9 22 85 fb 44 21 ad 56 22 c9 00 f0 02 62 60 20 ee f0 a9 da 8d 4c 22")
    check(0xefbf, "20 09 f3 20 ee f0 a9 dd 8d 4c 22 a9 0a 8d 4d 22 20 00 e9 c9 c8 d0 09 a9 0a 85 f8 64 f9 20 3b ea")
    check(0xea3b, "ad 00 18 29 f8 8d 7a 22 c9 c8 f0 06 c9 d8 f0 1c 80 ee ad 01 18 92 fa")
    check(0xf379, "29 0f 8d 0f 18 60")
    print("PASS: System Card 3 CD_PAUSE, CD_SUBQ and CD_FADE paths")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
