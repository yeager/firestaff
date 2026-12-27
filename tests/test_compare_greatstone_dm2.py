#!/usr/bin/env python3
import pathlib
import sys
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "tools"))
from compare_greatstone_dm2 import compare, parse_catalogue


class CatalogueTest(unittest.TestCase):
    def test_exact_labels_and_ambiguity(self):
        def row(index, label):
            return f'<span class="legend_cat">[{index:04}]</span><span class="legend"> {label}</span>'

        left = parse_catalogue(row(1, "Door &amp; button") + row(2, "Wall") + row(3, "Wall"))
        right = parse_catalogue(row(7, "Door &amp; button") + row(2, "Wall"))
        matches, same = compare(left, right)
        self.assertEqual(matches, {"Door & button": (1, 7)})
        self.assertEqual(same, 0)
        self.assertEqual(compare(right, right)[1], 2)


if __name__ == "__main__":
    unittest.main()
