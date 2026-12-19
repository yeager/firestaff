#!/usr/bin/env python3
"""Check validation of native replay receipts without game data."""
import importlib.util
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location(
    "theron_native_replay", ROOT / "scripts/verify_theron_native_replay.py"
)
replay = importlib.util.module_from_spec(spec)
spec.loader.exec_module(replay)


class ReceiptTests(unittest.TestCase):
    def receipt(self, mode):
        return {
            "probe": {"frames": 4490 if mode == "replay" else 4500, "result": 1},
            "replay": {"reads": 8, "mismatches": 0, "observed": "00000007",
                       "required": "00000003"},
            "motion": {"mode": mode, "matched": True},
        }

    def test_complete_receipts(self):
        for mode in ("control", "move", "replay"):
            self.assertTrue(replay.valid_receipt(self.receipt(mode), mode))

    def test_incomplete_receipts(self):
        for field, value in (("frames", 4399), ("result", 3)):
            receipt = self.receipt("move")
            receipt["probe"][field] = value
            self.assertFalse(replay.valid_receipt(receipt, "move"))
        for field, value in (("reads", 0), ("mismatches", 1), ("observed", "01"),
                             ("required", "invalid"), ("required", "0")):
            receipt = self.receipt("move")
            receipt["replay"][field] = value
            self.assertFalse(replay.valid_receipt(receipt, "move"))
        receipt = self.receipt("move")
        receipt["motion"]["matched"] = False
        self.assertFalse(replay.valid_receipt(receipt, "move"))


if __name__ == "__main__":
    unittest.main()
