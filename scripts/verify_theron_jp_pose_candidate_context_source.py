#!/usr/bin/env python3
"""Bind V5 JP pose-candidate instruction contexts to authentic Track 02 bytes."""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

import verify_theron_jp_static_reader_target_copies as track02


HEADER = (
    "source=mednafen-pce-fast-theron-movement-context-v5 "
    "event_sequence_source=TheronTraceCDSharedEventSequence"
)
ROW_PREFIX = "pose_candidate_instruction_context "
TARGET_PCS = {
    0xC5AE,
    0xC5DC,
    0xA007,
    0xA097,
    0x5D5C,
    0x5D5F,
    0xC160,
    0x506A,
    0x50F1,
    0x59A3,
}
REQUIRED_FIELDS = {
    "sequence",
    "event_sequence",
    "frame",
    "pc",
    "pc_mpr",
    "physical_pc",
    "opcode",
    "code_window",
    *(f"mpr{slot}" for slot in range(8)),
    "stack_mpr",
    "stack_sp",
    "stack_low_logical",
    "stack_low_physical",
    "stack_low",
    "stack_high_logical",
    "stack_high_physical",
    "stack_high",
    "stack_return_candidate_pc",
}
FIELD_RE = re.compile(r"([a-z0-9_]+)=([^ =]+)")


def occurrences(data: bytes, needle: bytes) -> list[int]:
    found: list[int] = []
    start = 0
    while True:
        offset = data.find(needle, start)
        if offset < 0:
            return found
        found.append(offset)
        start = offset + 1


def parse_context(line: str, line_number: int) -> dict[str, str]:
    fields: dict[str, str] = {}
    payload = line[len(ROW_PREFIX) :]
    matches = list(FIELD_RE.finditer(payload))
    if not matches or " ".join(match.group(0) for match in matches) != payload:
        raise ValueError(f"line {line_number}: malformed context fields")
    for match in matches:
        key, value = match.groups()
        if key in {"sequence", "event_sequence", "frame"}:
            if not value.isdecimal():
                raise ValueError(f"line {line_number}: malformed decimal field {key}")
        elif key == "code_window":
            if len(value) != 128 or any(char not in "0123456789abcdefABCDEF" for char in value):
                raise ValueError(f"line {line_number}: malformed code_window")
        elif not value or any(char not in "0123456789abcdefABCDEF" for char in value):
            raise ValueError(f"line {line_number}: malformed hexadecimal field {key}")
        if key in fields:
            raise ValueError(f"line {line_number}: duplicate field {key}")
        fields[key] = value
    missing = REQUIRED_FIELDS - fields.keys()
    if missing:
        raise ValueError(
            f"line {line_number}: missing context fields {', '.join(sorted(missing))}"
        )
    return fields


def verify(
    trace_path: Path,
    raw_bin_path: Path,
    track02_start_lba: int = track02.TRACK02_START_LBA,
) -> list[str]:
    projected = track02.authenticate_and_project(raw_bin_path)
    lines = trace_path.read_text(encoding="utf-8").splitlines()
    if not lines or lines[0].strip() != HEADER:
        raise ValueError("trace does not have the expected V5/shared-event header")

    reports: list[str] = []
    for line_number, raw_line in enumerate(lines[1:], start=2):
        line = raw_line.strip()
        if not line:
            continue
        if line.startswith("pose_candidate_instruction_context_truncated="):
            raise ValueError(f"line {line_number}: candidate context stream is truncated")
        if not line.startswith(ROW_PREFIX):
            continue

        fields = parse_context(line, line_number)
        try:
            pc = int(fields["pc"], 16)
            pc_mpr = int(fields["pc_mpr"], 16)
            physical_pc = int(fields["physical_pc"], 16)
            opcode = int(fields["opcode"], 16)
            code_window = bytes.fromhex(fields["code_window"])
            mprs = [int(fields[f"mpr{slot}"], 16) for slot in range(8)]
            sequence = int(fields["sequence"], 10)
            event_sequence = int(fields["event_sequence"], 10)
            frame = int(fields["frame"], 10)
            stack_mpr = int(fields["stack_mpr"], 16)
            stack_sp = int(fields["stack_sp"], 16)
            stack_low_logical = int(fields["stack_low_logical"], 16)
            stack_low_physical = int(fields["stack_low_physical"], 16)
            stack_low = int(fields["stack_low"], 16)
            stack_high_logical = int(fields["stack_high_logical"], 16)
            stack_high_physical = int(fields["stack_high_physical"], 16)
            stack_high = int(fields["stack_high"], 16)
            stack_return_candidate_pc = int(fields["stack_return_candidate_pc"], 16)
        except ValueError as error:
            raise ValueError(f"line {line_number}: invalid hexadecimal context data") from error

        if (
            not 0 <= pc <= 0xFFFF
            or not 0 <= pc_mpr <= 0xFF
            or not 0 <= physical_pc <= 0xFFFFFF
            or not 0 <= opcode <= 0xFF
            or any(not 0 <= mpr <= 0xFF for mpr in mprs)
            or not 0 <= sequence <= 0xFFFFFFFF
            or not 0 <= event_sequence <= 0xFFFFFFFF
            or not 0 <= frame <= 0xFFFFFFFF
            or any(not 0 <= value <= 0xFF for value in (stack_mpr, stack_sp, stack_low, stack_high))
            or any(not 0 <= value <= 0xFFFF for value in (stack_low_logical, stack_high_logical, stack_return_candidate_pc))
            or any(not 0 <= value <= 0xFFFFFF for value in (stack_low_physical, stack_high_physical))
        ):
            raise ValueError(f"line {line_number}: context value is out of range")
        if stack_mpr != mprs[1]:
            raise ValueError(f"line {line_number}: stack MPR differs from MPR1")
        expected_stack_low = 0x2100 | ((stack_sp + 1) & 0xFF)
        expected_stack_high = 0x2100 | ((stack_sp + 2) & 0xFF)
        if stack_low_logical != expected_stack_low or stack_high_logical != expected_stack_high:
            raise ValueError(f"line {line_number}: stack logical addresses do not follow S+1/S+2")
        if stack_low_physical != (stack_mpr << 13) | (stack_low_logical & 0x1FFF):
            raise ValueError(f"line {line_number}: stack-low physical mapping mismatch")
        if stack_high_physical != (stack_mpr << 13) | (stack_high_logical & 0x1FFF):
            raise ValueError(f"line {line_number}: stack-high physical mapping mismatch")
        if stack_return_candidate_pc != (((stack_high << 8) | stack_low) + 1) & 0xFFFF:
            raise ValueError(f"line {line_number}: derived stack return candidate mismatch")
        if pc not in TARGET_PCS:
            raise ValueError(f"line {line_number}: PC ${pc:04X} is not a V5 candidate site")
        if len(code_window) != 64:
            raise ValueError(
                f"line {line_number}: expected a 64-byte instruction window, "
                f"found {len(code_window)} bytes"
            )
        slot = pc >> 13
        expected_physical = (mprs[slot] << 13) | (pc & 0x1FFF)
        if pc_mpr != mprs[slot] or physical_pc != expected_physical:
            raise ValueError(f"line {line_number}: PC/MPR/physical mapping mismatch")
        if opcode != code_window[0]:
            raise ValueError(f"line {line_number}: opcode differs from code-window byte 0")

        matches = occurrences(projected, code_window)
        if not matches:
            raise ValueError(
                f"line {line_number}: 64-byte runtime window at ${pc:04X} "
                "does not occur in authenticated JP Track 02 projection"
            )

        locations = []
        for offset in matches:
            lba, raw_offset = track02.source_location(offset, track02_start_lba)
            locations.append(f"projection=0x{offset:x},LBA={lba},raw=0x{raw_offset:x}")
        reports.append(
            f"line {line_number}: PC=${pc:04X} physical=${physical_pc:06X} "
            f"matches={len(matches)} [" + "; ".join(locations) + "]"
        )

    if not reports:
        raise ValueError("trace contains no V5 pose-candidate instruction contexts")
    return reports


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("v5_context_trace", type=Path)
    parser.add_argument("jp_track02_raw_bin", type=Path)
    parser.add_argument(
        "--track02-start-lba",
        type=int,
        default=track02.TRACK02_START_LBA,
        help="Track 02 INDEX 01 LBA from the matching CUE (default: legacy reference geometry)",
    )
    args = parser.parse_args()
    try:
        rows = verify(args.v5_context_trace, args.jp_track02_raw_bin, args.track02_start_lba)
    except (OSError, ValueError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1

    print(
        "PASS: V5 PC/MPR windows match authenticated JP Track 02 bytes; "
        "matches identify source candidates, not a loaded copy or field semantics"
    )
    for row in rows:
        print(row)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
