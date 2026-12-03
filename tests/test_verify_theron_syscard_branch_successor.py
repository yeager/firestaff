#!/usr/bin/env python3
"""Exercise the branch-successor verifier's source-join and rejection gates."""

from __future__ import annotations

import importlib.util
from pathlib import Path
import tempfile


REPO = Path(__file__).resolve().parents[1]
VERIFIER = REPO / "scripts/verify_theron_syscard_branch_successor.py"
DECISION_VERIFIER = REPO / "scripts/verify_theron_syscard_decision_trace.py"
CAPTURE_ID = "0123456789abcdef0123456789abcdef"


def load(path: Path, name: str):
    spec = importlib.util.spec_from_file_location(name, path)
    assert spec and spec.loader
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def decision_row(index: int, event: int, pc: str, instruction: str) -> str:
    logical = int(pc, 16)
    physical = logical & 0x1FFF
    bytes_value = instruction.ljust(8, "0")
    physical_bytes = ",".join(f"{physical + offset:06x}" for offset in range(4))
    registers = " ".join(f"mpr{i}=00" for i in range(8))
    return (
        f"decision index={index} event_sequence={event} logical_pc={pc} "
        f"physical_pc={physical:06x} bytes={bytes_value} "
        f"physical_bytes={physical_bytes} valid_mask=f a=00 x=00 y=00 sp=ff p=00 {registers}"
    )


def branch_row(index: int, event: int, pc: str, next_pc: str) -> str:
    logical = int(pc, 16)
    physical = logical & 0x1FFF
    registers = " ".join(f"mpr{i}=00" for i in range(8))
    return (
        f"branch_successor index={index} event_sequence={event} from_pc={pc} "
        f"physical_pc={physical:06x} next_pc={next_pc} {registers}"
    )


def main() -> None:
    verifier = load(VERIFIER, "branch_successor_verifier")
    decision_verifier = load(DECISION_VERIFIER, "decision_trace_verifier")
    with tempfile.TemporaryDirectory(prefix="theron-branch-successor-verify-") as name:
        root = Path(name)
        decisions = root / "decision.trace"
        branches = root / "branch.trace"
        decisions.write_text(
            "\n".join(
                [
                    decision_verifier.HEADER,
                    decision_row(0, 10, "e11d", "900d"),
                    decision_row(1, 20, "e166", "d00e"),
                    decision_row(2, 30, "e16b", "b007"),
                    decision_row(3, 40, "e1c4", "d043"),
                    decision_row(4, 50, "e1ea", "d01d"),
                    "",
                ]
            ),
            encoding="ascii",
        )
        header = (
            "source=mednafen-pce-fast-system-card-branch-successor-v2 "
            f"event_sequence_source=TheronTraceCDSharedEventSequence capture_id={CAPTURE_ID} "
            "targets=e11d,e166,e16b,e1c4,e1ea limit=8192"
        )
        valid_rows = [
            branch_row(0, 11, "e11d", "e12c"),
            branch_row(1, 21, "e166", "e168"),
            branch_row(2, 31, "e16b", "e174"),
            branch_row(3, 41, "e1c4", "e1c6"),
            branch_row(4, 51, "e1ea", "e209"),
        ]
        branches.write_text("\n".join([header, *valid_rows, ""]), encoding="ascii")
        assert verifier.verify(branches, decisions, CAPTURE_ID) == {
            "rows": 5,
            "joined_decisions": 5,
        }

        branches.write_text(
            "\n".join([header, branch_row(0, 11, "e11d", "e209"), ""]),
            encoding="ascii",
        )
        try:
            verifier.verify(branches, decisions, CAPTURE_ID)
        except ValueError as error:
            assert "impossible" in str(error)
        else:
            raise AssertionError("accepted an impossible branch successor")

        branches.write_text("\n".join([header, *valid_rows, ""]), encoding="ascii")
        try:
            verifier.verify(branches, decisions, "f" * 32)
        except ValueError as error:
            assert "capture ID mismatch" in str(error)
        else:
            raise AssertionError("accepted a mismatched capture ID")
    print("test_verify_theron_syscard_branch_successor: PASS")


if __name__ == "__main__":
    main()
