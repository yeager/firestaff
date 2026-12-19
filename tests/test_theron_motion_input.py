"""Input receipt checks. Authentic data is optional and stays outside Git."""
import os
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from verify_theron_motion_input import check, nibble_matches


class MotionInputTests(unittest.TestCase):
    def test_active_low_basic_pad(self):
        for select in range(2):
            for nibble in range(16):
                self.assertTrue(nibble_matches(nibble << (4 * select), nibble ^ 15, select))
                self.assertFalse(nibble_matches(nibble << (4 * select), nibble, select))
        self.assertFalse(nibble_matches(0x1000, 15, 0))

    def test_bad_header(self):
        with self.assertRaisesRegex(ValueError, "unrecognized"):
            check(iter(["invalid\n"]))

    def test_truncation(self):
        with self.assertRaisesRegex(ValueError, "truncated"):
            check(iter(["source=mednafen-1.32.1-pce-fast-motion-receipt-v1\n", "truncated=1\n"]))

    @unittest.skipUnless(os.environ.get("FIRESTAFF_THERON_MOTION_TRACE"), "private trace not provided")
    def test_authentic_trace(self):
        with Path(os.environ["FIRESTAFF_THERON_MOTION_TRACE"]).open(encoding="ascii") as f:
            self.assertGreater(check(iter(f)), 0)


if __name__ == "__main__":
    unittest.main()
