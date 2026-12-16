#!/usr/bin/env python3
"""Verify the bounded cold JP $5034 ground lookup capture."""
import argparse
import hashlib
import os
from pathlib import Path
import re
import sys

TRACE_SHA256 = "2fe36c7bae16c0ceb6ab604092b1e9ed1f232e5f88905cdcbace57992962ed9a"
HEADER = "source=mednafen-pce-fast-theron-ground-lookup-v1"
PCS = (0x5034, 0x503b, 0x4fc2, 0x4fdf, 0x504b, 0x5036, 0x503a)
ROW = re.compile(r"event frame=(\d+) seq=(\d+) pc=([0-9a-f]{4}) "
                 r"x=([0-9a-f]{2}) y=([0-9a-f]{2}) p=([0-9a-f]{2}) "
                 r"handle=([0-9a-f]{4}) xy=([0-9a-f]{2}),([0-9a-f]{2}) "
                 r"ptr=([0-9a-f]{4}) b9=([0-9a-f]{2})")
MEDIA_MD5 = {"bin": "b7afb338ad31be1025b53f9aff12d73a",
             "iso": "62a39bbf43415c9739c41c2481080a49"}


def validate_events(trace: bytes) -> tuple[int, int]:
    lines = trace.decode("ascii").splitlines()
    if len(lines) != 1 + len(PCS) or lines[0] != HEADER:
        raise ValueError("unexpected capture layout")
    rows = []
    for i, line in enumerate(lines[1:]):
        match = ROW.fullmatch(line)
        if not match:
            raise ValueError("malformed event")
        frame, seq = map(int, match.groups()[:2])
        row = tuple(int(v, 16) for v in match.groups()[2:])
        pc, x, y, flags, handle, map_x, map_y, ptr, b9 = row
        if frame != 4233 or seq != i or pc != PCS[i] or (map_x, map_y) != (1, 0):
            raise ValueError("unexpected event order or coordinate")
        rows.append(row)
    if rows[0][1:3] != (1, 0) or rows[2][1:3] != (1, 0):
        raise ValueError("unexpected lookup input")
    ordinal = rows[4][1] | rows[4][2] << 8
    pointer = (0x705d + 2 * ordinal) & 0xffff
    if ordinal != 3 or rows[5][7] != pointer or rows[6][7] != pointer:
        raise ValueError("ground table pointer mismatch")
    handle = rows[5][1] | rows[5][2] << 8
    if handle != rows[6][4] or handle != 0xcc02:
        raise ValueError("ground word mismatch")
    return ordinal, handle


def read_user(media: bytes, kind: str, offset: int, length: int) -> bytes:
    if kind == "iso":
        offset -= 224 * 2048
        if offset < 0 or offset + length > len(media):
            raise ValueError("ISO source range unavailable")
        return media[offset:offset + length]
    result = bytearray()
    for pos in range(offset, offset + length):
        sector, within = divmod(pos, 2048)
        raw = sector * 2352 + 16 + within
        if raw >= len(media):
            raise ValueError("BIN source range unavailable")
        result.append(media[raw])
    return bytes(result)


def verify_media(media: bytes, kind: str) -> None:
    if hashlib.md5(media).hexdigest() != MEDIA_MD5[kind]:
        raise ValueError("unexpected JP media MD5")
    # Short instruction signatures at bank $68, projected to user data.
    windows = {
        0x5034: bytes.fromhex("44 05 86 36 84 37 60 20 c2 4f"),
        0x4fc2: bytes.fromhex("20 3a 45 03 44 ea b0 10 44 ef b0 0c 84 b9 "
                              "20 c7 50 c2 b1 14 29 10 d0 05 a2 ff a0 ff 60"),
        0x504b: bytes.fromhex("8a 0a aa 98 2a a8 8a 18 69 5d 85 3a 98 69 70 85 3b"),
    }
    for address, expected in windows.items():
        user = 0x81800 + (address & 0x1fff)
        if read_user(media, kind, user, len(expected)) != expected:
            raise ValueError(f"source signature mismatch at {address:04x}")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path, nargs="?")
    parser.add_argument("--media", type=Path)
    parser.add_argument("--format", choices=("bin", "iso"))
    args = parser.parse_args()
    if args.trace is None:
        trace = os.environ.get("FIRESTAFF_THERON_V1_COLD_GROUND_TRACE")
        if not trace:
            print("SKIP: private cold ground trace not staged")
            return 77
        args.trace = Path(trace)
    if bool(args.media) != bool(args.format):
        parser.error("--media and --format must be supplied together")
    try:
        trace = args.trace.read_bytes()
        if hashlib.sha256(trace).hexdigest() != TRACE_SHA256:
            raise ValueError("unexpected trace SHA256")
        ordinal, handle = validate_events(trace)
        if args.media:
            verify_media(args.media.read_bytes(), args.format)
        print(f"ground ordinal={ordinal} handle={handle:04x}")
    except (OSError, UnicodeError, ValueError) as error:
        print(error, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
