"""Optional original BIN and System Card verification for the cold display projection."""
import hashlib
import os
import sys
from pathlib import Path
import unittest


def user_bytes(raw, offset, count):
    return bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                 for i in range(offset, offset + count))


class ColdDisplaySource(unittest.TestCase):
    def test_game_calls(self):
        for env, sha, base, expected in (
            ("FIRESTAFF_THERON_TRACK02_JP_RAW", "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb",
             0x81800, "bc"),
            ("FIRESTAFF_THERON_TRACK02_RAW", "f0474eae8f7c660b94dba7053b2a8e32b7c41330d7e7d3f255b113489731f565",
             0x82000, "bf"),
        ):
            with self.subTest(region=env):
                if not os.environ.get(env):
                    self.skipTest(f"{env} not supplied")
                raw = Path(os.environ[env]).read_bytes()
                self.assertEqual(hashlib.sha256(raw).hexdigest(), sha)
                self.assertEqual(user_bytes(raw, base + 6, 39), bytes.fromhex(
                    "a9 00 8d 14 22 a9 7f 8d 15 22 20 9f e0 a9 10 20 9c e0 "
                    "a9 01 a2 " + expected + " a0 42 20 5d e0 20 8a e0 20 7b e0 "
                    "20 90 e0 20 7b e0"))

    def test_system_card(self):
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
        at(0xe09f, "4c 0b e4")
        at(0xe40b, "a9 13 85 f7 8d 00 00 ad 14 22 8d 02 00 ad 15 22 8d 03 00 60")
        at(0xe09c, "4c f8 e3")
        at(0xe3f8, "29 1f 8d 43 22 a9 0f 85 f7 8d 00 00 ad 43 22 8d 02 00 60")
        at(0xe05d, "4c 34 f0")
        at(0xf034, "08 78 c9 06 d0 08 8e 84 22 8c 85 22 80 0f 48 5a da 0a aa 68 9d 00 22 e8 68 9d 00 22 68 28 60")
        at(0xe08a, "4c e2 e3")
        at(0xe3e2, "f7 f3 60")
        at(0xe090, "4c e8 e3")
        at(0xe3e8, "e7 f3 60")
        at(0xe07b, "4c b5 e3")
        at(0xe3b5, "9f f5 0e 58 bf f3 02 44 11 ad 41 22 cd 41 22 f0 fb 60")
        at(0xe87e, "03 05 a5 f3 8d 02 00 a5 f4 8d 03 00 ee 41 22")
        at(0xe890, "03 07 73 0c 22 02 00 02 00 03 08 73 10 22 02 00 02 00")


if __name__ == "__main__":
    if not any(os.environ.get(key) for key in (
        "FIRESTAFF_THERON_TRACK02_JP_RAW", "FIRESTAFF_THERON_TRACK02_RAW",
        "THERON_SYSTEM_CARD",
    )):
        sys.exit(77)
    unittest.main()
