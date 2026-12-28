#!/usr/bin/env python3
import pathlib
import sys
import tempfile
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "tools"))
from compare_greatstone_dm2 import (
    CATALOGUES, candidate_report, compare, fetch_catalogue, parse_catalogue,
)


class CatalogueTest(unittest.TestCase):
    def test_platform_catalogue_ids_are_distinct(self):
        self.assertEqual(len(CATALOGUES), len(set(CATALOGUES.values())))
        self.assertEqual(CATALOGUES["fmtowns"], "dm2_fmtowns_10")
        self.assertEqual(CATALOGUES["pc98"], "dm2_pc9801_10")
        self.assertEqual(CATALOGUES["sega-cd"], "dm2_segacd_10_en")

    def test_local_snapshot(self):
        with tempfile.TemporaryDirectory(dir=pathlib.Path.cwd()) as directory:
            path = pathlib.Path(directory) / (CATALOGUES["dos"] + ".html")
            path.write_text(
                '<span class="legend_cat">[0042]</span>'
                '<span class="legend"> Thorn front </span>', encoding="utf-8")
            self.assertEqual(fetch_catalogue("dos", directory), {"Thorn front": [42]})
            path.write_text("No legends", encoding="utf-8")
            with self.assertRaises(ValueError):
                fetch_catalogue("dos", directory)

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
