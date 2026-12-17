#!/usr/bin/env python3
"""Verify the bounded $4002..$4511 RAM read-before-write capture.

The capture is produced by instrument_theron_boot_rbw.py. No game or BIOS
payload is distributed. Offsets outside the observed read set remain unknown.
The canonical digest covers sorted (little-endian offset, value) pairs.
"""
import argparse
import hashlib
from pathlib import Path
import re

OFFSETS = frozenset([0, *range(0x10, 0x80), 0xe7, 0xf3, 0xf4, 0xf7, 0xf8, 0x242])
NONZERO = {0xe7: 0x80, 0xf3: 0x88, 0xf7: 0x02}
DIGESTS = {
    "US": "8b4b0773745262ecce510602733ef6a657a224481edd7677943e6d647b58079d",
    "JP": "8b4b0773745262ecce510602733ef6a657a224481edd7677943e6d647b58079d",
}
ROW = re.compile(r"offset=([0-9a-f]{4}) value=([0-9a-f]{2}) pc=([0-9a-f]{4}) physicalpc=([0-9a-f]{6})")

def verify(region, trace, ram):
    if len(ram) != 8192:
        raise ValueError("entry RAM must contain exactly 8192 bytes")
    values = {}
    for line in trace.splitlines():
        match = ROW.fullmatch(line)
        if not match:
            raise ValueError("invalid trace row: " + line)
        offset, value, pc, physical = (int(x, 16) for x in match.groups())
        if offset not in OFFSETS or offset in values or physical > 0x1fffff:
            raise ValueError("unexpected or repeated offset: " + hex(offset))
        if ram[offset] != value or value != NONZERO.get(offset, 0):
            raise ValueError(f"entry value mismatch at {offset:04x}")
        values[offset] = value
    if values.keys() != OFFSETS:
        raise ValueError("missing observed offsets")
    canonical = b"".join(i.to_bytes(2, "little") + bytes([values[i]]) for i in sorted(values))
    digest = hashlib.sha256(canonical).hexdigest()
    if digest != DIGESTS[region]:
        raise ValueError("canonical digest mismatch")
    return digest

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--region", choices=DIGESTS, required=True)
    parser.add_argument("--trace", type=Path, required=True)
    parser.add_argument("--entry-ram", type=Path, required=True)
    args = parser.parse_args()
    try:
        digest = verify(args.region, args.trace.read_text(encoding="ascii"), args.entry_ram.read_bytes())
    except (ValueError, OSError, UnicodeError) as error:
        parser.exit(1, str(error) + "\n")
    print(f"{args.region}: {len(OFFSETS)} observed offsets, SHA-256 {digest}")

if __name__ == "__main__":
    main()
