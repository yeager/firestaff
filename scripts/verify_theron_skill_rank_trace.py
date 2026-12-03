#!/usr/bin/env python3
"""Validate complete bounded evaluator instruction windows from Mednafen."""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path


class TraceError(ValueError):
    pass


def fields(line: str, expected_kind: str) -> dict[str, str]:
    parts = line.split()
    if not parts or parts[0] != expected_kind:
        raise TraceError(f"expected {expected_kind} row")
    result: dict[str, str] = {}
    for item in parts[1:]:
        if "=" not in item:
            raise TraceError(f"malformed field {item!r}")
        key, value = item.split("=", 1)
        if not key or key in result or not value:
            raise TraceError(f"duplicate or empty field {item!r}")
        result[key] = value
    return result


def integer(value: str, field: str, base: int = 10) -> int:
    if not re.fullmatch(r"[0-9]+" if base == 10 else r"[0-9a-f]{1,6}", value):
        raise TraceError(f"invalid {field}: {value!r}")
    return int(value, base)


def verify(path: Path, capture_id: str | None) -> tuple[int, set[str], int, int]:
    try:
        lines = path.read_text(encoding="ascii").splitlines()
    except (OSError, UnicodeError) as error:
        raise TraceError(f"cannot read trace: {error}") from error
    if not lines:
        raise TraceError("trace is empty")
    header = lines[0].split()
    if len(header) != 5 or header[0] != "source=mednafen-pce-fast-theron-skill-rank-v1":
        raise TraceError("unrecognized trace header")
    expected_header = {
        "event_sequence_source": "TheronTraceCDSharedEventSequence",
        "window_steps": "4096",
        "window_limit": "8",
    }
    parsed_header = dict(item.split("=", 1) for item in header[1:] if "=" in item)
    if parsed_header.get("event_sequence_source") != expected_header["event_sequence_source"]:
        raise TraceError("unexpected event sequence source")
    if parsed_header.get("window_steps") != expected_header["window_steps"] or \
       parsed_header.get("window_limit") != expected_header["window_limit"]:
        raise TraceError("unexpected trace bounds")
    trace_id = parsed_header.get("capture_id", "")
    if not re.fullmatch(r"[0-9a-f]{32}", trace_id):
        raise TraceError("missing or malformed capture id")
    if capture_id is not None and trace_id != capture_id:
        raise TraceError("trace capture id does not match the capture receipt")

    active_window: int | None = None
    active_region: str | None = None
    step = 0
    rows = 0
    windows = 0
    regions: set[str] = set()
    first_sequence: int | None = None
    last_sequence: int | None = None
    complete_sequences: list[tuple[int, int]] = []

    for line_number, line in enumerate(lines[1:], 2):
        if line.startswith("theron_skill_rank_window_begin "):
            if active_window is not None:
                raise TraceError(f"nested window at line {line_number}")
            record = fields(line, "theron_skill_rank_window_begin")
            if set(record) != {"window", "entry_pc"}:
                raise TraceError(f"unexpected begin fields at line {line_number}")
            active_window = integer(record["window"], "window")
            entry_pc = integer(record["entry_pc"], "entry_pc", 16)
            if entry_pc == 0x6EBA:
                active_region = "us"
            elif entry_pc == 0x66A7:
                active_region = "jp"
            else:
                raise TraceError(f"unexpected evaluator entry {entry_pc:04x}")
            step = 0
            windows += 1
            regions.add(active_region)
            continue
        if line.startswith("theron_skill_rank_instruction "):
            if active_window is None or active_region is None:
                raise TraceError(f"instruction outside a window at line {line_number}")
            record = fields(line, "theron_skill_rank_instruction")
            required = {
                "window", "step", "event_sequence", "logical_pc", "physical_pc",
                "opcode", "operand1", "operand2", "a", "x", "y", "p", "s",
                "return_pc", *(f"mpr{i}" for i in range(8)),
                *(f"b{x:x}" for x in range(1, 11)),
            }
            if set(record) != required:
                raise TraceError(f"unexpected instruction fields at line {line_number}")
            if integer(record["window"], "window") != active_window or \
               integer(record["step"], "step") != step:
                raise TraceError(f"non-contiguous window sequence at line {line_number}")
            logical = integer(record["logical_pc"], "logical_pc", 16)
            physical = integer(record["physical_pc"], "physical_pc", 16)
            mpr = integer(record[f"mpr{logical >> 13}"], "mpr", 16)
            if physical != (mpr << 13) | (logical & 0x1FFF):
                raise TraceError(f"logical/physical PC mismatch at line {line_number}")
            for key, value in record.items():
                if key.startswith("mpr") or key in {
                    "opcode", "operand1", "operand2", "a", "x", "y", "p", "s",
                    "return_pc", "b1", "b2", "b3", "b4", "b5", "b6", "b7",
                    "b8", "b9", "ba",
                }:
                    integer(value, key, 16)
            sequence = integer(record["event_sequence"], "event_sequence")
            if last_sequence is not None and sequence <= last_sequence:
                raise TraceError(f"event sequence regressed at line {line_number}")
            if first_sequence is None:
                first_sequence = sequence
            last_sequence = sequence
            if step == 0:
                expected = (0xB9, 0xCC if active_region == "us" else 0xCB, 0x2A)
                actual = tuple(integer(record[key], key, 16) for key in ("opcode", "operand1", "operand2"))
                if logical != (0x6EBA if active_region == "us" else 0x66A7) or actual != expected:
                    raise TraceError(f"candidate entry does not match the {active_region} static bytes")
            step += 1
            rows += 1
            continue
        if line.startswith("theron_skill_rank_window_end "):
            if active_window is None:
                raise TraceError(f"window end without begin at line {line_number}")
            record = fields(line, "theron_skill_rank_window_end")
            if record != {"window": str(active_window), "rows": "4096", "status": "complete"} or step != 4096:
                raise TraceError(f"incomplete window at line {line_number}")
            complete_sequences.append((first_sequence or 0, last_sequence or 0))
            active_window = None
            active_region = None
            continue
        if line == "theron_skill_rank_trace_end status=row-cap":
            raise TraceError("trace reached its global row cap")
        raise TraceError(f"unrecognized record at line {line_number}")

    if active_window is not None:
        raise TraceError("trace ends in an incomplete evaluator window")
    if not windows or windows > 8 or rows != windows * 4096:
        raise TraceError("trace has no complete evaluator window or exceeds bounds")
    return windows, regions, rows, first_sequence or 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path)
    parser.add_argument("--capture-id")
    args = parser.parse_args()
    try:
        windows, regions, rows, first_sequence = verify(args.trace, args.capture_id)
    except TraceError as error:
        print(f"THERON_SKILL_RANK_TRACE_INVALID: {error}", file=sys.stderr)
        return 2
    print("THERON_SKILL_RANK_TRACE_VALID")
    print(f"regions={','.join(sorted(regions))}")
    print(f"windows={windows}")
    print(f"instruction_rows={rows}")
    print(f"first_event_sequence={first_sequence}")
    print("claim=runtime evaluator address and instruction window only; rank semantics and media-bank ownership are not established")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
