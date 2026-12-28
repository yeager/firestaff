#!/usr/bin/env python3
"""Check static JP Track 02 pose-copy candidates without assigning runtime meaning."""
import hashlib
from pathlib import Path
import sys


def main():
    if len(sys.argv) != 2:
        raise SystemExit('usage: analyze_theron_jp_pose_copy_candidates.py TQJP02.bin')
    raw = Path(sys.argv[1]).read_bytes()
    if len(raw) != 8102640 or hashlib.sha256(raw).hexdigest() != 'd076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb':
        raise SystemExit('unrecognized JP Track 02')
    ud = b''.join(raw[i + 16:i + 2064] for i in range(0, len(raw), 2352))
    # These are offsets in the complete MODE1 user-data projection.
    candidates = {
        bytes.fromhex('73322040200200'): [0x8c514 + n * 0x40000 for n in range(7)],
        bytes.fromhex('73b42040200200'): [base + n * 0x40000 for n in range(7)
                                         for base in (0x8d9fc, 0x8daaf, 0x8db60)],
    }
    for needle, expected in candidates.items():
        found = []
        pos = 0
        while True:
            pos = ud.find(needle, pos)
            if pos < 0:
                break
            found.append(pos)
            pos += 1
        if found != expected:
            raise SystemExit(f'candidate offsets differ for {needle.hex()}')
        print(needle.hex(), ' '.join(hex(offset) for offset in found))
    print('Static byte matches only; runtime mapping and pose ownership remain unverified.')


if __name__ == '__main__':
    main()
