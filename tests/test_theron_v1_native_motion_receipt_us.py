"""Compare the bounded native TII/pad adapters with a private original US receipt.

This checks the two adapters against observed events. It does not establish
native cold boot, movement acceptance, or the source occurrence's load route.
"""
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import unittest

RAW_MD5 = "f23601102138f87c33025877767ebf76"
HEADER = "source=mednafen-1.32.1-pce-fast-motion-receipt-v1"
# Two independent cold runs produced this identical receipt.
TRACE_SHA256 = "492a65e1cb0e2e1e2c728dc40ddb1c4fc5820166b372bb2ed4adf789a4d01ed3"
# Authenticated raw Track 02 candidate for the observed seven-byte TII.
RAW_OFFSET = 0xA334C
# Two commits in the deterministic cold original replay, in order.
OBSERVED = (
    (3519, "02", "01", "0203", "0303"),
    (4151, "03", "02", "0303", "0304"),
)
REQUIRED = ("FIRESTAFF_THERON_US_TRACK02_RAW",
            "FIRESTAFF_THERON_US_MOTION_TRACE", "THERON_MOTION_NATIVE_PROBE")


def observations(text):
    lines = text.splitlines()
    if not lines or lines[0] != HEADER:
        raise ValueError("unrecognized receipt")
    pending = None
    changed = []
    for seq, line in enumerate(lines[1:]):
        f = dict(part.split("=", 1) for part in line.split())
        if f.get("truncated") == "1" or int(f["seq"]) != seq:
            raise ValueError("truncated or unordered receipt")
        if f["event"] == "tii_before":
            if pending is not None or int(f["pc"], 16) != 0xC1FC:
                raise ValueError("invalid TII begin")
            if len(bytes.fromhex(f["mpr"])) != 8:
                raise ValueError("invalid MPR")
            mpr = bytes.fromhex(f["mpr"])
            if mpr[1] != 0xF8 or mpr[6] != 0x6E:
                raise ValueError("unexpected TII mapping")
            pending = f
        elif f["event"] == "tii_after":
            if pending is None or int(f["pc"], 16) != 0xC203:
                raise ValueError("unpaired TII completion")
            old = pending["x"] + pending["y"]
            new = f["x"] + f["y"]
            if new != pending["staged_x"] + pending["staged_y"]:
                raise ValueError("TII result differs from staged bytes")
            if old != new:
                frame = int(pending["frame"])
                host = int(pending["host"], 16)
                if (not frame or not 0 < host <= 255 or
                    int(pending["read0_frame"]) != frame or
                    int(pending["read1_frame"]) != frame or
                    int(pending["read0_host"], 16) != host or
                    int(pending["read1_host"], 16) != host or
                    int(pending["read0_nibble"], 16) != (15 ^ (host & 15)) or
                    int(pending["read1_nibble"], 16) != (15 ^ ((host >> 4) & 15))):
                    raise ValueError("changed TII lacks matching same-frame pad reads")
                changed.append((pending, old, new))
            pending = None
    if pending is not None:
        raise ValueError("incomplete TII")
    return changed


@unittest.skipUnless(all(os.environ.get(k) for k in REQUIRED),
                     "private US media, receipt and probe required")
class NativeUSMotionReceipt(unittest.TestCase):
    def test_observed_tii(self):
        media = Path(os.environ[REQUIRED[0]]).read_bytes()
        self.assertEqual(hashlib.md5(media).hexdigest(), RAW_MD5)
        code = media[RAW_OFFSET:RAW_OFFSET + 7]
        self.assertEqual(code.hex(), "73b42040200200")
        trace = Path(os.environ[REQUIRED[1]]).read_bytes()
        self.assertEqual(hashlib.sha256(trace).hexdigest(), TRACE_SHA256)
        changes = observations(trace.decode("ascii"))
        self.assertEqual(tuple((int(f["frame"]), f["level"], f["direction"], old, new)
                               for f, old, new in changes), OBSERVED)
        for f, old, new in changes:
            self.assertEqual(int(f["host"], 16), 0x12)
            self.assertEqual(f["mpr"], "fff8687479706e00")
            subprocess.run([os.environ[REQUIRED[2]], code.hex(), f["mpr"], f["sp"],
                            old, f["staged_x"] + f["staged_y"], new,
                            f["direction"], "us", f["host"],
                            f["read0_nibble"], f["read1_nibble"]], check=True)

    def test_reject_corrupt_receipt(self):
        text = Path(os.environ[REQUIRED[1]]).read_text(encoding="ascii")
        self.assertTrue(observations(text))
        broken = text.replace("read0_nibble=d", "read0_nibble=0")
        self.assertNotEqual(broken, text)
        with self.assertRaises(ValueError):
            observations(broken)


if __name__ == "__main__":
    if not all(os.environ.get(k) for k in REQUIRED):
        sys.exit(77)
    unittest.main()
