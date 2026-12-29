#!/usr/bin/env python3
"""Check the inventory against the PC 3.4 source and known pose cases."""

import importlib.util
import json
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location(
    "inventory", ROOT / "tools/dm1_creature_reference_inventory.py")
inventory = importlib.util.module_from_spec(spec)
spec.loader.exec_module(inventory)


class ReferenceInventoryTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.header = inventory.HEADER.read_text()
        cls.source = inventory.SOURCE.read_text()
        cls.expected = json.loads(inventory.INVENTORY.read_text())
        cls.actual = inventory.parse_sources(cls.header, cls.source)

    def test_committed_inventory_matches_all_source_rows(self):
        self.assertEqual(self.actual, self.expected)
        self.assertEqual([c["id"] for c in self.actual["creatures"]], list(range(27)))
        for creature in self.actual["creatures"]:
            self.assertEqual(tuple(creature["poses"]), inventory.POSES)
            front = creature["poses"]["front"]["graphic_id"]
            for pose in creature["poses"].values():
                if pose["source"] == "front_reused":
                    self.assertEqual(pose["graphic_id"], front)

    def test_native_and_reused_examples(self):
        creatures = self.actual["creatures"]
        self.assertEqual([p["graphic_id"] for p in creatures[0]["poses"].values()],
                         [584, 585, 586, 587])
        self.assertEqual(creatures[1]["poses"]["side"],
                         {"graphic_id": 588, "source": "front_reused"})
        self.assertEqual(creatures[1]["poses"]["attack"],
                         {"graphic_id": 589, "source": "native"})
        self.assertEqual(creatures[2]["poses"]["attack"]["source"], "front_reused")
        self.assertEqual(creatures[10]["poses"]["attack"]["source"], "native")
        self.assertEqual(creatures[25]["poses"]["front"]["graphic_id"],
                         creatures[26]["poses"]["front"]["graphic_id"] - 1)

    def test_invalid_source_changes_are_rejected(self):
        with self.assertRaises(ValueError):
            inventory.parse_sources(self.header.replace("0x0008u",
                                                        "0x0040u"),
                                    self.source)
        with self.assertRaises(ValueError):
            inventory.parse_sources(self.header, self.source.replace(
                "{  4, 770, 0x0B, 0x20, 0xA625 }",
                "{  0, 770, 0x0B, 0x20, 0xA625 }", 1))

    def test_changed_native_flag_requires_inventory_review(self):
        changed = self.source.replace("0x623D }", "0x620D }", 1)
        self.assertNotEqual(inventory.parse_sources(self.header, changed), self.expected)


if __name__ == "__main__":
    unittest.main()
