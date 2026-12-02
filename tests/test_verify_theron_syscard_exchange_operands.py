#!/usr/bin/env python3
"""Check exchange operand pairing and byte/branch consistency."""

from __future__ import annotations

import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
import verify_theron_syscard_decision_trace as decision  # noqa: E402
import verify_theron_syscard_exchange_operands as verifier  # noqa: E402
import verify_theron_syscard_branch_successor as branch_verifier  # noqa: E402


CAPTURE_ID = "0123456789abcdef0123456789abcdef"
MPRS = [0xFF, 0xF8, 0x80, 0x81, 0x82, 0x83, 0x01, 0x00]


def decision_row(index: int, event: int, pc: str) -> str:
    logical = int(pc, 16)
    physical = (MPRS[logical >> 13] << 13) | (logical & 0x1FFF)
    instruction = decision.SOURCE_BYTES[pc].ljust(8, "0")
    physical_bytes = [
        (MPRS[((logical + offset) & 0xFFFF) >> 13] << 13)
        | ((logical + offset) & 0x1FFF)
        for offset in range(4)
    ]
    return "decision " + " ".join([
        f"index={index}", f"event_sequence={event}", f"logical_pc={pc}",
        f"physical_pc={physical:06x}", f"bytes={instruction}",
        "physical_bytes=" + ",".join(f"{value:06x}" for value in physical_bytes),
        "valid_mask=f", "a=44", "x=00", "y=00", "sp=ff", "p=03",
        *(f"mpr{slot}={value:02x}" for slot, value in enumerate(MPRS)),
    ])


def branch_row(index: int, event: int, pc: str, next_pc: str) -> str:
    logical = int(pc, 16)
    physical = (MPRS[logical >> 13] << 13) | (logical & 0x1FFF)
    return "branch_successor " + " ".join([
        f"index={index}", f"event_sequence={event}", f"from_pc={pc}",
        f"physical_pc={physical:06x}", f"next_pc={next_pc}",
        *(f"mpr{slot}={value:02x}" for slot, value in enumerate(MPRS)),
    ])


def main() -> None:
    decisions = [
        decision.EXCHANGE_OPERAND_HEADER,
        decision_row(0, 10, "e1c2"),
        decision_row(1, 12, "e1c4"),
        decision_row(2, 20, "e1e8"),
        decision_row(3, 22, "e1ea"),
    ]
    branches = [
        branch_verifier.HEADER_PREFIX
        + f"capture_id={CAPTURE_ID}"
        + branch_verifier.HEADER_SUFFIX,
        branch_row(0, 13, "e1c4", "e1c6"),
        branch_row(1, 23, "e1ea", "e1ec"),
    ]
    compare = (
        "exchange_compare index=0 event_sequence=11 logical_pc=e1c2 a=44 "
        "pointer_mpr=f8 left_pointer=3000 left_pointer_bytes=00,30 "
        "left_logical=3000 left_physical=1f1000 left_mpr=f8 left_value=44 "
        "right_pointer=dfb6 right_pointer_bytes=b6,df right_logical=dfb6 "
        "right_physical=003fb6 right_mpr=01 right_value=44 remaining=004a "
        "valid_mask=f mpr0=ff mpr1=f8 mpr2=80 mpr3=81 mpr4=82 mpr5=83 mpr6=01 mpr7=00"
    )
    scan = (
        "exchange_scan index=1 event_sequence=21 logical_pc=e1e8 a=49 "
        "pointer=4000 pointer_bytes=00,40 y=ff logical=4000 physical=100000 "
        "pointer_mpr=f8 data_mpr=80 data_value=00 remaining=004a valid_mask=5 "
        "mpr0=ff mpr1=f8 mpr2=80 mpr3=81 mpr4=82 mpr5=83 mpr6=01 mpr7=00"
    )
    trace = [
        f"{verifier.HEADER_PREFIX}capture_id={CAPTURE_ID}{verifier.HEADER_SUFFIX}",
        compare,
        scan,
    ]
    with tempfile.TemporaryDirectory(prefix="theron-exchange-verifier-") as temp:
        root = Path(temp)
        (root / "trace").write_text("\n".join(trace) + "\n", encoding="ascii")
        (root / "decisions").write_text("\n".join(decisions) + "\n", encoding="ascii")
        (root / "branches").write_text("\n".join(branches) + "\n", encoding="ascii")
        result = verifier.verify(
            root / "trace", root / "decisions", root / "branches", CAPTURE_ID
        )
        assert result == {"operand_rows": 2, "comparisons": 1, "scanned_bytes": 1}
        bad_indexed_scan = trace.copy()
        bad_indexed_scan[2] = bad_indexed_scan[2].replace(
            "logical=4000 physical=100000", "logical=40ff physical=1000ff"
        )
        (root / "trace").write_text("\\n".join(bad_indexed_scan) + "\\n", encoding="ascii")
        try:
            verifier.verify(
                root / "trace", root / "decisions", root / "branches", CAPTURE_ID
            )
        except ValueError as error:
            assert "unindexed scan address mismatch" in str(error)
        else:
            raise AssertionError("accepted an incorrectly Y-indexed LDA ($EC) operand")
        mutated = trace.copy()
        mutated[1] = mutated[1].replace("right_value=44", "right_value=45")
        (root / "trace").write_text("\n".join(mutated) + "\n", encoding="ascii")
        try:
            verifier.verify(
                root / "trace", root / "decisions", root / "branches", CAPTURE_ID
            )
        except ValueError as error:
            assert "disagrees with actual branch" in str(error)
        else:
            raise AssertionError("accepted operand/branch disagreement")
    print("test_verify_theron_syscard_exchange_operands: PASS")


if __name__ == "__main__":
    main()
