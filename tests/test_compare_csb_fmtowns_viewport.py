#!/usr/bin/env python3
"""Check Tsugaru capture origins against the native F31 viewport coordinates."""

import importlib.util
from pathlib import Path
import unittest

from PIL import Image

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

    def test_every_scaled_pixel_is_compared(self):
        palette = [(i, i, i) for i in range(16)]
        indices = bytes([3]) * (224 * 136)
        reference = Image.new("RGB", (450, 276), palette[3])
        self.assertEqual(compare.compare_viewport(indices, palette, reference, (1, 2), 2),
                         ([], 0))
        reference.putpixel((4, 5), (9, 9, 9))
        self.assertEqual(compare.compare_viewport(indices, palette, reference, (1, 2), 2),
                         ([(1, 1)], 1))

    def test_uniform_wrong_color_and_invalid_bounds(self):
        palette = [(i, i, i) for i in range(16)]
        indices = bytes(224 * 136)
        reference = Image.new("RGB", (224, 136), palette[1])
        mismatches, nonuniform = compare.compare_viewport(indices, palette, reference, (0, 0), 1)
        self.assertEqual(len(mismatches), 224 * 136)
        self.assertEqual(nonuniform, 0)
        with self.assertRaises(ValueError):
            compare.compare_viewport(indices, palette, reference, (1, 0), 1)
        with self.assertRaises(ValueError):
            compare.compare_viewport(indices, palette, reference, (0, 0), 0)


if __name__ == "__main__":
    unittest.main()
