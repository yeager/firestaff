#!/usr/bin/env python3
"""Check the offline font importer using the original card when available."""
import hashlib
import importlib.util
import os
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location(
    "font_import", Path(__file__).resolve().parents[1] / "scripts/import_theron_jp_font.py")
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)


class FontImportTest(unittest.TestCase):
    def test_reject_invalid_card(self):
        for card in (b"", bytes(module.CARD_SIZE), bytes(module.CARD_SIZE + 1)):
            with self.assertRaises(ValueError):
                module.extract(card)

    @unittest.skipUnless(os.environ.get("FIRESTAFF_THERON_SYSCARD3_RAW"), "original card unavailable")
    def test_original_card(self):
        card = Path(os.environ["FIRESTAFF_THERON_SYSCARD3_RAW"]).read_bytes()
        font = module.extract(card)
        self.assertEqual(len(font), module.FONT_SIZE)
        self.assertEqual(hashlib.sha256(font).hexdigest(), module.FONT_SHA256)
        small = module.extract(card, small=True)
        self.assertEqual(len(small), module.SMALL_FONT_SIZE)
        self.assertEqual(hashlib.sha256(small).hexdigest(), module.SMALL_FONT_SHA256)
        damaged = bytearray(card)
        damaged[-1] ^= 1
        with self.assertRaises(ValueError):
            module.extract(damaged)


if __name__ == "__main__":
    unittest.main()
