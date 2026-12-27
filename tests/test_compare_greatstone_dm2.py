#!/usr/bin/env python3
import pathlib
import sys
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "tools"))
from compare_greatstone_dm2 import candidate_report, compare, parse_catalogue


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

    def test_candidate_report_preserves_indices_and_uncertainty(self):
        left = {"Thorn front": [5345], "Door": [10], "Ambiguous": [1, 2]}
        right = {"Thorn front": [4452], "Door": [10], "Ambiguous": [3]}
        report = candidate_report("dos", "amiga", left, right, "THORN")
        self.assertEqual(report["unique_shared_labels"], 2)
        self.assertEqual(report["same_index"], 1)
        self.assertFalse(report["identity_verified"])
        self.assertEqual(report["candidates"], [
            {"label": "Thorn front", "indices": {"dos": 5345, "amiga": 4452}}
        ])


if __name__ == "__main__":
    unittest.main()
