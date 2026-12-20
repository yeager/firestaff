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
        self.assertEqual(state["region"], "US")
        self.assertEqual(state["cpu"]["PC"], 0x40fe)
        self.assertEqual(state["cpu"]["S"], 0xff)
        self.assertEqual(state["mpr"], [0xff, 0xf8, 0x68, 0x74, 0x79, 0x70, 0x69, 0])
        self.assertEqual(state["position_2040"], [2, 3])

    @unittest.skipUnless(os.environ.get("FIRESTAFF_THERON_JP_GAMEPLAY_STATE"),
                         "private authentic JP state not configured")
    def test_original_jp_state(self):
        state = snapshot.decode_state(Path(os.environ["FIRESTAFF_THERON_JP_GAMEPLAY_STATE"]).read_bytes())
        self.assertEqual(state["region"], "JP")
        self.assertEqual(state["cpu"]["PC"], 0x45fe)
        self.assertEqual(state["cpu"]["S"], 0xf7)
        self.assertEqual(state["mpr"], [0xff, 0xf8, 0x68, 0x74, 0x79, 0x70, 0x6d, 0])
        self.assertEqual(state["position_2040"], [2, 3])

    @unittest.skipUnless(os.environ.get("FIRESTAFF_THERON_JP_GAMEPLAY_STATE") and
                         os.environ.get("FIRESTAFF_THERON_JP_MOVED_STATE"),
                         "private authentic JP state pair not configured")
    def test_original_jp_pair(self):
        before = Path(os.environ["FIRESTAFF_THERON_JP_GAMEPLAY_STATE"]).read_bytes()
        after = Path(os.environ["FIRESTAFF_THERON_JP_MOVED_STATE"]).read_bytes()
        pair = snapshot.decode_jp_pair(before, after)
        self.assertEqual(pair["before_position"], [2, 3])
        self.assertEqual(pair["after_position"], [3, 3])
        self.assertEqual(pair["delta"], [1, 0])
        with self.assertRaisesRegex(ValueError, "unexpected JP state pair"):
            snapshot.decode_jp_pair(after, before)

    @unittest.skipUnless(os.environ.get("FIRESTAFF_THERON_US_GAMEPLAY_BRAM"),
                         "private authentic US BRAM not configured")
    def test_original_bram(self):
        bram = snapshot.decode_bram(Path(os.environ["FIRESTAFF_THERON_US_GAMEPLAY_BRAM"]).read_bytes())
        self.assertEqual(bram["records"], [{"offset": 16, "size": 0x1a9, "selected_slot": 0}])


if __name__ == "__main__":
    unittest.main()
