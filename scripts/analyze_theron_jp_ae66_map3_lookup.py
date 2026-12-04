#!/usr/bin/env python3
"""Join the authentic JP $AE66 map lookup against one bounded runtime trace.

This analysis checks byte correspondence only. It does not infer active-map,
party-pose, collision, tile, or rendering semantics from a state-only trace.
"""

from __future__ import annotations

import argparse
import hashlib
import re
from pathlib import Path


TRACK02_MD5 = "b7afb338ad31be1025b53f9aff12d73a"
TRACK02_BYTES = 8_102_640
RAW_SECTOR_BYTES = 2352
USER_SECTOR_BYTES = 2048
USER_DATA_OFFSET = 16
AE66_SOURCE_OFFSET = 0x92666
AE66_SOURCE_WINDOW_BYTES = 64
AE66_CODE_BYTES = bytes.fromhex(
    "7d f6 6d aa bd 1d 6e 8d c0 ae bd 4f 6e 8d c1 ae "
    "bd 81 6e 8d c2 ae"
)
AE66_CODE_SHA256 = "277b5c0b064d5a53ec52539394ee02e4f4f3b976f9c6d2147bd8b94e83da6771"
MAP3_LOGICAL_BASE = 0x6D6D
MAP3_PROJECTION_BASE = 0x9A56D
MAP3_BYTES = 13 * 12
LOOKUP_BASES = (0x6E1D, 0x6E4F, 0x6E81)
SCRATCH_ADDRESSES = (0xAEC0, 0xAEC1, 0xAEC2)
WRITER_PCS = (0xAE6D, 0xAE73, 0xAE79)


def load_track02(path: Path) -> bytes:
    raw = path.read_bytes()
    if len(raw) != TRACK02_BYTES:
        raise ValueError("Track 02 size does not match authenticated JP Rev. 1 BIN")
    if hashlib.md5(raw).hexdigest() != TRACK02_MD5:
        raise ValueError("Track 02 MD5 does not match authenticated JP Rev. 1 BIN")
    if len(raw) % RAW_SECTOR_BYTES:
        raise ValueError("Track 02 is not aligned to MODE1/2352 sectors")
    return b"".join(
        raw[i + USER_DATA_OFFSET:i + USER_DATA_OFFSET + USER_SECTOR_BYTES]
        for i in range(0, len(raw), RAW_SECTOR_BYTES)
    )


def fields(line: str) -> dict[str, str]:
    return dict(re.findall(r"([a-z0-9_]+)=([^ ]+)", line))


def integer(row: dict[str, str], key: str) -> int:
    return int(row[key], 16)


def event_number(row: dict[str, str]) -> int:
    # The instrumenter formats TheronTraceCDSharedEventSequence with %u.
    return int(row["event_sequence"], 10)


def parse_trace(path: Path) -> tuple[str, list[tuple[str, dict[str, str]]]]:
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    lines = path.read_text(encoding="ascii").splitlines()
    if not lines or not lines[0].startswith((
        "source=mednafen-pce-fast-theron-movement-context-v4 ",
        "source=mednafen-pce-fast-theron-movement-context-v5 ",
    )):
        raise ValueError("trace must be a v4 or v5 PCE Fast movement-context trace")
    if "event_sequence_source=TheronTraceCDSharedEventSequence" not in lines[0]:
        raise ValueError("trace lacks the shared event sequence")
    if any("map_reader_scratch_truncated" in line for line in lines):
        raise ValueError("scratch trace is truncated")
    prefixes = (
        "map_array_instruction_context ",
        "map_array_read ",
        "map_reader_scratch_write ",
    )
    rows = []
    for line in lines[1:]:
        prefix = next((p for p in prefixes if line.startswith(p)), None)
        if prefix:
            rows.append((prefix.strip(), fields(line)))
    return digest, rows


def verify(projection: bytes, rows: list[tuple[str, dict[str, str]]]) -> tuple[int, dict[int, int]]:
    source_window = projection[AE66_SOURCE_OFFSET:AE66_SOURCE_OFFSET + AE66_SOURCE_WINDOW_BYTES]
    if source_window[:len(AE66_CODE_BYTES)] != AE66_CODE_BYTES:
        raise ValueError("authentic Track 02 source window at $AE66 offset differs")
    if hashlib.sha256(source_window).hexdigest() != AE66_CODE_SHA256:
        raise ValueError("internal $AE66 code digest mismatch")
    if projection.find(source_window) != AE66_SOURCE_OFFSET or \
            projection.find(source_window, AE66_SOURCE_OFFSET + 1) != -1:
        raise ValueError("64-byte $AE66 source window is not unique at the expected offset")

    by_sequence: dict[int, tuple[str, dict[str, str]]] = {}
    contexts = []
    for kind, row in rows:
        sequence = event_number(row)
        if sequence in by_sequence:
            raise ValueError(f"duplicate event_sequence {sequence}")
        by_sequence[sequence] = (kind, row)
        if kind == "map_array_instruction_context" and integer(row, "pc") == 0xAE66:
            contexts.append(row)

    if not contexts:
        raise ValueError("trace contains no $AE66 instruction contexts")
    lookup_counts = {base: 0 for base in LOOKUP_BASES}
    for context in contexts:
        event = event_number(context)
        code_window = context.get("code_window", "")
        if context.get("opcode") != "7d" or not code_window.startswith("7df66daa"):
            raise ValueError("$AE66 runtime opcode prefix differs from source")
        if integer(context, "pc_mpr") != 0x70 or integer(context, "mpr3") != 0x74:
            raise ValueError("$AE66 or map data MPR mapping differs from expected capture")

        read_kind, read = by_sequence.get(event + 1, ("", {}))
        if read_kind != "map_array_read" or integer(read, "pc") != 0xAE66:
            raise ValueError("$AE66 context is not followed by its indexed map read")
        map_address = integer(read, "logical_address")
        x_before = integer(context, "x")
        if map_address != 0x6DF6 + x_before:
            raise ValueError("$AE66 effective address does not equal $6DF6 + X")
        if not MAP3_LOGICAL_BASE <= map_address < MAP3_LOGICAL_BASE + MAP3_BYTES:
            raise ValueError("$AE66 read falls outside authentic Map 3 bounds")
        source_offset = MAP3_PROJECTION_BASE + map_address - MAP3_LOGICAL_BASE
        if integer(read, "value") != projection[source_offset]:
            raise ValueError("runtime Map 3 byte differs from authenticated source")

        carry_in = integer(context, "p_raw") & 1
        lookup_index = (integer(context, "a") + integer(read, "value") + carry_in) & 0xFF
        for i, base in enumerate(LOOKUP_BASES):
            write_kind, write = by_sequence.get(event + 2 + i, ("", {}))
            if write_kind != "map_reader_scratch_write":
                raise ValueError("expected scratch writer is missing after $AE66 read")
            if (integer(write, "pc") != WRITER_PCS[i] or
                    integer(write, "logical_address") != SCRATCH_ADDRESSES[i]):
                raise ValueError("scratch write PC/address does not match the $AE66 sequence")
            table_address = base + lookup_index
            table_source_offset = MAP3_PROJECTION_BASE + table_address - MAP3_LOGICAL_BASE
            expected = projection[table_source_offset]
            if integer(write, "value") != expected:
                raise ValueError(
                    f"scratch byte {i} differs from source lookup at ${table_address:04X}"
                )
            lookup_counts[base] += 1
        # This is an observed retail-byte correlation; runtime CD-to-RAM
        # provenance and the loaded occurrence remain separate.

    return len(contexts), lookup_counts


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("track02", type=Path, help="authenticated JP Rev. 1 raw Track 02 BIN")
    parser.add_argument("trace", type=Path, help="bounded state-only movement-context trace")
    args = parser.parse_args()
    try:
        projection = load_track02(args.track02)
        digest, rows = parse_trace(args.trace)
        contexts, lookup_counts = verify(projection, rows)
    except (OSError, UnicodeError, KeyError, ValueError) as exc:
        parser.error(str(exc))
    print(f"trace_sha256={digest}")
    print(f"ae66_map3_lookup_rows={contexts}")
    for base, count in lookup_counts.items():
        print(f"source_table=${base:04X} matched_lookup_rows={count}")
    print("result=PASS; authentic-source byte correlation only; no gameplay semantics assigned")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
