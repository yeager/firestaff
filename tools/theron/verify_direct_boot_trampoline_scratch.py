#!/usr/bin/env python3
"""Verify trampoline scratch in the paired authentic $4002 captures."""
import argparse
import hashlib
from pathlib import Path

from verify_direct_boot_ram_rbw import verify

ENTRY_SHA256 = {
    "JP": "d30307da21b3d8cf2d4ae2476a90ad3ce60f584f147c2968a9d8048bbe8e40e2",
    "US": "781645912065c1b8cb9b83798e0636a304e2f9c04597eb838318f3cb78dd4926",
}
OFFSETS = (0xb9, 0xba, 0xbb, 0xd6)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--region", choices=ENTRY_SHA256, required=True)
    parser.add_argument("--trace", type=Path, required=True)
    parser.add_argument("--entry-ram", type=Path, required=True)
    args = parser.parse_args()
    try:
        ram = args.entry_ram.read_bytes()
        verify(args.region, args.trace.read_text(encoding="ascii"), ram)
        if hashlib.sha256(ram).hexdigest() != ENTRY_SHA256[args.region]:
            raise ValueError("entry snapshot differs from the paired capture")
        if any(ram[offset] != 0 for offset in OFFSETS):
            raise ValueError("trampoline scratch differs from the paired capture")
    except (ValueError, OSError, UnicodeError) as error:
        parser.exit(1, str(error) + "\n")
    print(f"{args.region}: $20B9..$20BB and $20D6 are zero")


if __name__ == "__main__":
    main()
