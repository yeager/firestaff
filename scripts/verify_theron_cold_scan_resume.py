#!/usr/bin/env python3
"""Verify the bounded cold JP scan-resume observation from external captures."""
import argparse
import hashlib
import os
from pathlib import Path
import re
import sys

TRACE_SHA256 = "f02347137564e65139f380f4f02a0b4ae06499f38da94b3318bd94fd3e1c4862"
RAM_SHA256 = "2fb283013789fe57255b898d3a6f38624ec4f42a084ebae1c5bb4600e0082289"
HEADER = "source=mednafen-pce-fast-theron-scan-resume-v1"
ROW = re.compile(r"event frame=(\d+) seq=(\d+) pc=([0-9a-f]{4}) "
                 r"handle=([0-9a-f]{4}) xy=([0-9a-f]{2}),([0-9a-f]{2}) "
                 r"b9=([0-9a-f]{2}) ba=([0-9a-f]{2}) stack_y=([0-9a-f]{2})")


def verify(trace: bytes, ram: bytes) -> list[str]:
    if hashlib.sha256(trace).hexdigest() != TRACE_SHA256:
        raise ValueError("unexpected trace SHA256")
    if hashlib.sha256(ram).hexdigest() != RAM_SHA256:
        raise ValueError("unexpected slot RAM SHA256")
    lines = trace.decode("ascii").splitlines()
    if len(lines) != 5 or lines[0] != HEADER or len(ram) != 4 * 0xf0:
        raise ValueError("unexpected capture layout")
    rows = []
    for line in lines[1:]:
        match = ROW.fullmatch(line)
        if not match:
            raise ValueError("malformed event")
        frame, seq = map(int, match.groups()[:2])
        rows.append((frame, seq, *(int(v, 16) for v in match.groups()[2:])))
    for i, row in enumerate(rows):
        frame, seq, pc, handle, x, y, cursor, direction, saved_y = row
        if frame != 4233 or seq != i or direction >= 4 or cursor > 30:
            raise ValueError("invalid event order or bounds")
        if pc != (0xcdbd if i < 3 else 0xcdc8):
            raise ValueError("unexpected event PC")
        if i == 3:
            if cursor != 30:
                raise ValueError("ground boundary before scan end")
            break
        if saved_y != y:
            raise ValueError("cold stacked Y differs from pose Y")
        snapshot = ram[i * 0xf0:(i + 1) * 0xf0]
        next_cursor, next_handle = 30, handle
        for stage in range(cursor + 1, 30):
            index = 4 * stage + direction
            word = snapshot[index] | snapshot[0x78 + index] << 8
            next_cursor, next_handle = stage, word
            if word != 0xffff:
                break
        else:
            next_cursor = 30
        following = rows[i + 1]
        if (next_cursor, next_handle, x, saved_y) != (
                following[6], following[3], following[4], following[5]):
            raise ValueError("slot snapshot disagrees with following event")
    return [f"{rows[i][6]:02x}->{rows[i+1][6]:02x} handle={rows[i+1][3]:04x}"
            for i in range(3)]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path, nargs="?")
    parser.add_argument("ram", type=Path, nargs="?")
    args = parser.parse_args()
    if args.trace is None and args.ram is None:
        trace = os.environ.get("FIRESTAFF_THERON_V1_COLD_SCAN_TRACE")
        ram = os.environ.get("FIRESTAFF_THERON_V1_COLD_SCAN_RAM")
        if not trace or not ram:
            print("SKIP: private cold scan capture not staged")
            return 77
        args.trace, args.ram = Path(trace), Path(ram)
    if args.trace is None or args.ram is None:
        parser.error("provide both trace and RAM paths")
    try:
        for result in verify(args.trace.read_bytes(), args.ram.read_bytes()):
            print(result)
    except (OSError, UnicodeError, ValueError) as error:
        print(error, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
