"""Private original files are optional; malformed inputs must always fail."""
import importlib.util
import os
from pathlib import Path
import unittest

SCRIPT = Path(__file__).resolve().parents[1] / "scripts" / "verify_theron_mednafen_snapshot.py"
spec = importlib.util.spec_from_file_location("snapshot", SCRIPT)
snapshot = importlib.util.module_from_spec(spec)
spec.loader.exec_module(snapshot)


class SnapshotTests(unittest.TestCase):
    def test_reject_unpinned_inputs(self):
        for decode in (snapshot.decode_state, snapshot.decode_bram):
            with self.assertRaisesRegex(ValueError, "SHA-256 mismatch"):
                decode(b"")

    @unittest.skipUnless(os.environ.get("FIRESTAFF_THERON_US_GAMEPLAY_STATE"),
                         "private authentic US state not configured")
    def test_original_state(self):
        state = snapshot.decode_state(Path(os.environ["FIRESTAFF_THERON_US_GAMEPLAY_STATE"]).read_bytes())
        self.assertEqual(state["cpu"]["PC"], 0x40fe)
        self.assertEqual(state["cpu"]["S"], 0xff)
        self.assertEqual(state["mpr"], [0xff, 0xf8, 0x68, 0x74, 0x79, 0x70, 0x69, 0])
        self.assertEqual(state["position_2040"], [2, 3])

    @unittest.skipUnless(os.environ.get("FIRESTAFF_THERON_US_GAMEPLAY_BRAM"),
                         "private authentic US BRAM not configured")
    def test_original_bram(self):
        bram = snapshot.decode_bram(Path(os.environ["FIRESTAFF_THERON_US_GAMEPLAY_BRAM"]).read_bytes())
        self.assertEqual(bram["records"], [{"offset": 16, "size": 0x1a9, "selected_slot": 0}])


if __name__ == "__main__":
    unittest.main()
