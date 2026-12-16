#!/usr/bin/env python3
import importlib.util
from pathlib import Path
import unittest
from unittest.mock import patch


ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location(
    "theron_24h_readiness", ROOT / "tools/theron_24h_readiness.py"
)
readiness = importlib.util.module_from_spec(spec)
spec.loader.exec_module(readiness)


class SceneEvidenceTests(unittest.TestCase):
    def test_ctest_summary(self):
        output = ("The following tests did not run:\n"
                  "\t5385 - theron_v1_scene_initial_slots_trace (Skipped)\n"
                  "\t5387 - theron_v1_host_scan_irq (Disabled)\n")
        self.assertEqual(readiness.unexecuted_tests(output), [
            "theron_v1_scene_initial_slots_trace", "theron_v1_host_scan_irq"
        ])

    def test_strict_scene_evidence(self):
        output = {"ok": True, "stdout": (
            "The following tests did not run:\n"
            "\t5385 - theron_v1_scene_initial_slots_trace (Skipped)\n"
        )}
        with patch.object(readiness, "_ctest_inventory", return_value={"ok": True}), \
                patch.object(readiness, "run", return_value=output):
            ordinary = readiness.ctest_check(ROOT, list_only=False)
            strict = readiness.ctest_check(ROOT, list_only=False, require_scene_evidence=True)
        self.assertTrue(ordinary["ok"])
        self.assertFalse(strict["ok"])
        self.assertEqual(strict["scene_evidence_unexecuted"], [
            "theron_v1_scene_initial_slots_trace"
        ])

    def test_executed_scene_evidence(self):
        with patch.object(readiness, "_ctest_inventory", return_value={"ok": True}), \
                patch.object(readiness, "run", return_value={"ok": True, "stdout": "100% tests passed"}):
            result = readiness.ctest_check(ROOT, list_only=False, require_scene_evidence=True)
        self.assertTrue(result["ok"])
        self.assertEqual(result["scene_evidence_unexecuted"], [])


if __name__ == "__main__":
    unittest.main()
