"""Compare the native TII adapter with a private natural PCE Fast receipt.

Set FIRESTAFF_THERON_TRACK02_JP_ISO, FIRESTAFF_THERON_MOTION_TRACE and
THERON_MOTION_NATIVE_PROBE to an authenticated JP ISO, receipt and compiled
test probe. No media or game state is distributed by this test.
"""
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import unittest

JP_ISO_MD5 = "62a39bbf43415c9739c41c2481080a49"
HEADER = "source=mednafen-1.32.1-pce-fast-motion-receipt-v1"


class NativeMotionReceipt(unittest.TestCase):
    @unittest.skipUnless(all(os.environ.get(k) for k in (
        "FIRESTAFF_THERON_TRACK02_JP_ISO", "FIRESTAFF_THERON_MOTION_TRACE",
        "THERON_MOTION_NATIVE_PROBE")), "private media, receipt and probe required")
    def test_observed_tii(self):
        media = Path(os.environ["FIRESTAFF_THERON_TRACK02_JP_ISO"]).read_bytes()
        self.assertEqual(hashlib.md5(media).hexdigest(), JP_ISO_MD5)
        # Bank $6E, CPU $C1FC. ISO omits the original 224-sector pregap.
        offset = 0x81800 + (0x6e - 0x68) * 8192 + (0xc1fc & 8191) - 224 * 2048
        code = media[offset:offset + 7]
        self.assertEqual(len(code), 7)
        lines = Path(os.environ["FIRESTAFF_THERON_MOTION_TRACE"]).read_text(
            encoding="ascii").splitlines()
        self.assertEqual(lines[0], HEADER)
        pending = None
        changed = 0
        for seq, line in enumerate(lines[1:]):
            fields = dict(part.split("=", 1) for part in line.split())
            self.assertNotEqual(fields.get("truncated"), "1")
            self.assertEqual(int(fields["seq"]), seq)
            if fields["event"] == "tii_before":
                self.assertIsNone(pending)
                self.assertEqual(int(fields["pc"], 16), 0xc1fc)
                self.assertEqual(len(bytes.fromhex(fields["mpr"])), 8)
                self.assertEqual(bytes.fromhex(fields["mpr"])[1], 0xf8)
                self.assertEqual(bytes.fromhex(fields["mpr"])[6], 0x6e)
                pending = fields
            elif fields["event"] == "tii_after":
                self.assertIsNotNone(pending)
                self.assertEqual(int(fields["pc"], 16), 0xc203)
                old = pending["x"] + pending["y"]
                staged = pending["staged_x"] + pending["staged_y"]
                new = fields["x"] + fields["y"]
                self.assertEqual(staged, new)
                # Only compare observations with both actual reads in the
                # same frame and a basic two-button host word.
                frame = int(pending["frame"])
                host = int(pending["host"], 16)
                if (not frame or not host or host > 255 or
                    int(pending["read0_frame"]) != frame or
                    int(pending["read1_frame"]) != frame or
                    int(pending["read0_host"], 16) != host or
                    int(pending["read1_host"], 16) != host):
                    pending = None
                    continue
                buttons, directions = pending["read0_nibble"], pending["read1_nibble"]
                subprocess.run([
                    os.environ["THERON_MOTION_NATIVE_PROBE"], code.hex(),
                    pending["mpr"], pending["sp"], old, staged, new,
                    pending["direction"], "jp", pending["host"], buttons, directions], check=True)
                changed += old != new
                pending = None
        self.assertIsNone(pending)
        self.assertGreater(changed, 0, "receipt contains no changed destination")


if __name__ == "__main__":
    if not all(os.environ.get(k) for k in (
        "FIRESTAFF_THERON_TRACK02_JP_ISO", "FIRESTAFF_THERON_MOTION_TRACE",
        "THERON_MOTION_NATIVE_PROBE")):
        sys.exit(77)
    unittest.main()
