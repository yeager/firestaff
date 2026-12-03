#!/usr/bin/env python3
"""Join actual BIOS branch successors to source-checked decision instructions."""

from __future__ import annotations

import argparse
import importlib.util
import re
from pathlib import Path


HEADER_PREFIX = (
    "source=mednafen-pce-fast-system-card-branch-successor-v2 "
    "event_sequence_source=TheronTraceCDSharedEventSequence "
)
HEADER_SUFFIX = " targets=e11d,e166,e16b,e1c4,e1ea limit=8192"
CAP = 8192
TARGETS = {"e11d", "e166", "e16b", "e1c4", "e1ea"}
EXPECTED_NEXT = {
    "e11d": {"e12c", "e11f"},
    "e166": {"e176", "e168"},
    "e16b": {"e174", "e16d"},
    "e1c4": {"e209", "e1c6"},
    "e1ea": {"e209", "e1ec"},
}
FIELDS = (
    "index", "event_sequence", "from_pc", "physical_pc", "next_pc",
    *(f"mpr{i}" for i in range(8)),
)


def load_decision_verifier():
    path = Path(__file__).with_name("verify_theron_syscard_decision_trace.py")
    spec = importlib.util.spec_from_file_location("theron_syscard_decision", path)
    if spec is None or spec.loader is None:
        raise ValueError("could not load the decision-trace verifier")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def parse_row(line: str, kind: str, line_number: int) -> dict[str, str]:
    parts = line.split()
    if not parts or parts[0] != kind:
        raise ValueError(f"line {line_number}: expected {kind} row")
    values: dict[str, str] = {}
    for item in parts[1:]:
        key, separator, value = item.partition("=")
        if not separator or key in values:
            raise ValueError(f"line {line_number}: malformed or duplicate field")
        values[key] = value
    return values


def decimal(values: dict[str, str], key: str, line_number: int) -> int:
    value = values.get(key, "")
    if not re.fullmatch(r"(?:0|[1-9][0-9]*)", value):
        raise ValueError(f"line {line_number}: malformed {key}")
    return int(value)


def verify(branch_path: Path, decision_path: Path, capture_id: str) -> dict[str, int]:
    if not re.fullmatch(r"[0-9a-fA-F]{32}", capture_id):
        raise ValueError("capture ID must contain 32 hexadecimal characters")

    decision_lines = decision_path.read_text(encoding="ascii").splitlines()
    decision_verifier = load_decision_verifier()
    decision_verifier.verify_lines(decision_lines)
    if not decision_lines[0].startswith("source=mednafen-pce-fast-system-card-decision-"):
        raise ValueError("paired trace is not a System Card decision trace")
    decision_rows: list[dict[str, str]] = []
    for line_number, line in enumerate(decision_lines[1:], 2):
        if line.startswith("decision "):
            row = parse_row(line, "decision", line_number)
            if row.get("logical_pc") in TARGETS:
                decision_rows.append(row)

    lines = branch_path.read_text(encoding="ascii").splitlines()
    expected_header = f"{HEADER_PREFIX}capture_id={capture_id}{HEADER_SUFFIX}"
    if not lines or lines[0] != expected_header:
        raise ValueError("branch-successor header or capture ID mismatch")
    rows = 0
    previous_event = -1
    used_decisions: set[int] = set()
    for line_number, line in enumerate(lines[1:], 2):
        if line == f"branch_successor_truncated cap={CAP}":
            raise ValueError("branch-successor trace is truncated")
        row = parse_row(line, "branch_successor", line_number)
        if tuple(row) != FIELDS:
            raise ValueError(f"line {line_number}: unexpected branch-successor fields")
        if decimal(row, "index", line_number) != rows:
            raise ValueError(f"line {line_number}: non-contiguous row index")
        event = decimal(row, "event_sequence", line_number)
        if event <= previous_event:
            raise ValueError(f"line {line_number}: non-increasing shared event sequence")
        previous_event = event
        pc = row["from_pc"]
        next_pc = row["next_pc"]
        if pc not in TARGETS or next_pc not in EXPECTED_NEXT[pc]:
            raise ValueError(f"line {line_number}: impossible source or successor PC")
        if not re.fullmatch(r"[0-9a-f]{6}", row["physical_pc"]):
            raise ValueError(f"line {line_number}: malformed physical PC")
        if not re.fullmatch(r"[0-9a-f]{4}", pc) or not re.fullmatch(r"[0-9a-f]{4}", next_pc):
            raise ValueError(f"line {line_number}: malformed logical PC")
        mprs = [row[f"mpr{i}"] for i in range(8)]
        if any(not re.fullmatch(r"[0-9a-f]{2}", value) for value in mprs):
            raise ValueError(f"line {line_number}: malformed MPR mapping")
        if mprs[7] != "00":
            raise ValueError(f"line {line_number}: branch did not execute in System Card BIOS")
        logical = int(pc, 16)
        mapped = (int(mprs[logical >> 13], 16) << 13) | (logical & 0x1FFF)
        if int(row["physical_pc"], 16) != mapped:
            raise ValueError(f"line {line_number}: logical/physical PC mapping mismatch")

        candidates = [
            (index, decision)
            for index, decision in enumerate(decision_rows)
            if index not in used_decisions
            and decision["logical_pc"] == pc
            and decision["physical_pc"] == row["physical_pc"]
            and int(decision["event_sequence"]) < event
        ]
        if not candidates:
            raise ValueError(f"line {line_number}: no preceding source-checked decision row")
        decision_index, _ = max(candidates, key=lambda pair: int(pair[1]["event_sequence"]))
        used_decisions.add(decision_index)
        rows += 1
        if rows >= CAP:
            raise ValueError("branch-successor trace reached its row cap")
    if rows == 0:
        raise ValueError("branch-successor trace contains no selected branch rows")
    return {"rows": rows, "joined_decisions": len(used_decisions)}


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("trace", type=Path)
    parser.add_argument("decision_trace", type=Path)
    parser.add_argument("--capture-id", required=True)
    args = parser.parse_args()
    try:
        result = verify(args.trace, args.decision_trace, args.capture_id)
    except (OSError, UnicodeError, ValueError) as error:
        print(f"FAIL: {error}")
        return 1
    print(
        "PASS: System Card branch-successor "
        f"rows={result['rows']} joined_decisions={result['joined_decisions']}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
