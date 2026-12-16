"""Check the game-side startup display call sites in original raw media."""
import hashlib
import os
from pathlib import Path
import unittest


def user(raw, offset, length):
    return bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                 for i in range(offset, offset + length))


class StartupDisplaySource(unittest.TestCase):
    def test_game_call_sites(self):
        checked = 0
        for env, sha, base, trampoline, bank_pc in (
            ("FIRESTAFF_THERON_TRACK02_JP_RAW", "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb",
             0x81800, "20 dd 45 68 b8", 0xd868),
            ("FIRESTAFF_THERON_TRACK02_US_RAW", "f0474eae8f7c660b94dba7053b2a8e32b7c41330d7e7d3f255b113489731f565",
             0x82000, "20 e3 45 a3 b8", 0xd8a3),
        ):
            if not os.environ.get(env):
                continue
            checked += 1
            with self.subTest(region=env):
                raw = Path(os.environ[env]).read_bytes()
                self.assertEqual(hashlib.sha256(raw).hexdigest(), sha)
                def at(offset, data):
                    expected = bytes.fromhex(data)
                    self.assertEqual(user(raw, offset, len(expected)), expected)
                at(base + 0x3d, "20 90 41")
                at(base + 0x190, "a9 01 8d")
                at(base + 0x1a7, trampoline)
                at(base + 5 * 8192 + (bank_pc & 8191),
                   "a0 10 44 36 f0 0a 5a 44 56 68 18 69 08 a8 80 f2")
                stub = 0x71161 if env == "FIRESTAFF_THERON_TRACK02_JP_RAW" else 0x71961
                at(stub, "20 7b e0 a9 05 20 69 e0 a9 01 a2 28 a0 19 20 6f e0 03 0a 23 05 03 0b 23 03")
        if not checked:
            self.skipTest("Original JP/US BIN paths not supplied")


if __name__ == "__main__":
    if not any(os.environ.get(key) for key in
               ("FIRESTAFF_THERON_TRACK02_JP_RAW", "FIRESTAFF_THERON_TRACK02_US_RAW")):
        print("SKIP: private Track 02 images not supplied")
        raise SystemExit(77)
    unittest.main()
