#!/usr/bin/env python3
"""Validate bounded JP `$6A99` instruction contexts against authentic Track 02.

This reports repeated static byte candidates only. It does not choose the
loaded source copy or assign locator, map, pose, or tile semantics.
"""

from __future__ import annotations

import argparse
import hashlib
import re
import sys
from pathlib import Path


TRACE_HEADER = (
    "source=mednafen-pce-fast-theron-movement-context-v4 "
    "event_sequence_source=TheronTraceCDSharedEventSequence"
)
TRACK02_SIZE = 8_102_640
TRACK02_MD5 = "b7afb338ad31be1025b53f9aff12d73a"
TRACK02_SHA256 = "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb"
ROW_PREFIX = "map_locator_instruction_context "
TRUNCATED_PREFIX = "map_locator_instruction_context_truncated="
FIELDS = re.compile(r"([a-z0-9_]+)=([^ ]+)")
SECTOR_BYTES = 2352
USER_OFFSET = 16
USER_BYTES = 2048


def fail(message: str) -> int:
    print(f"FAIL: {message}", file=sys.stderr)
    return 2


def project_track02(raw: bytes) -> bytes:
    if not raw or len(raw) != TRACK02_SIZE or len(raw) % SECTOR_BYTES:
        raise ValueError("input is not the authenticated JP Rev. 1 raw Track 02 size")
    return b"".join(
        raw[offset + USER_OFFSET : offset + USER_OFFSET + USER_BYTES]
        for offset in range(0, len(raw), SECTOR_BYTES)
    )


def source_candidates(payload: bytes, window: bytes) -> list[int]:
    offsets: list[int] = []
    offset = payload.find(window)
    while offset >= 0:
        if offset % USER_BYTES + len(window) <= USER_BYTES:
            offsets.append(offset)
        offset = payload.find(window, offset + 1)
    return offsets


def analyze(trace_path: Path, source_path: Path) -> list[str]:
    lines = trace_path.read_text(encoding="ascii").splitlines()
    raw = source_path.read_bytes()
    if hashlib.md5(raw).hexdigest() != TRACK02_MD5 or hashlib.sha256(raw).hexdigest() != TRACK02_SHA256:
        raise ValueError("Track 02 identity does not match authentic JP Rev. 1")
    if not lines or lines[0] != TRACE_HEADER:
        raise ValueError("unexpected movement-context trace header")
    payload = project_track02(raw)
    rows: list[tuple[int, int, int, int, bytes, tuple[int, ...]]] = []
    for line_number, line in enumerate(lines[1:], 2):
        if line.startswith(TRUNCATED_PREFIX):
            raise ValueError(f"locator instruction context truncated on line {line_number}")
        if not line.startswith(ROW_PREFIX):
            continue
        fields = dict(FIELDS.findall(line))
        try:
            sequence = int(fields["sequence"], 10)
            event_sequence = int(fields["event_sequence"], 10)
            pc = int(fields["pc"], 16)
            pc_mpr = int(fields["pc_mpr"], 16)
            physical_pc = int(fields["physical_pc"], 16)
            opcode = int(fields["opcode"], 16)
            window = bytes.fromhex(fields["code_window"])
            mprs = tuple(int(fields[f"mpr{index}"], 16) for index in range(8))
        except (KeyError, ValueError) as error:
            raise ValueError(f"malformed locator context on line {line_number}") from error
        if pc != 0x6A99:
            raise ValueError(f"unexpected locator PC ${pc:04X} on line {line_number}")
        if pc_mpr != mprs[pc >> 13] or physical_pc != (pc_mpr << 13) | (pc & 0x1FFF):
            raise ValueError(f"invalid MPR/physical-PC mapping on line {line_number}")
        if len(window) != 64 or window[0] != opcode:
            raise ValueError(f"invalid 64-byte opcode window on line {line_number}")
        rows.append((sequence, event_sequence, pc_mpr, physical_pc, window, mprs))
    if not rows:
        raise ValueError("no `$6A99` locator contexts were recorded")
    for expected, row in enumerate(rows):
        if row[0] != expected:
            raise ValueError("locator context sequence is not contiguous")
        if expected and row[1] <= rows[expected - 1][1]:
            raise ValueError("shared event sequence is not strictly increasing")

    windows: dict[bytes, list[tuple[int, ...]]] = {}
    for row in rows:
        windows.setdefault(row[4], []).append(row[5])
    summary = [
        f"PASS: authentic_jp_track02_bytes={len(raw)} locator_rows={len(rows)} "
        f"distinct_windows={len(windows)}",
        "boundary=static byte candidates only; loaded-copy and gameplay semantics remain unproven",
    ]
    for window, row_mprs in sorted(
        windows.items(), key=lambda item: hashlib.sha256(item[0]).hexdigest()
    ):
        digest = hashlib.sha256(window).hexdigest()
        mappings = sorted(set(row_mprs))
        offsets = source_candidates(payload, window)
        rendered_mappings = ";".join(
            "/".join(f"{bank:02X}" for bank in mapping) for mapping in mappings
        )
        rendered_offsets = ",".join(f"0x{offset:x}" for offset in offsets) or "none"
        summary.append(
            f"window_sha256={digest} rows={len(row_mprs)} mpr_vectors={rendered_mappings} "
            f"static_projection_candidates={rendered_offsets}"
        )
    return summary


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path, help="PCE Fast movement-context trace")
    parser.add_argument("track02", type=Path, help="authentic JP Rev. 1 raw Track 02 BIN")
    args = parser.parse_args()
    try:
        print("\n".join(analyze(args.trace, args.track02)))
    except (OSError, UnicodeError, ValueError) as error:
        return fail(str(error))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
