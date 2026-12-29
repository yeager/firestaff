"""Regression tests for the DM1 model quality report."""
import copy
import json
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from audit_dm1_model_quality import CRITERIA, report, totals, validate


class QualityTests(unittest.TestCase):
    def setUp(self):
        self.record = {
            "id": "test", "name": "Test", "kind": "creature",
            "criteria": {k: {"score": None, "evidence": "Awaiting review"} for k in CRITERIA},
        }

    def test_pending_is_not_full_credit(self):
        validate(self.record)
        self.assertEqual(totals(self.record), (0, 100))
        self.record["criteria"]["geometry"]["score"] = 15
        self.assertEqual(totals(self.record), (15, 100))
        self.assertIn("15–100", report([self.record]))

    def test_complete_requires_all_scores(self):
        for key, maximum in CRITERIA.items():
            self.record["criteria"][key]["score"] = maximum
        validate(self.record)
        self.assertEqual(totals(self.record), (100, 100))

    def test_creature_inventory(self):
        path = Path(__file__).resolve().parents[1] / "docs/dm1/modern-creature-quality.json"
        records = json.loads(path.read_text(encoding="utf-8"))
        self.assertEqual({r["id"] for r in records}, {f"creature-{i:02}" for i in range(27)})
        for record in records:
            validate(record)

    def test_invalid_assessments(self):
        for value in (-1, 16, float("nan"), True, "15"):
            record = copy.deepcopy(self.record)
            record["criteria"]["geometry"]["score"] = value
            with self.assertRaises(ValueError):
                validate(record)
        self.record["criteria"]["detail"]["evidence"] = ""
        with self.assertRaises(ValueError):
            validate(self.record)


if __name__ == "__main__":
    unittest.main()
