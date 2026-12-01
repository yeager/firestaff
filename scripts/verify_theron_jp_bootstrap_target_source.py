#!/usr/bin/env python3
"""Bind captured JP $4000 bootstrap fetch windows to authentic Track 02 bytes."""

from __future__ import annotations

import argparse
import gzip
import hashlib
import re
import sys
from pathlib import Path

import verify_theron_jp_syscard_bootstrap_follow as bootstrap


TRACK02_MD5 = "b7afb338ad31be1025b53f9aff12d73a"
SOURCE_OFFSET = 0x2973A0
SOURCE_PC_START = 0x4000
SOURCE_PC_END = 0x40E3
SOURCE_PREFIX_LENGTH = 0x42
SOURCE_PREFIX_SHA256 = "76062840b0a7bab3b41dba7c7c6a9d748403162d8f46af663b5986d422dabc16"
TARGET_ROW = re.compile(r"^target_follow (.+)$")


def parse_fields(line: str, line_number: int) -> dict[str, str]:
    match = TARGET_ROW.fullmatch(line)
    if not match:
        raise ValueError(f"malformed target row at line {line_number}")
    result: dict[str, str] = {}
    for token in match.group(1).split():
        key, separator, value = token.partition("=")
        if not separator or key in result:
            raise ValueError(f"malformed target field at line {line_number}")
        result[key] = value
    return result


def verify(
    trace_path: Path, raw_bin_path: Path, source_pc_end: int = SOURCE_PC_END
) -> tuple[int, int]:
    if trace_path.suffix == ".gz":
        with gzip.open(trace_path, "rt", encoding="ascii") as trace_file:
            trace_lines = trace_file.read().splitlines()
    else:
        trace_lines = trace_path.read_text(encoding="ascii").splitlines()
    # Reuse the structural verifier for schema, row order, mapping, bounds,
    # and same-run launch-trace consistency. This capture intentionally lacks
    # a completed BIOS launch, so only that later acceptance gate is waived.
    bootstrap.verify_lines(trace_lines, require_launch=False)

    image = raw_bin_path.read_bytes()
    if hashlib.md5(image).hexdigest() != TRACK02_MD5:
        raise ValueError("raw BIN is not the authenticated JP Track 02 image")
    prefix = image[SOURCE_OFFSET:SOURCE_OFFSET + SOURCE_PREFIX_LENGTH]
    if len(prefix) != SOURCE_PREFIX_LENGTH:
        raise ValueError("authentic Track 02 is shorter than the source window")
    if hashlib.sha256(prefix).hexdigest() != SOURCE_PREFIX_SHA256:
        raise ValueError("JP Track 02 bootstrap prefix hash mismatch")

    source_rows = 0
    total_target_rows = 0
    for line_number, line in enumerate(trace_lines[1:], start=2):
        if not line.startswith("target_follow "):
            continue
        row = parse_fields(line, line_number)
        total_target_rows += 1
        pc = int(row["logical_pc"], 16)
        if SOURCE_PC_START <= pc <= source_pc_end:
            mpr2 = int(row["mpr2"], 16)
            physical_pc = int(row["physical_pc"], 16)
            if mpr2 != 0x80 or physical_pc != 0x100000 + (pc - SOURCE_PC_START):
                raise ValueError(f"JP source mapping mismatch at trace line {line_number}")
            code = bytes.fromhex(row["bytes"])
            valid_mask = int(row["valid_mask"], 16)
            for byte_index, observed in enumerate(code):
                if valid_mask & (1 << byte_index):
                    logical_pc = (pc + byte_index) & 0xFFFF
                    offset = SOURCE_OFFSET + (pc - SOURCE_PC_START) + byte_index
                    if image[offset] != observed:
                        raise ValueError(
                            f"source opcode mismatch at line {line_number}, "
                            f"PC=${logical_pc:04X}: trace={observed:02X} "
                            f"media={image[offset]:02X}"
                        )
            source_rows += 1

    if source_rows == 0:
        raise ValueError("trace contains no fetches in the configured JP Track 02 source window")
    return source_rows, total_target_rows


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Verify captured JP $4000 instruction windows against authentic Track 02."
    )
    parser.add_argument("trace", type=Path)
    parser.add_argument("jp_track02_bin", type=Path)
    parser.add_argument(
        "--source-pc-end",
        type=lambda value: int(value, 0),
        default=SOURCE_PC_END,
        help="inclusive logical PC end for the contiguous Track 02 source window (default: 0x40e3)",
    )
    args = parser.parse_args()
    try:
        if not SOURCE_PC_START <= args.source_pc_end <= SOURCE_PC_END:
            raise ValueError("source PC end must be within the captured JP bootstrap source window")
        matched, total = verify(args.trace, args.jp_track02_bin, args.source_pc_end)
    except (OSError, UnicodeError, ValueError, KeyError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1
    print(
        "PASS: "
        f"jp_track02_md5={TRACK02_MD5} source_offset=0x{SOURCE_OFFSET:x} "
        f"matched_fetch_rows={matched} target_rows={total}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
