#!/usr/bin/env python3
"""Join a D365 branch-follow receipt to its exact BaseRAM operand read."""

from __future__ import annotations

import re
import sys
from pathlib import Path


HEADER = "source=mednafen-pce-fast-d365-follow-v1 event_sequence_source=TheronTraceCDSharedEventSequence instrumentation=FIRESTAFF_THERON_PCE_FAST_D365_FOLLOW_TRACE_V1"
FIELDS = re.compile(r"([a-z0-9_]+)=([^ ]+)")


def fail(message: str) -> int:
    print(f"FAIL: {message}", file=sys.stderr)
    return 2


def fields(line: str) -> dict[str, str]:
    return dict(FIELDS.findall(line))


def main() -> int:
    if len(sys.argv) != 3:
        return fail("usage: verify_theron_pce_fast_d365_follow_trace.py D365_TRACE MAIN_RAM_CONSUMER_TRACE")
    try:
        follow_lines = Path(sys.argv[1]).read_text(encoding="ascii").splitlines()
        consumer_lines = Path(sys.argv[2]).read_text(encoding="ascii").splitlines()
    except (OSError, UnicodeError) as exc:
        return fail(f"cannot read trace input: {exc}")
    if not follow_lines or follow_lines[0] != HEADER:
        return fail("missing D365 follow trace header")
    end = next((fields(line) for line in follow_lines if line.startswith("d365_follow_end ")), None)
    start = next((fields(line) for line in follow_lines if line.startswith("d365_follow_start ")), None)
    steps = [fields(line) for line in follow_lines if line.startswith("d365_follow_step ")]
    successor = next((fields(line) for line in follow_lines if line.startswith("d365_follow_successor ")), None)
    if not start or len(steps) != 2 or not successor or not end:
        return fail("trace does not contain one start, two ordered instruction steps, a successor, and an end")
    try:
        start_event = int(start["event_sequence"])
        step1_event = int(steps[0]["event_sequence"])
        step2_event = int(steps[1]["event_sequence"])
        successor_event = int(successor["event_sequence"])
        operand_event = int(steps[0]["operand_event_sequence"])
        accumulator = int(steps[0]["a"], 16)
        branch_flags = int(steps[1]["zn_flags"], 16)
        actual_successor = int(successor["logical_pc"], 16)
        expected_successor = int(successor["expected_pc"], 16)
    except (KeyError, ValueError):
        return fail("malformed event, register, or branch fields")
    if start.get("logical_pc") != "d365" or start.get("code_bytes") != "a5c9c9fff051c900":
        return fail("D365 start is not the expected authentic code window")
    if steps[0].get("stage") != "1" or steps[0].get("logical_pc") != "d367" or steps[0].get("opcode") != "c9":
        return fail("first step is not the $D367 CMP #$FF")
    if steps[1].get("stage") != "2" or steps[1].get("logical_pc") != "d369" or steps[1].get("code_bytes", "")[:4] != "f051":
        return fail("second step is not the source-matched $D369 BEQ $D3BC")
    if any(step.get("match") != "1" for step in steps):
        return fail("one or more source-checked steps did not match")
    if not (start_event < operand_event < step1_event < step2_event < successor_event):
        return fail("shared event sequence does not order LDA operand read and branch successor")
    if operand_event != start_event + 1:
        return fail("D365 operand read is not the immediate shared-event successor of its fetch")
    if ((branch_flags & 0xFF) == 0) != (accumulator == 0xFF):
        return fail("$D367 CMP #$FF zero flag disagrees with the captured $C9 accumulator")
    expected_by_flags = 0xD3BC if (branch_flags & 0xFF) == 0 else 0xD36B
    if expected_successor != expected_by_flags or actual_successor != expected_successor:
        return fail("observed successor disagrees with the PCE Fast lazy-Z branch condition")
    if successor.get("match") != "1" or end.get("status") != "complete":
        return fail("observer did not finish on the branch-selected immediate successor")

    operand_rows = []
    for line in consumer_lines:
        if not line.startswith("main_ram_consumer_read "):
            continue
        row = fields(line)
        try:
            if (int(row.get("event_sequence", "-1")) == operand_event and
                    int(row.get("logical_address", "-1"), 16) == 0x20C9 and
                    int(row.get("physical_address", "-1"), 16) == 0x1F00C9 and
                    int(row.get("reader_pc", "-1"), 16) == 0xD365):
                operand_rows.append(row)
        except ValueError:
            return fail("malformed main-RAM consumer trace row")
    if len(operand_rows) != 1:
        return fail(f"expected one D365 $20C9 operand read at event {operand_event}, found {len(operand_rows)}")
    if int(operand_rows[0]["value"], 16) != accumulator:
        return fail("D365 accumulator does not equal the same-event-sequence $20C9 operand")
    target_truncation = [line for line in consumer_lines if line.startswith("main_ram_consumer_truncated=") and "offset=20c9" in line.lower()]
    if target_truncation:
        return fail("consumer trace reports truncation for $20C9")
    print(f"PASS: operand_event={operand_event} value=${accumulator:02X} branch_event={step2_event} successor=${actual_successor:04X} source_window_matches=1")
    print("LIMIT: runtime source-copy identity, field semantics, gameplay effect, and handoff remain unproven")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
