#!/usr/bin/env python3
"""Check switch capture comparison with synthetic images."""

from pathlib import Path
import sys
import unittest

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
sys.dont_write_bytecode = True
sys.path.insert(0, str(ROOT / "tools"))
from compare_csb_fmtowns_switch import compare


class SwitchCaptureTest(unittest.TestCase):
    def test_all_physical_samples_and_bounds(self):
        frame = Image.new("RGB", (3, 2), (10, 20, 30))
        capture = Image.new("RGB", (8, 6))
        capture.paste(frame.resize((6, 4), Image.Resampling.NEAREST), (1, 1))
        self.assertEqual(compare(frame, capture, (1, 1), 2), (0, None))
        capture.putpixel((2, 2), (0, 0, 0))
        capture.putpixel((6, 4), (0, 0, 0))
        self.assertEqual(compare(frame, capture, (1, 1), 2),
                         (2, [0, 0, 3, 2]))

    def test_invalid_crop(self):
        frame = Image.new("RGB", (3, 2))
        capture = Image.new("RGB", (6, 4))
        for origin, scale in [((-1, 0), 1), ((0, 0), 0), ((1, 0), 2)]:
            with self.assertRaises(ValueError):
                compare(frame, capture, origin, scale)


if __name__ == "__main__":
    unittest.main()
