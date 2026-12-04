#!/usr/bin/env python3
"""Validate bounded PCE Fast map-reader consumer instruction contexts.

This verifies trace structure and optional exact byte candidates in authentic
JP Track 02. It does not prove which repeated source occurrence was loaded or
that the capture followed a cold, authenticated game route.
"""

from __future__ import annotations

import argparse
import hashlib
import re
import sys
from pathlib import Path


TRACE_HEADERS = {
    "source=mednafen-pce-fast-theron-movement-context-v4 "
    "event_sequence_source=TheronTraceCDSharedEventSequence",
    "source=mednafen-pce-fast-theron-movement-context-v5 "
    "event_sequence_source=TheronTraceCDSharedEventSequence",
}
TRACK02_IDENTITIES = {
    8_102_640: (
        "b7afb338ad31be1025b53f9aff12d73a",
        "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb",
        "JP-Rev1",
        2352,
        16,
        2048,
    ),
    8_104_992: (
        "f23601102138f87c33025877767ebf76",
        "f0474eae8f7c660b94dba7053b2a8e32b7c41330d7e7d3f255b113489731f565",
        "US",
        2352,
        16,
        2048,
    ),
}
CONSUMER_PCS = (0x5999, 0x599D, 0xC208)
ROW_PREFIX = "map_reader_scratch_consumer_instruction_context "
TRUNCATED_PREFIX = "map_reader_scratch_consumer_instruction_context_truncated="
FIELD_RE = re.compile(r"([a-z0-9_]+)=([^ ]+)")


def fail(message: str) -> int:
    print(f"FAIL: {message}", file=sys.stderr)
    return 2


def project_mode1_user_data(
    raw: bytes, sector_bytes: int, user_data_offset: int, user_data_bytes: int
) -> bytes:
    if sector_bytes <= 0 or user_data_offset < 0 or user_data_bytes <= 0:
        raise ValueError("invalid MODE1/2352 sector layout")
    if user_data_offset + user_data_bytes > sector_bytes:
        raise ValueError("MODE1 user-data span exceeds its raw sector")
    if not raw or len(raw) % sector_bytes:
        raise ValueError("Track 02 is not a whole number of raw sectors")
    return b"".join(
        raw[offset + user_data_offset : offset + user_data_offset + user_data_bytes]
        for offset in range(0, len(raw), sector_bytes)
    )


def matching_offsets(
    source: bytes,
    window: bytes,
    user_data_bytes: int,
    sector_bytes: int,
    user_data_offset: int,
) -> list[tuple[int, int]]:
    """Return (all-sector projected offset, raw offset) payload-only matches."""
    offsets: list[tuple[int, int]] = []
    offset = source.find(window)
    while offset >= 0:
        in_sector_offset = offset % user_data_bytes
        if in_sector_offset + len(window) <= user_data_bytes:
            raw_sector = offset // user_data_bytes
            raw_offset = raw_sector * sector_bytes + user_data_offset + in_sector_offset
            offsets.append((offset, raw_offset))
        offset = source.find(window, offset + 1)
    return offsets


def verify(
    trace_path: Path, source_path: Path
) -> tuple[
    str,
    int,
    dict[int, int],
    dict[int, list[tuple[int, int]]],
    tuple[int, int, int],
]:
    try:
        lines = trace_path.read_text(encoding="ascii").splitlines()
        source = source_path.read_bytes()
    except (OSError, UnicodeError) as error:
        raise ValueError(f"cannot read input: {error}") from error
    if not lines or lines[0] not in TRACE_HEADERS:
        raise ValueError("unexpected movement-context trace header")
    expected_identity = TRACK02_IDENTITIES.get(len(source))
    if expected_identity is None:
        raise ValueError("input is not authenticated JP Rev. 1 or US Track 02")
    (
        expected_md5,
        expected_sha256,
        edition,
        sector_bytes,
        user_data_offset,
        user_data_bytes,
    ) = expected_identity
    actual_md5 = hashlib.md5(source).hexdigest()
    actual_sha256 = hashlib.sha256(source).hexdigest()
    if actual_md5 != expected_md5 or actual_sha256 != expected_sha256:
        raise ValueError("Track 02 hash does not match an authenticated edition")
    projected_source = project_mode1_user_data(
        source, sector_bytes, user_data_offset, user_data_bytes
    )

    counts = {pc: 0 for pc in CONSUMER_PCS}
    matches = {pc: set() for pc in CONSUMER_PCS}
    previous_event_sequence = -1
    expected_sequence = 0
    rows = 0
    for line_number, line in enumerate(lines[1:], 2):
        if line.startswith(TRUNCATED_PREFIX):
            fields = dict(FIELD_RE.findall(line))
            try:
                pc = int(fields["pc"], 16)
            except (KeyError, ValueError) as error:
                raise ValueError(f"malformed truncation marker on line {line_number}") from error
            if pc in counts:
                raise ValueError(f"consumer context was truncated at ${pc:04X}")
            continue
        if not line.startswith(ROW_PREFIX):
            continue
        fields = dict(FIELD_RE.findall(line))
        try:
            sequence = int(fields["sequence"], 10)
            event_sequence = int(fields["event_sequence"], 10)
            pc = int(fields["pc"], 16)
            pc_mpr = int(fields["pc_mpr"], 16)
            physical_pc = int(fields["physical_pc"], 16)
            opcode = int(fields["opcode"], 16)
            window = bytes.fromhex(fields["code_window"])
            mprs = [int(fields[f"mpr{index}"], 16) for index in range(8)]
        except (KeyError, ValueError) as error:
            raise ValueError(f"malformed consumer context on line {line_number}") from error
        if pc not in counts:
            raise ValueError(f"unexpected consumer PC ${pc:04X} on line {line_number}")
        if sequence != expected_sequence:
            raise ValueError(f"non-contiguous consumer sequence on line {line_number}")
        if event_sequence <= previous_event_sequence:
            raise ValueError(f"non-increasing shared event sequence on line {line_number}")
        if any(value > 0xFF for value in mprs) or pc_mpr != mprs[pc >> 13]:
            raise ValueError(f"invalid MPR context on line {line_number}")
        expected_physical_pc = (pc_mpr << 13) | (pc & 0x1FFF)
        if physical_pc != expected_physical_pc:
            raise ValueError(f"logical/physical PC mismatch on line {line_number}")
        if len(window) != 64 or window[0] != opcode:
            raise ValueError(f"invalid 64-byte opcode window on line {line_number}")

        counts[pc] += 1
        matches[pc].update(
            matching_offsets(
                projected_source,
                window,
                user_data_bytes,
                sector_bytes,
                user_data_offset,
            )
        )
        rows += 1
        expected_sequence += 1
        previous_event_sequence = event_sequence

    if rows == 0:
        raise ValueError("no consumer instruction contexts were recorded")
    missing = [pc for pc, count in counts.items() if count == 0]
    if missing:
        rendered = ",".join(f"${pc:04X}" for pc in missing)
        raise ValueError(f"missing required consumer PCs: {rendered}")
    return (
        edition,
        rows,
        counts,
        {pc: sorted(offsets) for pc, offsets in matches.items()},
        (sector_bytes, user_data_offset, user_data_bytes),
    )


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path, help="PCE Fast movement-context trace")
    parser.add_argument("track02", type=Path, help="authentic JP Rev. 1 or US Track 02 BIN")
    args = parser.parse_args()
    try:
        edition, rows, counts, matches, layout = verify(args.trace, args.track02)
    except ValueError as error:
        return fail(str(error))

    print(f"PASS: structurally_valid_consumer_rows={rows} source=authentic-{edition}-track02")
    sector_bytes, user_data_offset, _ = layout
    for pc in CONSUMER_PCS:
        rendered = ",".join(
            "projected=0x{:x}/raw=0x{:x}/sector={}/payload=0x{:x}".format(
                projected,
                raw,
                raw // sector_bytes,
                raw % sector_bytes - user_data_offset,
            )
            for projected, raw in matches[pc]
        ) or "none"
        print(
            f"pc=${pc:04X} rows={counts[pc]} "
            f"track02_payload_candidates={rendered}"
        )
    print("boundary=static byte candidates only; source selection and cold-route provenance remain unproven")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
