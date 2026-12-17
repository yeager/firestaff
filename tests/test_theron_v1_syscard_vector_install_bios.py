#!/usr/bin/env python3
"""Verify the private System Card source windows for the vector installer."""
import hashlib
import os
from pathlib import Path


def main():
    path = os.environ.get("FIRESTAFF_THERON_SYSCARD3_RAW")
    if not path:
        print("SKIP: private System Card 3 firmware not staged")
        return 77
    data = Path(path).read_bytes()
    if len(data) != 262656 or hashlib.sha256(data).hexdigest() != (
        "df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1"
    ):
        raise ValueError("Unexpected System Card 3 identity")
    for start, end, digest in (
        (0xe05d, 0xe060, "8f60a08c8ee375b33688f1195c285efacf76cf55ae443cf2f4fea295e4509656"),
        (0xf034, 0xf053, "8c76f184febb69397e4ba1e76b6f5014b921222eadb78153ee724a2c4cd37429"),
    ):
        window = data[512 + start - 0xe000:512 + end - 0xe000]
        if hashlib.sha256(window).hexdigest() != digest:
            raise ValueError(f"Unexpected System Card routine at {start:04x}")
    print("PASS: authentic System Card vector installation source")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
