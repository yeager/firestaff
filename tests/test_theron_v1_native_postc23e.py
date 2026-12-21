"""Verify the JP slot gateway and its banked copy prefix."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import unittest


@unittest.skipUnless(os.environ.get("FIRESTAFF_THERON_POSTC23E_CAPTURE_DIR") and
                     os.environ.get("FIRESTAFF_THERON_POSTC24D_CAPTURE_DIR") and
                     os.environ.get("FIRESTAFF_THERON_POSTC282_CAPTURE_DIR") and
                     os.environ.get("FIRESTAFF_THERON_POSTC28A_CAPTURE_DIR") and
                     os.environ.get("FIRESTAFF_THERON_POST50F4_CAPTURE_DIR") and
                     os.environ.get("FIRESTAFF_THERON_POST4FBB_CAPTURE_DIR") and
                     os.environ.get("FIRESTAFF_THERON_POST50F9_CAPTURE_DIR") and
                     os.environ.get("FIRESTAFF_THERON_POST50FD_CAPTURE_DIR") and
                     os.environ.get("FIRESTAFF_THERON_POSTC28D_CAPTURE_DIR") and
                     os.environ.get("FIRESTAFF_THERON_POST4FC6_CAPTURE_DIR") and
                     os.environ.get("FIRESTAFF_THERON_POST4FD0_CAPTURE_DIR") and
                     os.environ.get("FIRESTAFF_THERON_POST4FF1_CAPTURE_DIR") and
                     os.environ.get("FIRESTAFF_THERON_POST4FF4_CAPTURE_DIR") and
                     os.environ.get("FIRESTAFF_THERON_POST5021_CAPTURE_DIR"),
                     "private captures required")
class NativePostC23EComparison(unittest.TestCase):
    def test_authentic_and_corruptions(self):
        command = [os.environ["THERON_POSTLOOKUP_COMPARE"], "-",
                   os.environ["FIRESTAFF_THERON_TRACK02_JP_ISO"]]
        cases = (
            ("C23E", "4acb5d3c5e1d6cffa23b9d8410f8aebca8be0a3adeccb38f9ff0ec3398c3a3a6",
             494, b"461f -> c23e"),
            ("C24D", "d87522397560126189cda30ea64195201d8095e37ec85fd0aefe8b3980d70401",
             530, b"c246 -> c24d"),
            ("C282", "075816599b632a62f24f5dd54e5528275292b2bb3f8fde36e4e5772d0e863252",
             548, b"c279 -> c282"),
            ("C28A", "b8510a2dad52d0dcec83d22ef1e5797f881bedf85adc744c5e8cefdac2e20ebf",
             552, b"c288 -> c28a"),
            ("50F4", "2c9b8bd498b70ca1bd09b8bc027712e4a30503125ed7e64eef87064b99a16ef2",
             558, b"4fb8 -> 50f4"),
            ("4FBB", "0fca5d9a5a30a5350d4e841cee5e1d537423cb728e7869da145c2d37e77c2bd8",
             560, b"50f6 -> 4fbb"),
            ("50F9", "6977f545157fe04c0004d59ae7548afe88193c9998eeb28eeac4c42d6fa8b8cb",
             564, b"4fc1 -> 50f9"),
            ("50FD", "fb0a635c7b6736c604da850d422cb28c91a74166ba2316c97c89a428b9f7c4bb",
             611, b"50f0 -> 50fd"),
            ("C28D", "0ff7e709a3707af6c851ff061dcb00266bf350613634c12566f9c6b77bac74d4",
             614, b"5100 -> c28d"),
            ("C28D", "0ff7e709a3707af6c851ff061dcb00266bf350613634c12566f9c6b77bac74d4",
             614, b"5100 -> c28d"),
            ("C2A6", "675d6faf6e4a9e2ad22f9a1b444259021a7d5446344ab3d7721c7b677cb3c8c7",
             624, b"c2a4 -> c2a6"),
            ("5034", "8a7f60a39815ee3ef87b24ff8732f4025c9a4a98f626acdd3497677b358111b4",
             625, b"c2a6 -> 5034"),
            ("4FC2", "8a606da0d0304b6d1452c8dfb04b85cb16ba323b27241c03ca0d6952821d3b2a",
             627, b"503b -> 4fc2"),
            ("453A", "58eccbb2c244cb81ef55bb39614a78a41a5204b1bc94e89ec87affb5d6f8ed98",
             628, b"4fc2 -> 453a"),
            ("4FC6", "35d1ad2a8c7b77268fa43e9984d2d84f3ae4d6987a4cec050c16136f211717ab",
             660, b"4577 -> 4fc6"),
            ("4FD0", "7e6d5425b6e4eebca98f193a344c6ec7d62cac0a6b944f9fd24110b0b167c43b",
             673, b"4fce -> 4fd0"),
            ("4FF1", "4939900b4421901a64a0f2a821fce7d967578c83458dc3a687fd4771ff2395bc",
             742, b"4ff0 -> 4ff1"),
            ("4FF4", "4b67568c587eedc72984c50898e7a67e8ac86480413bf53fe7034e96928f93e2",
             788, b"50f0 -> 4ff4"),
            ("5021", "9a5f7c1a35106a7d0a60799e1b817879b9cce58b99b99d080c710cb7aa8e396d",
             820, b"4ffa -> 5021"),
        )
        for boundary, digest, count, transition in cases:
            with self.subTest(boundary=boundary):
                root = Path(os.environ[f"FIRESTAFF_THERON_POST{boundary}_CAPTURE_DIR"])
                data = (root / "probe1.bin").read_bytes()
                self.assertEqual(hashlib.sha256(data).hexdigest(), digest)

                def compare(capture):
                    return subprocess.run(command, input=capture, capture_output=True, check=False)

                result = compare(data)
                self.assertEqual(result.returncode, 0, result.stderr.decode())
                self.assertIn(b"source boundary reached, CD RAM matches", result.stdout)
                self.assertIn(transition, result.stdout)
                self.assertEqual(result.stdout.count(b" OK\n"), count - 1)
                for offset in (0, 8 + 262144 + 493 * 8214 + 6, len(data) - 1):
                    damaged = bytearray(data)
                    damaged[offset] ^= 1
                    with self.subTest(offset=offset):
                        self.assertNotEqual(compare(damaged).returncode, 0)
                self.assertNotEqual(compare(data[:-1]).returncode, 0)


if __name__ == "__main__":
    if getattr(NativePostC23EComparison, "__unittest_skip__", False):
        sys.exit(77)
    unittest.main()
