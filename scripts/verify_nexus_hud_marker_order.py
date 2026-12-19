#!/usr/bin/env python3
"""Verify leader-marker order in the pinned retail gameplay command trace."""
import argparse
import csv
import hashlib
import io
from pathlib import Path

TRACE_SHA256 = "5b898067f27b39710e4773ab027de202e9fc14e855e8eebca845f779c8f7875d"


def verify(data):
    if hashlib.sha256(data).hexdigest() != TRACE_SHA256:
        raise ValueError("Unexpected frame-300 command trace hash")
    frames = {}
    for row in csv.DictReader(io.StringIO(data.decode("ascii"))):
        frames.setdefault(int(row["frame"]), []).append(row)
    if len(frames) != 301:
        raise ValueError("Unexpected frame count")
    for frame, rows in frames.items():
        word = lambda row, key: int(row[key], 16)
        markers = [i for i, row in enumerate(rows)
                   if word(row, "word0") & 0xC00F == 0
                   and word(row, "word3") == 0x6000
                   and word(row, "word4") == 0xC878
                   and word(row, "word5") == 0x0229]
        if len(markers) != 1:
            raise ValueError(f"Frame {frame} has {len(markers)} markers")
        index = markers[0]
        before = sum((word(row, "word0") & 0xC00F) == 2 for row in rows[:index])
        after = [row for row in rows[index + 1:]
                 if not (word(row, "word0") & 0xC000)
                 and (word(row, "word0") & 15) in (0, 1, 2, 4, 5, 6)]
        if before != 68 or after:
            raise ValueError(f"Unexpected draw order in frame {frame}")
    print(f"PASS {len(frames)} frames: 68 textured scene draws precede the marker")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path)
    args = parser.parse_args()
    verify(args.trace.read_bytes())


if __name__ == "__main__":
    main()
