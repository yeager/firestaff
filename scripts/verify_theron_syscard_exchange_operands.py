#!/usr/bin/env python3
"""Join BIOS response-scan operands to authenticated instructions and branches."""

from __future__ import annotations

import argparse
import importlib.util
import re
from pathlib import Path


CAP = 8192
HEADER_PREFIX = (
    "source=mednafen-pce-fast-theron-syscard-exchange-operands-v2 "
    "event_sequence_source=TheronTraceCDSharedEventSequence "
)
HEADER_SUFFIX = " limit=8192 pcs=e1c2,e1e8"


def load_verifier(name: str, filename: str):
    spec = importlib.util.spec_from_file_location(name, Path(__file__).with_name(filename))
    if spec is None or spec.loader is None:
        raise ValueError(f"could not load {filename}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def fields(line: str, kind: str, number: int) -> dict[str, str]:
    parts = line.split()
    if not parts or parts[0] != kind:
        raise ValueError(f"line {number}: expected {kind}")
    result: dict[str, str] = {}
    for part in parts[1:]:
        key, separator, value = part.partition("=")
        if not separator or key in result:
            raise ValueError(f"line {number}: malformed or duplicate field")
        result[key] = value
    return result


def number(row: dict[str, str], key: str, base: int = 16) -> int:
    try:
        return int(row[key], base)
    except (KeyError, ValueError) as error:
        raise ValueError(f"missing or malformed {key}") from error


def pair(row: dict[str, str], key: str) -> tuple[int, int]:
    try:
        values = tuple(int(value, 16) for value in row[key].split(","))
    except (KeyError, ValueError) as error:
        raise ValueError(f"missing or malformed {key}") from error
    if len(values) != 2 or any(value > 0xFF for value in values):
        raise ValueError(f"invalid byte pair {key}")
    return values  # type: ignore[return-value]


def verify(trace: Path, decisions: Path, branches: Path, capture_id: str) -> dict[str, int]:
    if not re.fullmatch(r"[0-9a-fA-F]{32}", capture_id):
        raise ValueError("capture ID must contain 32 hexadecimal characters")

    decision_lines = decisions.read_text(encoding="ascii").splitlines()
    decision_verifier = load_verifier("theron_syscard_decision", "verify_theron_syscard_decision_trace.py")
    decision_verifier.verify_lines(decision_lines)
    decision_rows = [
        fields(line, "decision", index)
        for index, line in enumerate(decision_lines[1:], 2)
        if line.startswith("decision ")
    ]
    branch_verifier = load_verifier("theron_syscard_branch", "verify_theron_syscard_branch_successor.py")
    branch_result = branch_verifier.verify(branches, decisions, capture_id)
    if branch_result["rows"] == 0:
        raise ValueError("paired branch-successor trace is empty")
    branch_lines = branches.read_text(encoding="ascii").splitlines()
    branch_rows = [
        fields(line, "branch_successor", index)
        for index, line in enumerate(branch_lines[1:], 2)
        if line.startswith("branch_successor ")
    ]

    lines = trace.read_text(encoding="ascii").splitlines()
    header = f"{HEADER_PREFIX}capture_id={capture_id}{HEADER_SUFFIX}"
    if not lines or lines[0] != header:
        raise ValueError("exchange-operand schema or capture ID mismatch")
    rows = 0
    compared = scanned = 0
    previous_event = -1
    joined_decisions: set[int] = set()
    joined_branches: set[int] = set()
    for line_number, line in enumerate(lines[1:], 2):
        if line == f"exchange_operand_truncated cap={CAP}":
            raise ValueError("exchange-operand trace is truncated")
        kind = line.split(maxsplit=1)[0] if line else ""
        if kind not in {"exchange_compare", "exchange_scan"}:
            raise ValueError(f"line {line_number}: unexpected record {kind}")
        row = fields(line, kind, line_number)
        expected_pc = "e1c2" if kind == "exchange_compare" else "e1e8"
        if row.get("logical_pc") != expected_pc or number(row, "index", 10) != rows:
            raise ValueError(f"line {line_number}: wrong PC or non-contiguous index")
        event = number(row, "event_sequence", 10)
        if event <= previous_event:
            raise ValueError(f"line {line_number}: non-increasing event sequence")
        previous_event = event
        mprs = [number(row, f"mpr{i}") for i in range(8)]
        if mprs[7] != 0:
            raise ValueError(f"line {line_number}: PC is not mapped to System Card BIOS")
        decision_pc = expected_pc
        matching_decisions = [
            (index, candidate)
            for index, candidate in enumerate(decision_rows)
            if candidate.get("logical_pc") == decision_pc
            and int(candidate["event_sequence"]) < event
            and int(candidate["mpr7"], 16) == 0
            and int(candidate["physical_pc"], 16) == 0x1C2 + (0x26 if expected_pc == "e1e8" else 0)
        ]
        if not matching_decisions:
            raise ValueError(f"line {line_number}: no source-checked decision instruction")
        decision_index, decision = max(matching_decisions, key=lambda item: int(item[1]["event_sequence"]))
        if decision_index in joined_decisions:
            raise ValueError(f"line {line_number}: duplicate decision join")
        joined_decisions.add(decision_index)

        expected_branch = "e1c4" if kind == "exchange_compare" else "e1ea"
        branch_candidates = [
            (index, candidate)
            for index, candidate in enumerate(branch_rows)
            if candidate.get("from_pc") == expected_branch
            and int(candidate["event_sequence"]) > event
            and int(candidate["mpr7"], 16) == 0
        ]
        if not branch_candidates:
            raise ValueError(f"line {line_number}: no following source-joined branch successor")
        branch_index, branch = min(branch_candidates, key=lambda item: int(item[1]["event_sequence"]))
        if branch_index in joined_branches:
            raise ValueError(f"line {line_number}: duplicate branch join")
        joined_branches.add(branch_index)

        if number(row, "pointer_mpr") != mprs[1]:
            raise ValueError(f"line {line_number}: zero-page MPR receipt disagrees")
        expected_mask = 0x0F if kind == "exchange_compare" else 0x05
        if number(row, "valid_mask") != expected_mask:
            raise ValueError(f"line {line_number}: operand mapping is incomplete")
        remaining = number(row, "remaining")
        if kind == "exchange_compare":
            left_bytes = pair(row, "left_pointer_bytes")
            right_bytes = pair(row, "right_pointer_bytes")
            left_pointer = (left_bytes[1] << 8) | left_bytes[0]
            right_pointer = (right_bytes[1] << 8) | right_bytes[0]
            if number(row, "left_pointer") != left_pointer or number(row, "right_pointer") != right_pointer:
                raise ValueError(f"line {line_number}: pointer byte order mismatch")
            if number(row, "left_logical") != left_pointer or number(row, "right_logical") != right_pointer:
                raise ValueError(f"line {line_number}: indirect effective address mismatch")
            if number(row, "left_value") != number(row, "a"):
                raise ValueError(f"line {line_number}: A does not match the first CMP operand")
            for prefix in ("left", "right"):
                logical = number(row, f"{prefix}_logical")
                slot = logical >> 13
                mpr = number(row, f"{prefix}_mpr")
                physical = number(row, f"{prefix}_physical")
                if mpr != mprs[slot] or physical != (mpr << 13) | (logical & 0x1FFF):
                    raise ValueError(f"line {line_number}: {prefix} operand mapping mismatch")
            if remaining == 0:
                raise ValueError(f"line {line_number}: compare counter is already zero")
            equal = number(row, "left_value") == number(row, "right_value")
            expected_next = "e1c6" if equal else "e209"
            if branch.get("next_pc") != expected_next:
                raise ValueError(f"line {line_number}: compare operand disagrees with actual branch")
            compared += 1
        else:
            pointer_bytes = pair(row, "pointer_bytes")
            pointer = (pointer_bytes[1] << 8) | pointer_bytes[0]
            scan_y = number(row, "y")
            if scan_y > 0xFF:
                raise ValueError(f"line {line_number}: invalid Y register value")
            if number(row, "pointer") != pointer or number(row, "logical") != pointer:
                raise ValueError(f"line {line_number}: unindexed scan address mismatch")
            logical = number(row, "logical")
            mpr = number(row, "data_mpr")
            if mpr != mprs[logical >> 13] or number(row, "physical") != (mpr << 13) | (logical & 0x1FFF):
                raise ValueError(f"line {line_number}: scanned-byte mapping mismatch")
            if remaining == 0:
                raise ValueError(f"line {line_number}: scan counter is already zero")
            zero = number(row, "data_value") == 0
            expected_next = "e1ec" if zero else "e209"
            if branch.get("next_pc") != expected_next:
                raise ValueError(f"line {line_number}: scanned byte disagrees with actual branch")
            scanned += 1
        rows += 1
        if rows >= CAP:
            raise ValueError("exchange-operand trace reached its row cap")

    if rows == 0:
        raise ValueError("exchange-operand trace contains no comparison or scan rows")
    return {"operand_rows": rows, "comparisons": compared, "scanned_bytes": scanned}


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("trace", type=Path)
    parser.add_argument("decision_trace", type=Path)
    parser.add_argument("branch_trace", type=Path)
    parser.add_argument("--capture-id", required=True)
    args = parser.parse_args()
    try:
        result = verify(args.trace, args.decision_trace, args.branch_trace, args.capture_id)
    except (OSError, UnicodeError, ValueError) as error:
        print(f"FAIL: {error}")
        return 1
    print(
        "PASS: System Card exchange operands "
        f"operand_rows={result['operand_rows']} comparisons={result['comparisons']} "
        f"scanned_bytes={result['scanned_bytes']} source_and_branch_joins=complete"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
