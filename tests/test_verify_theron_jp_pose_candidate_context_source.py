from __future__ import annotations

import importlib.util
import sys
import unittest
from pathlib import Path


MODULE_PATH = (
    Path(__file__).resolve().parents[1]
    / "scripts"
    / "verify_theron_jp_pose_candidate_context_source.py"
)
sys.path.insert(0, str(MODULE_PATH.parent))
SPEC = importlib.util.spec_from_file_location("pose_context_source", MODULE_PATH)
assert SPEC is not None and SPEC.loader is not None
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


def context_line(**overrides: str) -> str:
    fields = {
        "sequence": "0",
        "event_sequence": "12",
        "frame": "4",
        "pc": "C5AE",
        "pc_mpr": "20",
        "physical_pc": "0405AE",
        "opcode": "A6",
        "code_window": "A6" + "00" * 63,
        **{f"mpr{index}": "20" for index in range(8)},
        "stack_mpr": "20",
        "stack_sp": "FC",
        "stack_low_logical": "21FD",
        "stack_low_physical": "0405FD",
        "stack_low": "34",
        "stack_high_logical": "21FE",
        "stack_high_physical": "0405FE",
        "stack_high": "12",
        "stack_return_candidate_pc": "1235",
    }
    fields.update(overrides)
    return MODULE.ROW_PREFIX + " ".join(f"{key}={value}" for key, value in fields.items())


class PoseCandidateContextParserTests(unittest.TestCase):
    def test_source_lba_uses_matching_cue_geometry(self):
        lba, raw_offset = MODULE.track02.source_location(0x1F955F, 3738)
        self.assertEqual(lba, 4748)
        self.assertEqual(raw_offset, 0x2C4ECF)

    def test_accepts_complete_context_fields(self):
        fields = MODULE.parse_context(context_line(), 2)
        self.assertEqual(fields["stack_mpr"], "20")

    def test_rejects_duplicate_fields(self):
        line = context_line() + " sequence=1"
        with self.assertRaisesRegex(ValueError, "duplicate field sequence"):
            MODULE.parse_context(line, 2)

    def test_rejects_missing_stack_mapping_fields(self):
        line = " ".join(
            token
            for token in context_line().split()
            if not token.startswith("stack_low_physical=")
        )
        with self.assertRaisesRegex(ValueError, "missing context fields.*stack_low_physical"):
            MODULE.parse_context(line, 2)

    def test_rejects_non_hexadecimal_stack_fields(self):
        line = context_line().replace("stack_high=12", "stack_high=gg")
        with self.assertRaisesRegex(ValueError, "malformed hexadecimal field stack_high"):
            MODULE.parse_context(line, 2)


if __name__ == "__main__":
    unittest.main()
