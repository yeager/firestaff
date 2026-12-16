import importlib.util
from pathlib import Path
import unittest

SCRIPT = Path(__file__).resolve().parents[1] / "scripts" / "verify_theron_cold_ground_lookup.py"
spec = importlib.util.spec_from_file_location("ground_trace", SCRIPT)
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)


class GroundTraceTest(unittest.TestCase):
    def test_bad_trace_is_rejected(self):
        for trace in (b"", b"source=unknown\n", b"\xff"):
            with self.assertRaises((ValueError, UnicodeError)):
                module.validate_events(trace)

    def test_bad_media_is_rejected(self):
        for kind in ("bin", "iso"):
            with self.assertRaises(ValueError):
                module.verify_media(b"", kind)

    def test_raw_coordinate_projection(self):
        raw = bytes(16) + bytes(range(256)) * 8 + bytes(288)
        self.assertEqual(len(raw), 2352)
        self.assertEqual(module.read_user(raw, "bin", 254, 4), b"\xfe\xff\x00\x01")
        with self.assertRaises(ValueError):
            module.read_user(raw, "iso", 0, 1)


if __name__ == "__main__":
    unittest.main()
