"""Tests for bounded pcrecomp selection and result validation."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from audit_csb_pc9801_entry import MzImage
from verify_csb_pcrecomp_reachable import select_candidates, validate_result


class SelectionTests(unittest.TestCase):
    def test_selects_distinct_individually_testable_unrelocated_instructions(self):
        image = MzImage(b"ABCCDE", 0, 0, frozenset((1,)))
        calls = []

        def collect(offset, size):
            calls.append(offset)
            raw = image.load[offset:offset + size]
            return [] if raw == b"D" else [(raw, "", "")]

        selected = select_candidates(image, dict.fromkeys(range(6), 1), collect, 2, 6)
        self.assertEqual(selected, [(0, b"A"), (2, b"C")])
        self.assertEqual(calls, [0, 2])

    def test_scan_limit_and_decoder_disagreement(self):
        image = MzImage(b"ABC", 0, 0, frozenset())
        selected = select_candidates(image, {0: 2, 2: 1},
                                     lambda off, size: [(b"A", "", "")], 2, 1)
        self.assertEqual(selected, [])

    def test_start_offset_precedes_scan_limit(self):
        image = MzImage(b"ABCDEFGH", 0, 0, frozenset())
        selected = select_candidates(image, dict.fromkeys(range(8), 1),
                                     lambda off, size: [(image.load[off:off+size], "", "")],
                                     3, 2, start_offset=4)
        self.assertEqual(selected, [(4, b"E"), (5, b"F")])

    def test_rejects_empty_or_incomplete_success(self):
        validate_result("2 distinct testable instructions\n4 (instruction, vector) pairs compared\nall agree", 2, 2)
        with self.assertRaises(ValueError):
            validate_result("0 distinct testable instructions\n0 (instruction, vector) pairs compared\nall agree", 0, 2)
        for output in ("0 distinct testable instructions",
                       "2 distinct testable instructions\n3 (instruction, vector) pairs compared\nall agree",
                       "2 distinct testable instructions\n4 (instruction, vector) pairs compared"):
            with self.subTest(output=output), self.assertRaises(ValueError):
                validate_result(output, 2, 2)

    def test_incomplete_result_reports_counts(self):
        with self.assertRaisesRegex(ValueError, r"instructions 2/2, pairs 3/4"):
            validate_result("2 distinct testable instructions\n"
                            "3 (instruction, vector) pairs compared\nall agree", 2, 2)


if __name__ == "__main__":
    unittest.main()
