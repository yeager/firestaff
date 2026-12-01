#!/usr/bin/env python3
"""Run the Load-panel NBG0 row join on supplied authentic retail evidence."""

from __future__ import annotations

import os
from pathlib import Path
import unittest

from analyze_nexus_load_nbg0_menu_rows import analyze


def _environment_path(name: str) -> Path | None:
    value = os.environ.get(name)
    return Path(value) if value else None


class AuthenticJapaneseLoadPanelRowsTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.capture = _environment_path("FIRESTAFF_NEXUS_LOAD_NBG0_CAPTURE")
        cls.cue = _environment_path("FIRESTAFF_NEXUS_JP_CUE")
        cls.screenshot = _environment_path("FIRESTAFF_NEXUS_LOAD_NBG0_SCREENSHOT")
        if not all((cls.capture, cls.cue, cls.screenshot)):
            raise unittest.SkipTest(
                "authentic Japanese CUE and retained frame-659 capture not supplied")
        for path in (cls.capture, cls.cue, cls.screenshot):
            if not path.exists():
                raise unittest.SkipTest(f"authentic input is unavailable: {path.name}")
        cls.receipt = analyze(cls.capture, cls.cue, cls.screenshot)

    def test_unique_menu_bpk_rows_join_to_retail_writes_and_screenshot(self):
        receipt = self.receipt
        self.assertEqual(receipt.capture_frame, 659)
        self.assertEqual(len(receipt.spans), 103)
        self.assertEqual(receipt.source_bytes, 4179)
        self.assertEqual(receipt.nonzero_pixels, 3228)
        self.assertEqual(receipt.sh2_pixels, 3228)
        self.assertEqual(receipt.vdp2_bus_pixels, 3228)
        self.assertEqual(receipt.visible_nbg0_pixels, 43889)
        self.assertEqual(receipt.screenshot_pixels, 175556)
        self.assertEqual(
            dict(receipt.per_surface_pixels),
            {
                "MENU.BPK[55]": 929,
                "MENU.BPK[57]": 734,
                "MENU.BPK[58]": 1510,
                "MENU.BPK[72]": 55,
            },
        )
        self.assertEqual(
            receipt.screenshot_sha256,
            "77a4b83a39692c3c3e9789e411452bea82e20ed714f411cf587c0bec60e5de26",
        )
        for span in receipt.spans:
            self.assertGreaterEqual(span.length, 8)
            self.assertGreater(span.nonzero_pixels, 0)
            self.assertNotEqual(span.surface, "MENU.BPK[60]")


if __name__ == "__main__":
    unittest.main()
