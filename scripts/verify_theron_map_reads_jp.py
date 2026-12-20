#!/usr/bin/env python3
"""Compare bounded JP map reads with the authenticated original Track 02."""
import argparse
import hashlib
from pathlib import Path
import re
import sys

TRACK_SHA256 = "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb"
TRACK_BYTES = 8_102_640
MAX_TRACE_BYTES = 64 * 1024 * 1024
READ = re.compile(r"^pc=4fd4 bank=74 addr=([0-9a-f]{4}) val=([0-9a-f]{2}) ")
POINTS = ((5, 0), (5, 1), (5, 2))


def verify(track_path, trace_path):
    if track_path.stat().st_size != TRACK_BYTES:
        raise ValueError("unrecognized JP Track 02 length")
    track = track_path.read_bytes()
    if hashlib.sha256(track).hexdigest() != TRACK_SHA256:
        raise ValueError("unrecognized JP Track 02 hash")
    if trace_path.stat().st_size > MAX_TRACE_BYTES:
        raise ValueError("trace exceeds the size limit")

    expected = {}
    for x, y in POINTS:
        logical = 0x6B26 + x * 12 + y
        user = 0x29B26 + x * 12 + y
        sector, within = divmod(user, 2048)
        start = (225 + sector) * 2352
        header = track[start:start + 16]
        if (len(header) != 16 or header[0] != 0 or
                header[1:11] != b"\xff" * 10 or header[11] != 0 or header[15] != 1):
            raise ValueError("expected a MODE1 sector")
        expected[logical] = (x, y, user, track[start + 16 + within])

    counts = dict.fromkeys(expected, 0)
    with trace_path.open(encoding="ascii") as trace:
        for line in trace:
            match = READ.match(line)
            if not match:
                continue
            address, value = (int(field, 16) for field in match.groups())
            if address in expected:
                if value != expected[address][3]:
                    raise ValueError(f"source mismatch at {address:04x}")
                counts[address] += 1
    if not all(counts.values()):
        raise ValueError("one or more required native reads are missing")
    return [(x, y, address, user, value, counts[address])
            for address, (x, y, user, value) in expected.items()]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("track", type=Path, help="original raw JP Track 02 BIN")
    parser.add_argument("trace", type=Path, help="private PCE Fast CPU read trace")
    args = parser.parse_args()
    try:
        for x, y, address, user, value, hits in verify(args.track, args.trace):
            print(f"({x},{y}) bank=74 logical={address:04x} user={user:05x} "
                  f"value={value:02x} hits={hits}")
    except (OSError, UnicodeError, ValueError, IndexError) as exc:
        print(f"FAIL: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
