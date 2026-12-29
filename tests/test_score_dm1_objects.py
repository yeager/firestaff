"""Scoring and manual-review boundaries for native DM1 object imports."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from score_dm1_objects import apply_reviews, assess


class ObjectQualityTests(unittest.TestCase):
    def setUp(self):
        self.mesh = dict(vertices=3, faces=1, extent=1, unused=0, collapsed=0,
                         bad_normals=0, colors=1, response=1, tint_changes=1,
                         finish_changes=1)
        self.roles = [dict(type=10, subtype=29, graphic=526, role="floor",
                           resolved=1, stable=1)]
        self.record = dict(id="apple", criteria=assess(self.mesh, self.roles, 526))

    def test_numeric_cap_and_failures(self):
        criteria = self.record["criteria"]
        self.assertEqual(sum(r["score"] or 0 for r in criteria.values()), 37)
        for key in ("detail", "reference", "photorealism"):
            self.assertIsNone(criteria[key]["score"])
        self.mesh.update(collapsed=1, bad_normals=1, colors=0, response=0)
        self.roles[0].update(stable=0, resolved=0)
        changed = assess(self.mesh, self.roles, 527)
        for key in ("geometry", "materials", "motion", "source"):
            self.assertLess(changed[key]["score"], criteria[key]["score"])

    def test_manual_review(self):
        entry = dict(score=7, evidence="Test review")
        apply_reviews([self.record], {"apple": {"detail": entry}})
        self.assertEqual(self.record["criteria"]["detail"], entry)
        self.assertIsNone(self.record["criteria"]["reference"]["score"])
        for review in ({"other": {"detail": entry}}, {"apple": {"geometry": entry}},
                       {"apple": {"detail": dict(score=1, evidence=" ")}}):
            with self.assertRaises(ValueError):
                apply_reviews([self.record], review)
        for score in (-1, 21, True, float("nan")):
            with self.assertRaises(ValueError):
                apply_reviews([self.record], {"apple": {"detail": dict(entry, score=score)}})


if __name__ == "__main__":
    unittest.main()
