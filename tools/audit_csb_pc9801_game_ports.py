#!/usr/bin/env python3
"""Find PC-9801 character-generator port evidence in original CSBGAME.

This is a byte-pattern diagnostic, not execution or a video-frame test.
The bounded LZ91 reader is shared with the existing numeric-data audit.
"""
import argparse
import hashlib
from pathlib import Path
import sys

from audit_dm1_pc34_sound_data import bounded_read, decode_lz91_module, MAX_PACKED

PACKED_SHA256 = "3c7c1cbe86af08dd23d628ac2e23c956369f96c357055949ace75b58de57889b"
MODULE_SHA256 = "f153caaa94b6ac8db4e7c76b8d9e2c8b9335d529281af66c26f2e70b1464bec3"


def find_port_groups(module):
    """Find ordered immediate port operations within a short byte window.

    The matches are only candidates until disassembled and traced.
    """
    matches = []
    start = 0
    while True:
        offset = module.find(bytes((0xe6, 0xa3)), start)
        if offset < 0:
            return matches
        start = offset + 2
        window = module[offset + 2:offset + 48]
        cursor = 0
        for operation in (bytes((0xe6, 0xa1)), bytes((0xe6, 0xa5)), bytes((0xe4, 0xa9))):
            found = window.find(operation, cursor)
            if found < 0:
                break
            cursor = found + len(operation)
        else:
            matches.append(offset)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", type=Path, required=True, help="locally extracted original CSBGAME")
    args = parser.parse_args()
    try:
        _, packed = bounded_read(args.game, MAX_PACKED)
        if hashlib.sha256(packed).hexdigest() != PACKED_SHA256:
            raise ValueError("Unexpected CSBGAME edition")
        module, _, _ = decode_lz91_module(packed)
        if hashlib.sha256(module).hexdigest() != MODULE_SHA256:
            raise ValueError("Unexpected decoded CSBGAME module")
        matches = find_port_groups(module)
        if len(matches) != 1:
            raise ValueError("Expected one character-generator port candidate")
        print(f"Decoded module: {len(module)} bytes")
        print(f"Character-generator port candidate at module offset {matches[0]:#x}")
        print("Static byte pattern only. No execution or video verification.")
        return 0
    except (OSError, ValueError) as exc:
        print(f"Audit failed: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
