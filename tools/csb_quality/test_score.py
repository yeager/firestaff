import copy
from pathlib import Path
import unittest

from score import score_all, score_figure


def perfect_row(t):
    return dict(type=t, poses=5 if t == 12 else 8, triangles=3, solid_triangles=3, vertices=9,
                valid_uv=9, unit_normals=9, aligned_normals=3, uv_triangles=3,
                motion_samples=15 if t == 12 else 24,
                valid_motion=15 if t == 12 else 24, moved_motion=15 if t == 12 else 24)


class ScoreTests(unittest.TestCase):
    def test_all_types_are_required(self):
        rows = [perfect_row(t) for t in range(27)]
        scores = score_all(rows, {}, Path(__file__).parent)
        self.assertEqual(len(scores), 27)
        self.assertTrue(all(not s["complete"] and not s["perfect"] for s in scores))
        self.assertTrue(all(s["earned"] == 40 for s in scores))
        with self.assertRaises(ValueError):
            score_all(rows[:-1], {}, Path("."))
        with self.assertRaises(ValueError):
            score_all(rows + [rows[0]], {}, Path("."))

    def test_evidence_and_perfection(self):
        path = Path(__file__).resolve()
        review = dict(reviewer="Reviewer", date="2026-12-22",
                      reference_availability="available")
        for key in ("detail", "reference", "material", "photoreal"):
            review[key] = dict(score=5, notes="Reviewed", evidence=[path.name, "score.py"])
        result = score_figure(perfect_row(0), review, path.parent)
        self.assertTrue(result["perfect"])
        self.assertEqual(result["earned"], 100)
        hashed = copy.deepcopy(review)
        hashed["evidence_sha256"] = {path.name: "0" * 64}
        with self.assertRaises(ValueError):
            score_figure(perfect_row(0), hashed, path.parent)
        provisional = copy.deepcopy(review)
        provisional["provisional"] = True
        self.assertFalse(score_figure(perfect_row(0), provisional, path.parent)["perfect"])
        provisional["provisional"] = "yes"
        with self.assertRaises(ValueError):
            score_figure(perfect_row(0), provisional, path.parent)
        partial = copy.deepcopy(review)
        partial["reference_availability"] = "partial"
        with self.assertRaises(ValueError):
            score_figure(perfect_row(0), partial, path.parent)
        partial["reference_availability"] = "unillustrated"
        with self.assertRaises(ValueError):
            score_figure(perfect_row(0), partial, path.parent)
        review["material"]["evidence"] = ["missing-evidence-file"]
        with self.assertRaises(ValueError):
            score_figure(perfect_row(0), review, path.parent)

    def test_failed_checks_cannot_round_to_perfect(self):
        row = perfect_row(26)
        row["moved_motion"] = 23
        result = score_figure(row, {}, Path("."))
        self.assertFalse(result["perfect"])
        self.assertLess(result["earned"], 40)
        row["aligned_normals"] = 4
        with self.assertRaises(ValueError):
            score_figure(row, {}, Path("."))


if __name__ == "__main__":
    unittest.main()
