#!/usr/bin/env python3
"""Verify authentic TAI execution bytes and BaseRAM destination writes."""

from __future__ import annotations

import re
import sys
from pathlib import Path


TAI_HEADER = (
    "source=mednafen-pce-fast-theron-tai-source-window-v1 "
    "event_sequence_source=TheronTraceCDSharedEventSequence "
    "instrumentation=FIRESTAFF_THERON_TAI_SOURCE_WINDOW_TRACE_V1"
)
WRITE_HEADER = (
    "source=mednafen-pce-fast-main-ram-target-write-v2 "
    "event_sequence_source=TheronTraceCDSharedEventSequence"
)
FIELDS = re.compile(r"([a-z0-9_]+)=([^ ]+)")
INSTRUCTIONS = {
    "3809": {
        "code_bytes": "f385390020dc00",
        "source": 0x3985,
        "destination": 0x2000,
        "length": 0x00DC,
    },
    "3810": {
        "code_bytes": "f385390227fe10",
        "source": 0x3985,
        "destination": 0x2702,
        "length": 0x10FE,
    },
}


def fail(message: str) -> int:
    print(f"FAIL: {message}", file=sys.stderr)
    return 2


def fields(line: str) -> dict[str, str]:
    return dict(FIELDS.findall(line))


def parse_int(row: dict[str, str], key: str, *, base: int = 16) -> int:
    return int(row[key], base)


def main() -> int:
    if len(sys.argv) != 3:
        return fail(
            "usage: verify_theron_pce_fast_tai_source_window.py "
            "TAI_TRACE MAIN_RAM_TARGET_WRITE_TRACE"
        )
    try:
        tai_lines = Path(sys.argv[1]).read_text(encoding="ascii").splitlines()
        write_lines = Path(sys.argv[2]).read_text(encoding="ascii").splitlines()
    except (OSError, UnicodeError) as exc:
        return fail(f"cannot read trace input: {exc}")
    if not tai_lines or not tai_lines[0].startswith(TAI_HEADER + " "):
        return fail("missing TAI source-window header")
    if not write_lines or not write_lines[0].startswith(WRITE_HEADER + " "):
        return fail("missing main-RAM target-write header")

    tai_header = fields(tai_lines[0])
    write_header = fields(write_lines[0])
    capture_id = tai_header.get("capture_id", "")
    if not re.fullmatch(r"[0-9a-f]{32}", capture_id):
        return fail("TAI trace lacks a valid capture ID")
    if write_header.get("capture_id") != capture_id:
        return fail("TAI and target-write sidecars have different capture IDs")
    if write_header.get("writer_pc_filter") != "3809,3810":
        return fail("target-write sidecar is not filtered to the two target TAI PCs")
    if write_header.get("range") != "1f0000-1f17ff":
        return fail("target-write sidecar does not cover the exact MPR1 destination span")

    starts: list[dict[str, str]] = []
    bytes_by_pc: dict[str, list[dict[str, str]]] = {pc: [] for pc in INSTRUCTIONS}
    for line in tai_lines[1:]:
        if line.startswith("tai_start "):
            starts.append(fields(line))
        elif line.startswith("tai_byte "):
            row = fields(line)
            pc = row.get("instruction_pc", "")
            if pc in bytes_by_pc:
                bytes_by_pc[pc].append(row)
    if not starts:
        return fail("no target TAI instruction start was observed")

    groups: list[tuple[str, dict[str, str], list[dict[str, str]]]] = []
    expected_start_counts = {pc: 0 for pc in INSTRUCTIONS}
    for index, start in enumerate(starts):
        pc = start.get("instruction_pc", "")
        if pc not in INSTRUCTIONS:
            return fail(f"unexpected TAI start PC ${pc}")
        expected = INSTRUCTIONS[pc]
        try:
            start_event = parse_int(start, "event_sequence", base=10)
            source = parse_int(start, "source")
            destination = parse_int(start, "destination")
            length = parse_int(start, "length")
        except (KeyError, ValueError):
            return fail("malformed TAI start row")
        if (start.get("code_valid") != "1" or
                start.get("code_bytes") != expected["code_bytes"] or
                source != expected["source"] or
                destination != expected["destination"] or
                length != expected["length"]):
            return fail(f"TAI instruction at ${pc} does not match the authenticated operand window")
        expected_start_counts[pc] += 1
        end_event = (
            parse_int(starts[index + 1], "event_sequence", base=10)
            if index + 1 < len(starts)
            else 1 << 64
        )
        rows = [
            row for row in bytes_by_pc[pc]
            if start_event < parse_int(row, "event_sequence", base=10) < end_event
        ]
        if len(rows) != length:
            return fail(
                f"TAI at ${pc} recorded {len(rows)} of {length} transfer bytes"
            )
        groups.append((pc, start, rows))

    write_rows: list[dict[str, str]] = []
    for line in write_lines[1:]:
        if line.startswith("main_ram_target_write "):
            write_rows.append(fields(line))
        elif line.startswith("main_ram_target_write_truncated"):
            return fail("target-write sidecar is truncated")
    write_events_by_key: dict[tuple[int, int, str], list[int]] = {}
    try:
        for write in write_rows:
            key = (
                parse_int(write, "physical_address"),
                parse_int(write, "value"),
                write["writer_pc"],
            )
            write_events_by_key.setdefault(key, []).append(
                parse_int(write, "event_sequence", base=10)
            )
    except (KeyError, ValueError):
        return fail("malformed target-write row")

    matched_writes = 0
    observed_bytes = 0
    previous_event = -1
    matched_write_events: set[int] = set()
    for pc, _start, rows in groups:
        expected = INSTRUCTIONS[pc]
        for index, row in enumerate(rows):
            try:
                event = parse_int(row, "event_sequence", base=10)
                source = parse_int(row, "row_source")
                source_physical = parse_int(row, "source_physical")
                destination = parse_int(row, "destination")
                destination_physical = parse_int(row, "destination_physical")
                alternating_bit = parse_int(row, "alternating_bit", base=10)
                value = parse_int(row, "value")
                remaining = parse_int(row, "remaining_length")
            except (KeyError, ValueError):
                return fail("malformed TAI byte row")
            expected_source = (expected["source"] + (index & 1)) & 0xFFFF
            expected_destination = (expected["destination"] + index) & 0xFFFF
            expected_source_physical = 0x1F0000 | (expected_source & 0x1FFF)
            expected_destination_physical = 0x1F0000 | (expected_destination & 0x1FFF)
            if event <= previous_event:
                return fail("TAI byte event sequence is not strictly increasing")
            previous_event = event
            if (source != expected_source or
                    source_physical != expected_source_physical or
                    destination != expected_destination or
                    destination_physical != expected_destination_physical or
                    alternating_bit != (index & 1) or
                    remaining != expected["length"] - index):
                return fail(f"TAI transfer addressing/alternate sequence mismatch at ${pc} row {index}")

            candidates = write_events_by_key.get(
                (expected_destination_physical, value, pc), []
            )
            following = [candidate for candidate in candidates if event < candidate < event + 4]
            if not following:
                return fail(
                    f"no later same-PC destination write matches TAI byte at event {event}"
                )
            if len(following) != 1:
                return fail(f"multiple target writes match TAI byte at event {event}")
            write_event = following[0]
            if write_event in matched_write_events:
                return fail(f"target-write event {write_event} matches multiple TAI byte observations")
            matched_write_events.add(write_event)
            matched_writes += 1
            observed_bytes += 1

    if not all(expected_start_counts.values()):
        return fail("capture did not execute both target TAI instructions")
    if len(write_rows) != matched_writes:
        return fail(
            f"filtered target-write rows={len(write_rows)} do not exactly match TAI byte rows={matched_writes}"
        )
    print(
        "PASS: "
        f"capture_id={capture_id} "
        f"TAI_3809={expected_start_counts['3809']} "
        f"TAI_3810={expected_start_counts['3810']} "
        f"byte_rows={observed_bytes} destination_write_joins={matched_writes}"
    )
    print("LIMIT: source buffer meaning, CD source occurrence, gameplay effect, and handoff remain unproven")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
