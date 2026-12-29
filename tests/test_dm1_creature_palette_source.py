#!/usr/bin/env python3
"""Lock the shared PC 3.4 F0093 selectors to the DM1 source roster."""

from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1]
DM1 = (ROOT / "src/dm1/dm1_v1_creature_render_pc34_compat.c").read_text()
F0093 = (ROOT / "src/csb/csb_v1_f0093_replacement_palette_pc34_compat.c").read_text()


def section(source, pattern):
    match = re.search(pattern + r"\s*=\s*\{(.*?)\n\};", source, re.S)
    if not match:
        raise AssertionError("Missing source table: " + pattern)
    return match[1]


class CreaturePaletteSourceTest(unittest.TestCase):
    def test_map_selectors_match_all_dm1_aspects(self):
        aspects = section(DM1, r"s_aspects\[27\]")
        selectors = [
            int(value, 16) for value in re.findall(
                r"\{\s*\d+\s*,\s*\d+\s*,\s*0x[\da-fA-F]+\s*,\s*"
                r"(0x[\da-fA-F]+)\s*,\s*0x[\da-fA-F]+\s*\}", aspects)
        ]
        shared = section(F0093, r"s_pc34_creature_aspects\[\]")
        shared_selectors = [int(value, 16) for value in re.findall(
            r"\{(0x[\da-fA-F]+)u\}", shared)]
        self.assertEqual(len(selectors), 27)
        self.assertEqual(selectors, shared_selectors)

    def test_distance_tables_have_native_sixteen_entries(self):
        expected = {
            "s_paletteD2": [0, 1, 2, 3, 4, 3, 6, 7, 5, 0, 0, 11, 12, 13, 14, 15],
            # DUNVIEW.C supplies 15 initializers per table; entry 15 is zero.
            "s_paletteD3": [0, 12, 1, 3, 4, 3, 0, 6, 3, 0, 0, 11, 0, 2, 0, 13],
        }
        for name, reference in expected.items():
            values = [int(value) for value in re.findall(
                r"\b\d+\b", section(DM1, name + r"\[16\]"))]
            self.assertEqual(values, reference)

    def test_pc34_replacement_indices_are_bounded(self):
        sets = section(F0093, r"s_pc34_replacement_sets\[\]")
        pairs = re.findall(r"\},(\d+)u,(\d+)u\}", sets)
        self.assertEqual(len(pairs), 13)
        self.assertTrue(all(0 <= int(x) < 16 for pair in pairs for x in pair))


if __name__ == "__main__":
    unittest.main()
