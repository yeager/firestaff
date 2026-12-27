import importlib.util
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from audit_csb_pc9801_video_init import find_init, read_fixups, trace_candidate


class VideoInitTest(unittest.TestCase):
    @unittest.skipUnless(importlib.util.find_spec("capstone"), "Capstone is optional")
    def test_graphics_sequence(self):
        # Synthetic BIOS requests matching the source-defined operations.
        sequence = bytes.fromhex("b4 40 cd 18 b4 42 b5 c0 cd 18 b4 12 cd 18 b0 01 e6 6a")
        self.assertEqual(find_init(b"\x90" + sequence), [1])
        self.assertEqual(find_init(sequence[:-2]), [])

    @unittest.skipUnless(importlib.util.find_spec("capstone"), "Capstone is optional")
    def test_direct_far_path_requires_fixup(self):
        code = bytes.fromhex("9a 00 00 01 00 f4") + bytes(10) + b"\xf4"
        self.assertEqual(trace_candidate(code, {3}, (0, 0), 16), [((0, 0), (1, 0))])
        self.assertIsNone(trace_candidate(code, set(), (0, 0), 16))

    def test_rejects_non_lz91(self):
        with self.assertRaises(ValueError):
            read_fixups(bytes(32), 100)


if __name__ == "__main__":
    unittest.main()
