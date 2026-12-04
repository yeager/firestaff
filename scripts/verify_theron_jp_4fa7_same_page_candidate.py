#!/usr/bin/env python3
"""Check the conditional JP Track 02 source candidate for the $4FA7 helper."""

from __future__ import annotations

import argparse
import hashlib
import sys
from pathlib import Path

import verify_theron_jp_static_reader_target_copies as track02


RAW_READER_OFFSET = 0x95ED2
READER_PC = 0x50D2
CALLEE_PC = 0x4FA7
READER_WINDOW_SIZE = 256
CALLEE_WINDOW_SIZE = 64
READER_WINDOW_SHA256 = "5dc329642bb2a090c6ccd92c067bc68b950d7ad26e7592a46ca5b9501fb7ab5f"
CALLEE_WINDOW_SHA256 = "5c63ad3cd26c72c178a9520005417c543b51960c3b9fe445ccd5405c2f4cc671"


def raw_to_projection_offset(raw_offset: int) -> int:
    sector, within_sector = divmod(raw_offset, track02.RAW_SECTOR_SIZE)
    if sector < track02.RAW_TRACK_PREFIX_SECTORS:
        raise ValueError("reader candidate precedes the JP Track 02 data track")
    if not (
        track02.RAW_USER_DATA_OFFSET
        <= within_sector
        < track02.RAW_USER_DATA_OFFSET + track02.ISO_SECTOR_SIZE
    ):
        raise ValueError("reader candidate is outside a MODE1 user-data payload")
    return (
        (sector - track02.RAW_TRACK_PREFIX_SECTORS) * track02.ISO_SECTOR_SIZE
        + within_sector
        - track02.RAW_USER_DATA_OFFSET
    )


def verify(raw_bin_path: Path) -> list[str]:
    projected = track02.authenticate_and_project(raw_bin_path)
    if READER_PC >> 13 != CALLEE_PC >> 13:
        raise ValueError("reader and candidate callee are not in the same HuC6280 window")

    reader_offset = raw_to_projection_offset(RAW_READER_OFFSET)
    reader_window = projected[reader_offset : reader_offset + READER_WINDOW_SIZE]
    if len(reader_window) != READER_WINDOW_SIZE:
        raise ValueError("reader window extends beyond the authenticated projection")
    if hashlib.sha256(reader_window).hexdigest() != READER_WINDOW_SHA256:
        raise ValueError("$50D2 source window differs from the authenticated candidate")
    reader_occurrences = track02.find_occurrences(projected, reader_window)
    if reader_occurrences != [reader_offset]:
        raise ValueError(
            "$50D2 source-window occurrence set changed: "
            + ", ".join(f"0x{offset:x}" for offset in reader_occurrences)
        )

    callee_offset = reader_offset + CALLEE_PC - READER_PC
    if callee_offset < 0:
        raise ValueError("same-page callee candidate precedes the source projection")
    callee_window = projected[callee_offset : callee_offset + CALLEE_WINDOW_SIZE]
    if len(callee_window) != CALLEE_WINDOW_SIZE:
        raise ValueError("callee candidate window extends beyond the projection")
    if hashlib.sha256(callee_window).hexdigest() != CALLEE_WINDOW_SHA256:
        raise ValueError("conditional $4FA7 candidate bytes changed")
    if callee_offset % track02.ISO_SECTOR_SIZE + CALLEE_WINDOW_SIZE > track02.ISO_SECTOR_SIZE:
        raise ValueError("callee candidate window crosses a MODE1 user-data boundary")

    occurrences = track02.find_occurrences(projected, callee_window)
    if callee_offset not in occurrences:
        raise ValueError("conditional $4FA7 candidate is absent from its occurrence set")

    reports = []
    for offset in occurrences:
        lba, raw_offset = track02.source_location(offset)
        reports.append(
            f"projection=0x{offset:x} LBA={lba} raw=0x{raw_offset:x}"
        )
    return reports


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("jp_track02_raw_bin", type=Path)
    args = parser.parse_args()
    try:
        candidates = verify(args.jp_track02_raw_bin)
    except (OSError, ValueError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1

    print(
        "PASS: unique authenticated $50D2 window supports a conditional same-page "
        f"$4FA7 source candidate; {len(candidates)} repeated $4FA7 windows found"
    )
    print("Candidate offsets do not establish which source copy was loaded or helper semantics.")
    for candidate in candidates:
        print(candidate)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
