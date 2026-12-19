#!/usr/bin/env python3
"""Check diagnostic BKR generation against the pinned retail save."""

import os
from pathlib import Path
import unittest

from make_nexus_bkr_stat_probe import make_probe, payload_offsets


class RetailStatProbeTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        source = os.environ.get("FIRESTAFF_NEXUS_BKR_PROBE_SOURCE")
        if not source:
            raise unittest.SkipTest("Pinned retail BKR path is required")
        cls.image = Path(source).read_bytes()
        cls.offsets = payload_offsets(cls.image)

    def test_only_selected_current_value_changes(self):
        for stat, field in (("health", 0x38), ("stamina", 0x3c), ("mana", 0x40)):
            for slot in range(4):
                with self.subTest(stat=stat, slot=slot):
                    pos = 0x11c + slot * 0xe0 + field
                    result = make_probe(self.image, slot, stat, 0)
                    allowed = set(self.offsets[pos:pos + 2] + self.offsets[2:4])
                    self.assertTrue(all(i in allowed for i, (a, b) in
                                        enumerate(zip(self.image, result)) if a != b))
                    self.assertEqual(bytes(result[i] for i in self.offsets[pos:pos + 2]), b"\0\0")
                    payload = bytes(result[i] for i in self.offsets)
                    length = int.from_bytes(payload[0x0a:0x0c], "big")
                    self.assertEqual(sum(payload[4:length]) & 0xffff,
                                     int.from_bytes(payload[2:4], "big"))
                    original = bytes(self.image[i] for i in self.offsets[pos:pos + 2])
                    self.assertEqual(make_probe(self.image, slot, stat,
                                               int.from_bytes(original, "big")), self.image)

    def test_rejects_untrusted_source_and_out_of_range_values(self):
        with self.assertRaises(ValueError):
            make_probe(self.image[:-1], 0, "health", 1)
        for slot, value in ((-1, 1), (4, 1), (0, -1), (0, 32767)):
            with self.assertRaises(ValueError):
                make_probe(self.image, slot, "health", value)


if __name__ == "__main__":
    unittest.main()
