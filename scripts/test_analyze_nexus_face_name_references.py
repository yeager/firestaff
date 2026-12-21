#!/usr/bin/env python3
"""Exercise viewport address calculations with constructed map coordinates."""
import unittest

from analyze_nexus_face_name_references import SLOT_BYTES, TILE_BASE, visible_name_references


class ViewportReferencesTest(unittest.TestCase):
    def setUp(self):
        self.vram = bytearray(0x80000)
        self.regs = bytearray(0x200)
        for offset, value in ((0, 0x8000), (0x20, 4), (0x2a, 2),
                              (0x48, 0x1818), (0x4a, 0x1818)):
            self.regs[offset:offset + 2] = value.to_bytes(2, "big")

    def test_scrolled_flipped_partial_tile(self):
        self.regs[0x90:0x92] = (7).to_bytes(2, "big")
        self.vram[0x60000:0x60004] = (0x4000).to_bytes(2, "big") + (TILE_BASE // 32).to_bytes(2, "big")
        self.vram[TILE_BASE:TILE_BASE + SLOT_BYTES] = bytes([1]) * SLOT_BYTES
        result = visible_name_references(self.vram, self.regs)
        self.assertEqual(result["scroll"], [7, 0])
        self.assertEqual(result["references"], [{"slot": 0, "name_address": 0x60000,
            "character": TILE_BASE // 32, "screen_bounds": [0, 0, 1, 8],
            "pixels": 8, "nonzero_pixels": 8}])
        self.assertFalse(result["final_visibility_verified"])

    def test_disabled_or_unsupported_layer_is_rejected(self):
        self.regs[0x20:0x22] = bytes(2)
        with self.assertRaises(ValueError):
            visible_name_references(self.vram, self.regs)


if __name__ == "__main__":
    unittest.main()
