#!/usr/bin/env python3
"""Check Tsugaru capture origins against the native F31 viewport coordinates."""

import importlib.util
from pathlib import Path
import unittest

TOOL = Path(__file__).resolve().parents[1] / "tools/compare_csb_fmtowns_viewport.py"
spec = importlib.util.spec_from_file_location("compare_csb_viewport", TOOL)
compare = importlib.util.module_from_spec(spec)
spec.loader.exec_module(compare)


class CaptureOriginTest(unittest.TestCase):
    def test_native_layouts_at_twice_resolution(self):
        self.assertEqual(compare.capture_origin("f31e", 2), (0, 106))
        self.assertEqual(compare.capture_origin("f31j", 2), (0, 102))

    def test_border_scales_with_capture(self):
        self.assertEqual(compare.capture_origin("f31e", 1), (0, 53))
        self.assertEqual(compare.capture_origin("f31j", 3), (0, 153))


if __name__ == "__main__":
    unittest.main()
