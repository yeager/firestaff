#!/usr/bin/env python3
"""Exercise the local four-view silhouette comparison without game media."""
import importlib.util
from pathlib import Path
import unittest

from PIL import Image

SPEC = importlib.util.spec_from_file_location(
    "compare_creature_views", Path(__file__).resolve().parents[1] /
    "tools/bob/compare_creature_views.py")
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class SilhouetteTests(unittest.TestCase):
    def test_overlap_and_spill(self):
        original = Image.new("L", (3, 1))
        original.putdata([255, 255, 0])
        rendered = Image.new("L", (3, 1))
        rendered.putdata([255, 0, 255])
        result = MODULE.compare(original, rendered)
        self.assertAlmostEqual(result["iou"], 1 / 3)
        self.assertEqual(result["missing_pixels"], 1)
        self.assertEqual(result["extra_pixels"], 1)

    def test_identical_and_invalid_frames(self):
        mask = Image.new("L", (2, 2), 255)
        self.assertEqual(MODULE.compare(mask, mask)["iou"], 1)
        with self.assertRaises(ValueError):
            MODULE.compare(mask, Image.new("L", (3, 2)))
        with self.assertRaises(ValueError):
            MODULE.compare(Image.new("L", (2, 2)), mask)

    def test_edition_palette_preserves_transparency(self):
        source = Image.new("P", (2, 1))
        source.putdata([0, 1])
        source.putpalette([0, 0, 0, 255, 0, 0])
        source.info["transparency"] = 0
        palette = Image.new("P", (1, 1))
        palette.putpalette([0, 0, 0, 0, 255, 0])
        red = MODULE.decode_rgba(source)
        green = MODULE.decode_rgba(source, palette)
        self.assertEqual(green.getpixel((0, 0))[3], 0)
        self.assertEqual(green.getpixel((1, 0)), (0, 255, 0, 255))
        self.assertEqual(MODULE.color_error(green, green, 128)["linear_rgb_mae"], 0)
        self.assertAlmostEqual(MODULE.color_error(red, green, 128)["linear_rgb_mae"], 2 / 3)
        with self.assertRaises(ValueError):
            MODULE.decode_rgba(red, palette)


if __name__ == "__main__":
    unittest.main()
