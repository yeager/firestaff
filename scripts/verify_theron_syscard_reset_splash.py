#!/usr/bin/env python3
"""Offline-only System Card splash source verification. No firmware is distributed."""
import hashlib
import os
from pathlib import Path


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def main():
    path = os.environ.get("FIRESTAFF_THERON_SYSCARD3_RAW")
    if not path:
        print("SKIP: private System Card 3 firmware not staged")
        return 77
    raw = Path(path).read_bytes()
    if len(raw) != 262656 or sha256(raw) != (
            "df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1"):
        raise ValueError("Unexpected System Card 3 image")
    rom = raw[512:]
    # Bank 1 maps CPU $C000-$DFFF. The code at $CCBD-$CCF8 writes
    # 4096 words through VDC ports 2/3, then executes TIA $8000,$0002,$2000.
    # This verifies the bounded source and the bank $16 payload identity only.
    # It does not establish that the transferred pixels are unobservable.
    for lo, hi, digest in (
        (0x2cbd, 0x2cf9, "544b5bc50ac4fdd2b5600131426fb31463c96197e4425b33085e60032bfb9f3b"),
        (0x2c000, 0x2e000, "f6318015102f6982dbc4357cc492d213579c20f3112689d0195a8e62b2d5dbc8"),
    ):
        if sha256(rom[lo:hi]) != digest:
            raise ValueError(f"Unexpected ROM window {lo:05x}")
    if rom[0x2ceb:0x2cf2] != bytes.fromhex("e3 00 80 02 00 00 20"):
        raise ValueError("Unexpected TIA instruction")
    print("PASS: authentic bounded splash code and bank $16 payload identity")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
