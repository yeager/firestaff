#!/usr/bin/env python3
"""Source-match observed reads of candidate Theron BaseRAM fields.

This diagnostic reports code-byte correlations only.  It does not assign
party-pose, map, or gameplay semantics to the candidate addresses.
"""

from __future__ import annotations

import argparse
import hashlib
import re
import sys
from collections import Counter
from pathlib import Path


RAW_MD5 = "b7afb338ad31be1025b53f9aff12d73a"
RAW_SHA256 = "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb"
RAW_SIZE = 8_102_640
RAW_SECTOR_BYTES = 2_352
RAW_SECTOR_PREFIX = 224
RAW_USER_OFFSET = 16
ISO_SECTOR_BYTES = 2_048
ISO_SECTORS = 3_221
ISO_MD5 = "62a39bbf43415c9739c41c2481080a49"
READ_HEADER = (
    "source=mednafen-pce-fast-main-ram-consumer-read "
    "event_sequence_source=TheronTraceCDSharedEventSequence"
)
FIELDS = re.compile(r"([a-z0-9_]+)=([^ ]+)")
TRUNCATION = re.compile(
    r"main_ram_consumer_truncated=main_ram_sample_limit "
    r"reason=per_offset_sample_limit offset=([0-9a-fA-F]{4}) limit=(\d+)"
)
TARGET_PHYSICAL = {0x1F0040, 0x1F0041}


def fail(message: str) -> int:
    print(f"FAIL: {message}", file=sys.stderr)
    return 1


def authenticate_track02(path: Path) -> bytes:
    raw = path.read_bytes()
    if len(raw) != RAW_SIZE:
        raise ValueError("JP Track 02 raw BIN has the wrong size")
    if hashlib.md5(raw).hexdigest() != RAW_MD5:
        raise ValueError("input is not the authenticated JP Rev. 1 Track 02 BIN")
    if hashlib.sha256(raw).hexdigest() != RAW_SHA256:
        raise ValueError("JP Track 02 raw BIN SHA-256 mismatch")

    projection_hash = hashlib.md5()
    projection_parts = []
    first = RAW_SECTOR_PREFIX * RAW_SECTOR_BYTES
    for sector in range(ISO_SECTORS):
        start = first + sector * RAW_SECTOR_BYTES + RAW_USER_OFFSET
        payload = raw[start : start + ISO_SECTOR_BYTES]
        if len(payload) != ISO_SECTOR_BYTES:
            raise ValueError("raw BIN ended before the complete ISO projection")
        projection_parts.append(payload)
        projection_hash.update(payload)
    if projection_hash.hexdigest() != ISO_MD5:
        raise ValueError("raw BIN does not produce the authenticated MODE1/2048 projection")
    return b"".join(projection_parts)


def find_occurrences(data: bytes, needle: bytes) -> list[int]:
    offsets = []
    start = 0
    while True:
        offset = data.find(needle, start)
        if offset < 0:
            return offsets
        offsets.append(offset)
        start = offset + 1


def analyze(raw_path: Path, trace_path: Path) -> tuple[int, Counter, dict, set]:
    projection = authenticate_track02(raw_path)
    grouped: Counter = Counter()
    occurrences: dict[bytes, list[int]] = {}
    global_truncated_offsets: set[int] = set()
    row_count = 0

    with trace_path.open(encoding="ascii") as stream:
        if stream.readline().rstrip("\n") != READ_HEADER:
            raise ValueError("unexpected main-RAM consumer trace header")
        for line_number, raw_line in enumerate(stream, 2):
            line = raw_line.rstrip("\n")
            truncated = TRUNCATION.fullmatch(line)
            if truncated:
                offset = int(truncated.group(1), 16)
                global_truncated_offsets.add(offset)
                continue
            if not line.startswith("main_ram_consumer_read "):
                continue
            fields = dict(FIELDS.findall(line.split(" ", 1)[1]))
            try:
                physical_address = int(fields["physical_address"], 16)
            except (KeyError, ValueError) as error:
                raise ValueError(f"invalid consumer row at line {line_number}") from error
            if physical_address not in TARGET_PHYSICAL:
                continue
            code_text = fields.get("reader_code_bytes", "")
            if not code_text or len(code_text) % 2:
                raise ValueError(f"invalid reader code window at line {line_number}")
            try:
                code_bytes = bytes.fromhex(code_text)
                reader_pc = int(fields["reader_pc"], 16)
                physical_pc = int(fields["reader_physical_pc"], 16)
                value = int(fields["value"], 16)
                event = int(fields["event_sequence"])
            except (KeyError, ValueError) as error:
                raise ValueError(f"invalid consumer row at line {line_number}") from error
            if code_bytes not in occurrences:
                occurrences[code_bytes] = find_occurrences(projection, code_bytes)
            key = (physical_address, reader_pc, physical_pc, code_bytes, value)
            grouped[key] += 1
            row_count += 1

    return row_count, grouped, occurrences, global_truncated_offsets


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("raw_track02", type=Path)
    parser.add_argument("main_ram_consumer_trace", type=Path)
    args = parser.parse_args()
    try:
        row_count, grouped, occurrences, truncated_offsets = analyze(
            args.raw_track02, args.main_ram_consumer_trace
        )
        if row_count == 0:
            raise ValueError("trace contains no reads of candidate BaseRAM addresses")
    except (OSError, UnicodeError, ValueError) as error:
        return fail(str(error))

    matched_contexts = sum(
        1 for key in grouped if occurrences[key[3]]
    )
    print(
        f"PASS: target_reads={row_count} distinct_read_contexts={len(grouped)} "
        f"source_matched_contexts={matched_contexts} "
        f"unmatched_contexts={len(grouped) - matched_contexts}"
    )
    if truncated_offsets:
        rendered = ",".join(f"{offset:04x}" for offset in sorted(truncated_offsets))
        print(f"TRACE_LIMIT: consumer offsets truncated={rendered}")
    for (address, pc, physical_pc, code_bytes, value), count in sorted(grouped.items()):
        locations = ",".join(f"0x{offset:x}" for offset in occurrences[code_bytes])
        source_status = "matched" if locations else "unmatched"
        if not locations:
            locations = "none"
        print(
            f"candidate_read address={address:06x} value={value:02x} rows={count} "
            f"reader_pc={pc:04x} physical_pc={physical_pc:06x} "
            f"code={code_bytes.hex()} source_match={source_status} "
            f"source_projection_offsets={locations}"
        )
    print(
        "LIMIT: source-byte matches do not establish which Track 02 copy was "
        "loaded or assign pose, map, or gameplay meaning to these addresses"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
