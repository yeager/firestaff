#!/usr/bin/env python3
"""Compare the native command owner with private original JP instruction captures."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import unittest

RECORD_SIZE = 8214
RECORD_COUNT = 22
CAPTURE_SHA256 = {
    "next22a.bin": "6dd720ef39ae4781d1711915821e356421586001ea3fac6c0cddff14db377c2d",
    "next22b.bin": "05865845e0bd6a6c069f6bf5b29b1a0c9997439704035a0231c6278b6613d68c",
}


class NativePostTii(unittest.TestCase):
    def test_original_captures(self):
        track = Path(os.environ["FIRESTAFF_THERON_TRACK02_JP_ISO"]).read_bytes()
        self.assertEqual(hashlib.md5(track).hexdigest(),
                         "62a39bbf43415c9739c41c2481080a49")
        root = Path(os.environ["FIRESTAFF_THERON_POST_TII_CAPTURE_DIR"])
        probe = os.environ["THERON_POST_COMPARE"]

        def compare(data):
            return subprocess.run([probe, "-"], input=data, capture_output=True, check=False)

        for name in ("next22a.bin", "next22b.bin"):
            with self.subTest(capture=name):
                data = (root / name).read_bytes()
                self.assertEqual(hashlib.sha256(data).hexdigest(), CAPTURE_SHA256[name])
                self.assertEqual(len(data), 8 + RECORD_COUNT * RECORD_SIZE)
                self.assertEqual(data[:8], b"TPST0001")
                for index in range(RECORD_COUNT):
                    start = 8 + index * RECORD_SIZE
                    record = data[start:start + RECORD_SIZE]
                    pc = int.from_bytes(record[:2], "little")
                    self.assertLessEqual((pc & 8191) + 7, 8192)
                    self.assertEqual(record[13], 0x6e)
                    bank = record[7 + (pc >> 13)]
                    self.assertTrue(0x68 <= bank <= 0x87)
                    # Original Track 02 ISO omits the 224-sector pregap.
                    offset = 0x81800 + (bank - 0x68) * 8192 + (pc & 8191) - 224 * 2048
                    self.assertEqual(record[15:22], track[offset:offset + 7])
                good = compare(data)
                self.assertEqual(good.returncode, 0, good.stderr.decode())
                self.assertEqual(good.stdout.count(b" OK\n"), RECORD_COUNT - 1)
                # Mutate copies of the authentic capture in memory only.
                for offset in (0, 8 + 8, 8 + 13, 8 + 15,
                               8 + RECORD_SIZE + 2, 8 + RECORD_SIZE + 6,
                               8 + RECORD_SIZE + 7, 8 + RECORD_SIZE + 22 + 4096,
                               8 + 21 * RECORD_SIZE + 22 + 8191):
                    damaged = bytearray(data)
                    damaged[offset] ^= 1
                    with self.subTest(offset=offset):
                        self.assertNotEqual(compare(damaged).returncode, 0)
                for damaged in (data[:-1], data + b"X"):
                    self.assertNotEqual(compare(damaged).returncode, 0)


if __name__ == "__main__":
    if not all(os.environ.get(key) for key in (
        "FIRESTAFF_THERON_TRACK02_JP_ISO", "FIRESTAFF_THERON_POST_TII_CAPTURE_DIR",
        "THERON_POST_COMPARE"
    )):
        sys.exit(77)
    unittest.main()
