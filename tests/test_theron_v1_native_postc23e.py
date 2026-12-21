"""Verify the JP slot gateway and its banked copy prefix."""
import hashlib
import os
from pathlib import Path
import subprocess
import unittest


@unittest.skipUnless(os.environ.get("FIRESTAFF_THERON_POSTC23E_CAPTURE_DIR") and
                     os.environ.get("FIRESTAFF_THERON_POSTC24D_CAPTURE_DIR") and
                     os.environ.get("FIRESTAFF_THERON_POSTC282_CAPTURE_DIR") and
                     os.environ.get("FIRESTAFF_THERON_POSTC28A_CAPTURE_DIR") and
                     os.environ.get("FIRESTAFF_THERON_POST50F4_CAPTURE_DIR"),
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
