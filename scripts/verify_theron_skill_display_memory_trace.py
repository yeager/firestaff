#!/usr/bin/env python3
"""Verify same-run frame, instruction-fetch, and targeted RAM-read joins."""

from __future__ import annotations

import argparse
import hashlib
import re
import sys
from pathlib import Path


class TraceError(ValueError):
    pass


def parse_fields(line: str, kind: str | None = None) -> dict[str, str]:
    parts = line.split()
    if kind is not None:
        if not parts or parts[0] != kind:
            raise TraceError(f"expected {kind} row")
        parts = parts[1:]
    result: dict[str, str] = {}
    for item in parts:
        if "=" not in item:
            raise TraceError(f"malformed field {item!r}")
        key, value = item.split("=", 1)
        if not key or key in result or not value:
            raise TraceError(f"duplicate or empty field {item!r}")
        result[key] = value
    return result


def read_lines(path: Path) -> list[str]:
    try:
        return path.read_text(encoding="ascii").splitlines()
    except (OSError, UnicodeError) as error:
        raise TraceError(f"cannot read {path}: {error}") from error


def read_kv_receipt(path: Path, header: str) -> dict[str, str]:
    lines = read_lines(path)
    if not lines or lines[0] != header:
        raise TraceError(f"unrecognized receipt header in {path}")
    result: dict[str, str] = {}
    for line in lines[1:]:
        if not line:
            continue
        key, sep, value = line.partition("=")
        if not sep or not key or key in result:
            raise TraceError(f"malformed receipt field in {path}: {line!r}")
        result[key] = value
    return result


def verify(
    frame_window: Path,
    memory_trace: Path,
    frame_receipt: Path,
    input_receipt: Path,
    transition: Path,
) -> tuple[str, int, int]:
    transition_data = read_kv_receipt(
        transition, "source=authentic-mednafen-transition-receipt"
    )
    capture_id = transition_data.get("capture_id", "")
    if not re.fullmatch(r"[0-9a-f]{32}", capture_id):
        raise TraceError("transition receipt has no valid capture id")
    if transition_data.get("transition") != "missing":
        raise TraceError("expected state-only evidence with no cold transition")
    if transition_data.get("mednafen_module") != "pce_fast":
        raise TraceError("capture did not use PCE Fast")
    if transition_data.get("main_ram_consumer_target_range_truncated") != "0":
        raise TraceError("target-range consumer stream is truncated")
    if transition_data.get("pce_fast_frame_snapshot_frame") != "350":
        raise TraceError("transition does not bind the requested frame-350 snapshot")
    receipt_hash = hashlib.sha256(frame_receipt.read_bytes()).hexdigest()
    if transition_data.get("pce_fast_frame_snapshot_receipt_sha256") != receipt_hash:
        raise TraceError("frame receipt hash does not match the transition receipt")

    frame_data = read_kv_receipt(
        frame_receipt, "FIRESTAFF_THERON_PCE_FAST_VDC_FRAME_RECEIPT_V1"
    )
    if frame_data.get("rendered_frame") != "350" or \
       frame_data.get("input_script_frame") != "350":
        raise TraceError("rendered frame is not aligned with scripted input frame 350")

    input_data = read_kv_receipt(
        input_receipt, "source=mednafen-scripted-input-consumption-v1"
    )
    if input_data.get("scripted_input_events") != "5" or \
       input_data.get("event_frames_followed_by_controller_read") != "5" or \
       input_data.get("event_frames_with_scripted_mask_read") != "5":
        raise TraceError("the five scripted events are not all poll-verified")

    instruction_lines = read_lines(frame_window)
    if not instruction_lines:
        raise TraceError("instruction window is empty")
    header = parse_fields(instruction_lines[0])
    if header.get("source") != "mednafen-pce-fast-theron-frame-instruction-window-v1" or \
       header.get("capture_id") != capture_id or \
       header.get("trigger_frame") != "340" or \
       header.get("event_sequence_source") != "TheronTraceCDSharedEventSequence":
        raise TraceError("instruction-window header does not match the capture")

    instructions: dict[tuple[int, int], dict[str, str]] = {}
    window_complete = False
    for line_number, line in enumerate(instruction_lines[1:], 2):
        if line.startswith("theron_frame_instruction_end "):
            end = parse_fields(line, "theron_frame_instruction_end")
            if end != {"status": "complete", "rows": "262144"}:
                raise TraceError(f"unexpected instruction-window end at line {line_number}")
            window_complete = True
            continue
        row = parse_fields(line, "theron_frame_instruction")
        if row.get("frame") != "340":
            continue
        try:
            sequence = int(row["event_sequence"])
            logical_pc = int(row["logical_pc"], 16)
        except (KeyError, ValueError) as error:
            raise TraceError(f"invalid instruction row at line {line_number}") from error
        instructions[(sequence, logical_pc)] = row
    if not window_complete:
        raise TraceError("instruction window did not finish its configured row budget")

    memory_lines = read_lines(memory_trace)
    if not memory_lines or memory_lines[0] != \
       "source=mednafen-pce-fast-main-ram-consumer-read event_sequence_source=TheronTraceCDSharedEventSequence":
        raise TraceError("unrecognized main-RAM consumer trace header")

    expected = {
        (0xD588, 0x2E7A): (0x1F0E7A, 0x45, "ad7a2e"),
        (0xD59F, 0x2E1C): (0x1F0E1C, 0x00, "ac1c2e"),
    }
    matched: dict[tuple[int, int], set[int]] = {key: set() for key in expected}
    target_range_reads = 0
    for line_number, line in enumerate(memory_lines[1:], 2):
        if line.startswith("main_ram_consumer_truncated="):
            marker = parse_fields(line)
            if marker.get("main_ram_consumer_truncated") != "main_ram_sample_limit":
                raise TraceError(f"unexpected truncation marker at line {line_number}")
            continue
        if not line.startswith("main_ram_consumer_read "):
            raise TraceError(f"unexpected main-RAM row at line {line_number}")
        row = parse_fields(line, "main_ram_consumer_read")
        if row.get("sample_class") == "target_range":
            target_range_reads += 1
        try:
            pc = int(row["reader_pc"], 16)
            logical = int(row["logical_address"], 16)
            physical = int(row["physical_address"], 16)
            value = int(row["value"], 16)
            sequence = int(row["event_sequence"])
        except (KeyError, ValueError) as error:
            raise TraceError(f"invalid main-RAM row at line {line_number}") from error
        key = (pc, logical)
        if key not in expected:
            continue
        expected_physical, expected_value, opcode = expected[key]
        if row.get("sample_class") != "target_range" or \
           physical != expected_physical or \
           not row.get("reader_code_bytes", "").startswith(opcode):
            raise TraceError(f"unexpected target read at line {line_number}")
        fetch = instructions.get((sequence - 1, pc))
        if fetch is None:
            continue
        if fetch.get("opcode") != opcode[:2] or \
           not fetch.get("bytes", "").startswith(opcode) or value != expected_value:
            raise TraceError(f"instruction/read join mismatch at line {line_number}")
        matched[key].add(sequence)

    if transition_data.get("main_ram_consumer_target_range_reads") != str(target_range_reads):
        raise TraceError("target-range read count does not match the transition receipt")

    for key, sequences in matched.items():
        if len(sequences) < 2:
            raise TraceError(
                f"expected two same-frame instruction/read joins at "
                f"PC ${key[0]:04X} address ${key[1]:04X}, found {len(sequences)}"
            )
    return capture_id, len(matched[(0xD588, 0x2E7A)]), len(matched[(0xD59F, 0x2E1C)])


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--frame-window", type=Path, required=True)
    parser.add_argument("--main-ram-trace", type=Path, required=True)
    parser.add_argument("--frame-receipt", type=Path, required=True)
    parser.add_argument("--input-receipt", type=Path, required=True)
    parser.add_argument("--transition", type=Path, required=True)
    args = parser.parse_args()
    try:
        capture_id, d588, d59f = verify(
            args.frame_window,
            args.main_ram_trace,
            args.frame_receipt,
            args.input_receipt,
            args.transition,
        )
    except (TraceError, OSError) as error:
        print(f"THERON_SKILL_DISPLAY_MEMORY_TRACE_INVALID: {error}", file=sys.stderr)
        return 2
    print("THERON_SKILL_DISPLAY_MEMORY_TRACE_VALID")
    print(f"capture_id={capture_id}")
    print(f"d588_to_2e7a_same_frame_joins={d588}")
    print(f"d59f_to_2e1c_same_frame_joins={d59f}")
    print("claim=bounded state-only read/fetch/frame correlation; XP meaning, source-copy ownership, cold handoff, and native parity remain unproven")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
