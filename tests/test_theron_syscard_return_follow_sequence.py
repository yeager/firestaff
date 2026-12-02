#!/usr/bin/env python3
"""Check adjacent event ordering around the source-verified BIOS transfer."""

from __future__ import annotations

import importlib.util
from pathlib import Path


REPO = Path(__file__).resolve().parents[1]
VERIFIER = REPO / "scripts/verify_theron_syscard_return_follow.py"


def main() -> None:
    spec = importlib.util.spec_from_file_location("return_follow_verifier", VERIFIER)
    if spec is None or spec.loader is None:
        raise AssertionError("could not load System Card return-follow verifier")
    verifier = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(verifier)

    # Both hooks may report within the same instruction event. On PCE Fast,
    # the jump receipt is followed by a terminal row and then the first target
    # fetch, producing an event-sequence delta of two.
    for target_event, receipt_event in (
        (100, 100),
        (100, 101),
        (101, 100),
        (102, 100),
    ):
        assert verifier.target_receipt_sequence_is_adjacent(
            target_event, receipt_event
        )
    for target_event, receipt_event in ((100, 102), (103, 100), (100, 103)):
        assert not verifier.target_receipt_sequence_is_adjacent(
            target_event, receipt_event
        )

    print("test_theron_syscard_return_follow_sequence: PASS")


if __name__ == "__main__":
    main()
