#!/usr/bin/env python3
"""Verify the JP scene case 1 selection comparison and selected-byte store."""
import hashlib
import os
from pathlib import Path
import sys


def main():
    path = os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW")
    if not path:
        print("SKIP: private JP Track 02 is not staged")
        return 77
    raw = Path(path).read_bytes()
    if (len(raw) % 2352 or hashlib.sha256(raw).hexdigest() !=
            "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb"):
        raise ValueError("Unexpected JP Track 02 identity")
    payload = b"".join(raw[i + 16:i + 2064] for i in range(0, len(raw), 2352))
    windows = (
        # Initial command gate, then banked call to $6B:CE17.
        (0x6d, 0xd51a, "ae1c2ed00d38e974aae4dab00520dd45176e"),
        # Store caller X, check slot state and nonzero HP.
        (0x6b, 0xce17, "203a450386bbbd73293008bd77291d7b29d00160"),
        # Successful selection updates the counter and selected byte.
        (0x6b, 0xce4b, "ee2229a5bb1a8d1c2e"),
        # Bank $68: LDX $8B; INX; CPX $2E1C; BNE; LDA #$08
        (0x68, 0x4e61, "a68be8ec1c2ed002a908"),
    )
    for bank, address, text in windows:
        offset = 0x81800 + (bank - 0x68) * 0x2000 + (address & 0x1fff)
        expected = bytes.fromhex(text)
        if payload[offset:offset + len(expected)] != expected:
            raise ValueError(f"Unexpected JP bank {bank:02x} address {address:04x}")
    print("PASS: authentic JP selected-byte store and scene comparison")
    return 0


if __name__ == "__main__":
    sys.exit(main())
