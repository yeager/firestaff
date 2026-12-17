"""Verify the bounded geometry branch against the original System Card."""
import hashlib
import os
from pathlib import Path
import unittest


class DisplayGeometrySource(unittest.TestCase):
    def test_wide_clock_system_card(self):
        path = os.environ.get("THERON_SYSTEM_CARD")
        if not path:
            self.skipTest("THERON_SYSTEM_CARD not supplied")
        raw = Path(path).read_bytes()
        self.assertEqual(hashlib.sha256(raw).hexdigest(),
                         "df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1")
        rom = raw[512:]
        def at(address, data):
            expected = bytes.fromhex(data)
            self.assertEqual(rom[address - 0xe000:address - 0xe000 + len(expected)], expected)
        at(0xe069, "4c 67 e2")
        at(0xe267, "29 07 0a 0a 0a 0a a8 a9 8f 80 05")
        at(0xe06f, "4c 9d e2")
        # Mode-zero 32x30 path and its vertical helper, used by $8030.
        self.assertEqual(hashlib.sha256(rom[0x29d:0x382]).hexdigest(),
                         "f3e886b00816c752501f8bdd826f7697a41b159f841fef82e1e90273d2968be8")
        at(0xe29d, "8d 44 22 29 05 8d 44 22 8e 45 22 8c 46 22")
        at(0xe2b6, "93 01 44 22 d0 42")
        at(0xe2fe, "ad 45 22 c9 10 90 8d c9 2d b0 89 44 36")
        at(0xe30b, "a9 0a 85 f7 8d 00 00 13 03 ad 45 22 aa ca 4a 49 ff 18 69 19 8d 03 00 18 6d 45 22 49 ff a8")
        at(0xe329, "a9 0b 85 f7 8d 00 00 8e 02 00 98 18 69 35 8d 03 00 a9 0a 20 72 e2 18 60")
        at(0xe341, "a9 0c 85 f7 8d 00 00 13 02 ad 46 22 0a 0a 0a aa ca 4a 49 ff 18 69 88 8d 03 00")
        at(0xe35b, "a9 0d 85 f7 8d 00 00 8e 02 00 23 00 a9 0e 85 f7 8d 00 00 8a 1a 1a 4a 69 7d 8d 02 00 23 00")
        at(0xe379, "ad 44 22 49 04 8d 00 04 60")
        at(0xe272, "29 8f a8 a9 70 2d 42 22 8d 42 22 98 0d 42 22 8d 42 22 a9 09 85 f7 8d 00 00 ad 42 22 8d 02 00 60")

    def test_game_stub(self):
        if not any(os.environ.get(key) for key in
                   ("FIRESTAFF_THERON_TRACK02_JP_RAW", "FIRESTAFF_THERON_TRACK02_US_RAW")):
            self.skipTest("Original Track 02 images not supplied")
        for env, sha, offset in (
            ("FIRESTAFF_THERON_TRACK02_JP_RAW", "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb", 0x71160),
            ("FIRESTAFF_THERON_TRACK02_US_RAW", "f0474eae8f7c660b94dba7053b2a8e32b7c41330d7e7d3f255b113489731f565", 0x71960),
        ):
            if not os.environ.get(env):
                continue
            with self.subTest(region=env):
                raw = Path(os.environ[env]).read_bytes()
                self.assertEqual(hashlib.sha256(raw).hexdigest(), sha)
                expected = bytes.fromhex("20 7b e0 a9 05 20 69 e0 a9 01 a2 28 a0 19 20 6f e0 03 0a 23 05 03 0b 23 03")
                start = offset + 1
                actual = bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                               for i in range(start, start + len(expected)))
                self.assertEqual(actual, expected)


if __name__ == "__main__":
    if not any(os.environ.get(key) for key in (
            "THERON_SYSTEM_CARD", "FIRESTAFF_THERON_TRACK02_JP_RAW",
            "FIRESTAFF_THERON_TRACK02_US_RAW")):
        print("SKIP: private System Card and Track 02 images not supplied")
        raise SystemExit(77)
    unittest.main()
