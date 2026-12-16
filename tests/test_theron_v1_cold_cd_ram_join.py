#!/usr/bin/env python3
"""Verify a private cold JP CD-RAM write trace against original Track 02."""
import hashlib
import os
from pathlib import Path
import re
import sys

TRACE_ENV = "FIRESTAFF_THERON_CD_RAM_JOIN_TRACE"
RAW_ENV = "FIRESTAFF_THERON_TRACK02_JP_RAW"
RAW_MD5 = "b7afb338ad31be1025b53f9aff12d73a"
ROW = re.compile(
    r"bank=([0-9a-f]{2}) offset=([0-9a-f]{4}) value=([0-9a-f]{2}) "
    r"lba=([0-9]+) user=([0-9]+) track_start=([0-9]+) valid=([01])"
)


def verify(trace_path, raw_path):
    raw = Path(raw_path).read_bytes()
    if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != RAW_MD5:
        raise ValueError("unexpected original JP Track 02 identity")
    seen = {bank: bytearray(8192) for bank in range(0x72, 0x79)}
    track_start = None
    count = 0
    with Path(trace_path).open(encoding="ascii") as trace:
        for line_number, line in enumerate(trace, 1):
            match = ROW.fullmatch(line.rstrip("\n"))
            if not match:
                raise ValueError(f"invalid trace row {line_number}")
            bank, offset, value = (int(match[i], 16) for i in (1, 2, 3))
            lba, user, start, valid = (int(match[i]) for i in (4, 5, 6, 7))
            if bank not in seen or offset >= 8192 or not valid:
                raise ValueError(f"invalid write or CD origin at row {line_number}")
            if track_start is None:
                track_start = start
            if start != track_start or lba < start or user >= 2048:
                raise ValueError(f"inconsistent CD origin at row {line_number}")
            if seen[bank][offset]:
                raise ValueError(f"duplicate bank {bank:02x} offset {offset:04x}")
            # The private raw image includes 224 sectors before the extracted
            # Track 02 ISO. The BIOS maps these seven banks contiguously.
            absolute_user = 0x81800 + (bank - 0x68) * 8192 + offset
            sector, within = divmod(absolute_user, 2048)
            if lba - start + 224 != sector or user != within:
                raise ValueError(f"CD address mismatch at row {line_number}")
            raw_offset = sector * 2352 + 16 + within
            if raw_offset >= len(raw) or raw[raw_offset] != value:
                raise ValueError(f"CD byte mismatch at row {line_number}")
            seen[bank][offset] = 1
            count += 1
    if count != 7 * 8192 or any(not all(bank) for bank in seen.values()):
        raise ValueError(f"incomplete trace: {count} unique writes")
    return count


def main():
    trace, raw = os.environ.get(TRACE_ENV), os.environ.get(RAW_ENV)
    if not trace or not raw or not Path(trace).is_file() or not Path(raw).is_file():
        print(f"SKIP: private {TRACE_ENV} and {RAW_ENV} files are required")
        return 77
    try:
        count = verify(trace, raw)
    except (OSError, UnicodeError, ValueError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1
    print(f"PASS: {count} cold JP CD-RAM writes across banks $72–$78")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
