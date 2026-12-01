#!/usr/bin/env python3
"""Verify the authentic JP System Card 74-byte compare operand trace."""

from __future__ import annotations

import argparse
import hashlib
from pathlib import Path


HEADER = (
    "source=mednafen-pce-fast-theron-syscard-compare-v2 "
    "event_sequence_source=TheronTraceCDSharedEventSequence arm_pc=e206 "
    "compare_pc=2b3b expected_iterations=74 terminals=e209,ec05"
)
TRACK02_MD5 = "b7afb338ad31be1025b53f9aff12d73a"


def fail(message: str) -> None:
    raise ValueError(message)


def parse_fields(line: str, kind: str, line_number: int) -> dict[str, str]:
    parts = line.split()
    if not parts or parts[0] != kind:
        fail(f"line {line_number}: expected {kind} record")
    fields: dict[str, str] = {}
    for part in parts[1:]:
        if "=" not in part:
            fail(f"line {line_number}: malformed {kind} field")
        key, value = part.split("=", 1)
        if key in fields:
            fail(f"line {line_number}: duplicate {kind} field {key}")
        fields[key] = value
    return fields


def integer(fields: dict[str, str], key: str, base: int = 16) -> int:
    try:
        return int(fields[key], base)
    except (KeyError, ValueError) as error:
        raise ValueError(f"invalid or missing {key} field") from error


def verify(trace_path: Path, track02_path: Path) -> tuple[int, str]:
    lines = trace_path.read_text(encoding="ascii").splitlines()
    if not lines or lines[0] != HEADER:
        fail("unexpected compare-trace schema")
    if hashlib.md5(track02_path.read_bytes()).hexdigest() != TRACK02_MD5:
        fail("Track 02 is not the authenticated JP raw BIN")
    if len(lines) < 3:
        fail("incomplete compare trace")

    arm = parse_fields(lines[1], "compare_trace_arm", 2)
    if arm.get("pc") != "e206":
        fail("trace is not armed at $E206")
    previous_event = integer(arm, "event_sequence", 10)
    operands: dict[int, tuple[int, dict[str, str]]] = {}
    results: dict[int, tuple[int, dict[str, str]]] = {}
    loop_results: dict[int, tuple[int, dict[str, str]]] = {}
    terminal: dict[str, str] | None = None
    observed_left = bytearray()
    observed_right = bytearray()

    for line_number, line in enumerate(lines[2:], 3):
        kind = line.split(maxsplit=1)[0] if line else ""
        fields = parse_fields(line, kind, line_number)
        event = integer(fields, "event_sequence", 10)
        if event <= previous_event:
            fail(f"line {line_number}: event sequence is not increasing")
        previous_event = event

        if kind == "compare_operand":
            index = integer(fields, "index", 10)
            if index in operands:
                fail(f"line {line_number}: duplicate compare operand index")
            if fields.get("logical_pc") != "2b3b":
                fail(f"line {line_number}: operand record is at the wrong PC")
            if integer(fields, "ptr_valid_mask") != 0xF or integer(fields, "operand_valid_mask") != 3:
                fail(f"line {line_number}: compare operand mapping is incomplete")
            left_pointer = integer(fields, "left_pointer")
            right_pointer = integer(fields, "right_pointer")
            y = integer(fields, "y")
            left_logical = (left_pointer + y) & 0xFFFF
            right_logical = (right_pointer + y) & 0xFFFF
            if left_pointer != 0x3020 or right_pointer != 0xDFB6:
                fail(f"line {line_number}: compare zero-page pointers differ from source")
            if integer(fields, "left_logical") != left_logical or integer(fields, "right_logical") != right_logical:
                fail(f"line {line_number}: effective operand address disagrees with pointer and Y")

            pointer_bytes = [int(value, 16) for value in fields["left_pointer_bytes"].split(",")]
            right_pointer_bytes = [int(value, 16) for value in fields["right_pointer_bytes"].split(",")]
            if len(pointer_bytes) != 2 or pointer_bytes != [0x20, 0x30]:
                fail(f"line {line_number}: left pointer bytes disagree with $3020")
            if len(right_pointer_bytes) != 2 or right_pointer_bytes != [0xB6, 0xDF]:
                fail(f"line {line_number}: right pointer bytes disagree with $DFB6")
            pointer_mpr = integer(fields, "pointer_mpr")
            left_pointer_physical = [
                int(value, 16) for value in fields["left_pointer_physical"].split(",")
            ]
            right_pointer_physical = [
                int(value, 16) for value in fields["right_pointer_physical"].split(",")
            ]
            expected_pointer_physical = [
                (pointer_mpr << 13) | offset for offset in (0xFA, 0xFB)
            ]
            if left_pointer_physical != expected_pointer_physical:
                fail(f"line {line_number}: left zero-page pointer physical mapping is invalid")
            expected_pointer_physical = [
                (pointer_mpr << 13) | offset for offset in (0xFC, 0xFD)
            ]
            if right_pointer_physical != expected_pointer_physical:
                fail(f"line {line_number}: right zero-page pointer physical mapping is invalid")

            for side, logical in (("left", left_logical), ("right", right_logical)):
                slot = logical >> 13
                mpr = integer(fields, f"{side}_mpr")
                physical = integer(fields, f"{side}_physical")
                expected_physical = (mpr << 13) | (logical & 0x1FFF)
                if physical != expected_physical:
                    fail(f"line {line_number}: {side} physical address disagrees with MPR mapping")
                if slot not in range(8):
                    fail(f"line {line_number}: invalid {side} MPR slot")

            left_value = integer(fields, "left_value")
            right_value = integer(fields, "right_value")
            if integer(fields, "a") != left_value:
                fail(f"line {line_number}: accumulator does not match the loaded left operand")
            if left_value != right_value:
                fail(f"line {line_number}: compared runtime bytes are not equal")
            observed_left.append(left_value)
            observed_right.append(right_value)
            operands[index] = (event, fields)
        elif kind == "compare_result":
            index = integer(fields, "index", 10)
            if index in results:
                fail(f"line {line_number}: duplicate comparison result")
            if fields.get("outcome") != "equal" or fields.get("next_pc") != "2b40":
                fail(f"line {line_number}: comparison did not take the equal branch")
            results[index] = (event, fields)
        elif kind == "compare_loop_result":
            index = integer(fields, "index", 10)
            if index in loop_results:
                fail(f"line {line_number}: duplicate loop result")
            expected_outcome = "exit" if index == 73 else "continue"
            expected_pc = "2b44" if index == 73 else "2b39"
            if fields.get("outcome") != expected_outcome or fields.get("next_pc") != expected_pc:
                fail(f"line {line_number}: incorrect loop branch result")
            loop_results[index] = (event, fields)
        elif kind == "compare_trace_terminal":
            if terminal is not None:
                fail(f"line {line_number}: duplicate terminal record")
            terminal = fields
        else:
            fail(f"line {line_number}: unexpected trace record {kind}")

    expected_indexes = set(range(74))
    if set(operands) != expected_indexes:
        fail(f"expected 74 operand records, found {len(operands)}")
    if set(results) != expected_indexes:
        fail(f"expected 74 equal-branch results, found {len(results)}")
    if set(loop_results) != expected_indexes:
        fail(f"expected 74 loop-branch results, found {len(loop_results)}")
    for index in range(74):
        operand_event = operands[index][0]
        result_event = results[index][0]
        loop_event = loop_results[index][0]
        if not operand_event < result_event < loop_event:
            fail(f"compare iteration {index}: operand, compare, loop event order is invalid")
    if terminal is None or terminal.get("pc") != "ec05" or integer(terminal, "compares", 10) != 74:
        fail("trace did not complete at $EC05 after exactly 74 comparisons")
    if observed_left != observed_right:
        fail("runtime operand byte sequences differ")
    matches: list[int] = []
    raw_media = track02_path.read_bytes()
    cursor = 0
    while (offset := raw_media.find(observed_right, cursor)) >= 0:
        matches.append(offset)
        cursor = offset + 1
    if matches != [0x81360]:
        fail(f"runtime operand sequence is not unique at authentic Track 02 offset $81360: {matches}")
    return len(operands), terminal["pc"]


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("trace", type=Path)
    parser.add_argument("track02", type=Path)
    args = parser.parse_args()
    try:
        compares, terminal_pc = verify(args.trace, args.track02)
    except (OSError, UnicodeError, ValueError) as error:
        raise SystemExit(f"FAIL: {error}") from error
    print(
        f"PASS: equal_operand_pairs={compares} equal_branches={compares} "
        f"loop_exit_pc=2b44 terminal_pc={terminal_pc} "
        "unique_track02_source_offset=81360 authentic_jp_track02=yes"
    )


if __name__ == "__main__":
    main()
