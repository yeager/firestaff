"""Exercise the actual object streams, missing coverage and review boundaries."""
from io import StringIO
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from object_score import inventory, packets, report, visual
from object_provisional import DEFAULT, evidence, report as provisional_report, reviews


class ObjectQuality(unittest.TestCase):
    def test_inventory(self):
        rows = list(packets(StringIO(metrics)))
        self.assertEqual(len(rows), len(inventory()))
        self.assertGreaterEqual(len(rows), 121)
        self.assertTrue(all(0 <= row[-1] <= 40 for row in rows))
        table = report(StringIO(metrics), {}, Path.cwd())
        self.assertEqual(table.count("Pending | —"), len(rows))

    def test_reject_incomplete_or_duplicate_measurements(self):
        lines = metrics.splitlines()
        for bad in (lines[:-1], lines + lines[1:2], [lines[0], lines[1] + "\t0"],
                    [lines[0], "amulet\t-1\t1\t1\t3\t3\t1\t4"]):
            with self.assertRaises(ValueError):
                list(packets(StringIO("\n".join(bad))))

    def test_provisional_inventory_and_limits(self):
        labels = {row[0] for row in packets(StringIO(metrics))}
        data = reviews(DEFAULT, labels)
        self.assertEqual(len(data), len(labels))
        table, hashes = provisional_report(StringIO(metrics))
        self.assertEqual(table.count("\n| "), len(labels))
        self.assertFalse(hashes)
        with tempfile.TemporaryDirectory(dir=executable.parent) as tmp:
            path = Path(tmp) / "reviews.tsv"
            original = DEFAULT.read_text()
            for bad in (original.replace("amulet\t3", "amulet\t5", 1),
                        original + original.splitlines()[1] + "\n",
                        "\n".join(original.splitlines()[:-1])):
                path.write_text(bad)
                with self.assertRaises(ValueError):
                    reviews(path, labels)
            for suffix in ("original", "v0", "v1"):
                (Path(tmp) / f"amulet-0-{suffix}.ppm").write_bytes(
                    b"P6\n1 1\n255\n" + suffix.encode())
            self.assertEqual(len(evidence(Path(tmp), "amulet")), 3)
            (Path(tmp) / "amulet-0-v1.ppm").write_bytes(
                (Path(tmp) / "amulet-0-v0.ppm").read_bytes())
            with self.assertRaises(ValueError):
                evidence(Path(tmp), "amulet")

    def test_review(self):
        with tempfile.TemporaryDirectory(dir=executable.parent) as tmp:
            base = Path(tmp)
            review = dict(reviewer="tester", date="2026-01-01", notes="test fixture",
                          original="source", modern="render", detail=5,
                          reference=5, material=5, photoreal=5)
            with self.assertRaises(ValueError):
                visual(review, base)
            (base / "source").write_bytes(b"fixture A")
            (base / "render").write_bytes(b"fixture A")
            with self.assertRaises(ValueError):
                visual(review, base)
            (base / "render").write_bytes(b"fixture B")
            for changes in ({"reference": True}, {"material": 6}, {"reviewer": None},
                            {"date": "invalid"}, {"notes": ""}):
                with self.assertRaises(ValueError):
                    visual(dict(review, **changes), base)
            self.assertEqual(visual(review, base)[0], 60)
            table = report(StringIO(metrics), {"amulet": review}, base)
            self.assertIn("Reviewed evidence SHA-256", table)
            self.assertEqual(table.count("Pending | —"), len(inventory()) - 1)


if __name__ == "__main__":
    executable = Path(sys.argv.pop(1)).resolve()
    metrics = subprocess.check_output([str(executable)], text=True)
    unittest.main()
