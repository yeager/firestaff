#!/usr/bin/env python3
"""Verify the Japanese retail MENU.BPK PALT transfer from real captures."""

from __future__ import annotations

import os
from pathlib import Path
import unittest

from analyze_nexus_menu_bpk_palt_cram_transfer import analyze


def _environment_path(name: str) -> Path | None:
    value = os.environ.get(name)
    return Path(value) if value else None


class AuthenticMenuPaltCramTransferTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.cue = _environment_path("FIRESTAFF_NEXUS_JP_CUE")
        cls.source_capture = _environment_path(
            "FIRESTAFF_NEXUS_MENU_PALT_SOURCE_CAPTURE")
        cls.transfer_capture = _environment_path(
            "FIRESTAFF_NEXUS_MENU_PALT_TRANSFER_CAPTURE")
        cls.frame_capture = _environment_path(
            "FIRESTAFF_NEXUS_MENU_PALT_FRAME_CAPTURE")
        inputs = (cls.cue, cls.source_capture, cls.transfer_capture,
                  cls.frame_capture)
        if not all(inputs):
            raise unittest.SkipTest(
                "authenticated Japanese CUE and retained Ymir captures not supplied")
        for path in inputs:
            if not path.exists():
                raise unittest.SkipTest(f"authentic input is unavailable: {path.name}")
        cls.receipt = analyze(cls.cue, cls.source_capture,
                              cls.transfer_capture, cls.frame_capture)

    def test_authentic_palt_is_copied_and_index_0d_is_cleared(self) -> None:
        receipt = self.receipt
        self.assertEqual(receipt["source_copy_matches_retail"],
                         "512/512 bytes per pass")
        self.assertEqual(receipt["loader_clear"],
                         "PALT word 0x0d at 0x0024237e; two traced zero stores")
        self.assertEqual(receipt["frame_535_cram_upload"],
                         "256/256 ordered words match final WRAM-L PALT")
        self.assertEqual(receipt["retail_palette_match"],
                         "255/256 words; only word 0x0d is intentionally cleared")
        self.assertEqual(receipt["renderer_permitted"], "0")


if __name__ == "__main__":
    unittest.main()
