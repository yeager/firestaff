"""Verify the pinned JP TII trace against original Track 02 and the native probe."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import unittest

TRACE_SHA256 = "a3d268845aad5cfd97cda0e3d2b5b00e2629204dd9b98e2de0bbea968ed58a9d"
TRACK_SHA256 = "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb"
HEADER = "source=mednafen-1.32.1-pce-fast-motion-receipt-v1"
REQUIRED = ("FIRESTAFF_THERON_TRACK02_JP_RAW",
            "FIRESTAFF_THERON_JP_PAIRED_MOTION_TRACE", "THERON_MOTION_NATIVE_PROBE")


def require(ok, message):
    if not ok:
        raise ValueError(message)


def parse_trace(raw):
    require(hashlib.sha256(raw).hexdigest() == TRACE_SHA256, "trace SHA-256 mismatch")
    lines = raw.decode("ascii").splitlines()
    require(len(lines) == 3 and lines[0] == HEADER, "unexpected trace header or length")
    before, after = [dict(part.split("=", 1) for part in line.split()) for line in lines[1:]]
    require(before["event"] == "tii_before" and after["event"] == "tii_after" and
            before["seq"] == "0" and after["seq"] == "1" and
            before["pc"] == "c1fc" and after["pc"] == "c203", "unexpected TII pair")
    require(before["mpr"] == after["mpr"] == "fff8687479706e00" and
            before["sp"] == after["sp"] == "eb" and
            before["level"] == after["level"] == "02" and
            before["direction"] == after["direction"] == "01", "unexpected TII context")
    old = before["x"] + before["y"]
    staged = before["staged_x"] + before["staged_y"]
    new = after["x"] + after["y"]
    require((old, staged, new) == ("0203", "0303", "0303"), "unexpected position copy")
    return before, old, staged, new


def source_code(path):
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    require(h.hexdigest() == TRACK_SHA256, "JP Track 02 SHA-256 mismatch")
    # Bank $6E, CPU $C1FC. Project the user bytes into raw 2352-byte sectors.
    user = 0x81800 + (0x6e - 0x68) * 8192 + (0xc1fc & 8191)
    with path.open("rb") as f:
        code = bytearray()
        for i in range(7):
            offset = user + i
            f.seek(offset // 2048 * 2352 + 16 + offset % 2048)
            code.extend(f.read(1))
    require(code == bytes.fromhex("73b42040200200"), "unexpected TII source")
    return code


@unittest.skipUnless(all(os.environ.get(k) for k in REQUIRED),
                     "private JP track, trace and native probe required")
class NativeJPPairedMotion(unittest.TestCase):
    def test_original_tii(self):
        code = source_code(Path(os.environ[REQUIRED[0]]))
        before, old, staged, new = parse_trace(Path(os.environ[REQUIRED[1]]).read_bytes())
        subprocess.run([os.environ[REQUIRED[2]], code.hex(), before["mpr"], before["sp"],
                        old, staged, new, before["direction"], "jp", "--tii-only"], check=True)

    def test_reject_modified_trace(self):
        raw = Path(os.environ[REQUIRED[1]]).read_bytes()
        parse_trace(raw)
        with self.assertRaisesRegex(ValueError, "SHA-256 mismatch"):
            parse_trace(raw.replace(b"x=03", b"x=04", 1))


INPUT_TRACE_SHA256 = "af899858edf155cf15cceed8015c440165fb1ec102451293a3c215401c1f6db9"
INPUT_TRACE_ENV = "FIRESTAFF_THERON_JP_INPUT_MOTION_TRACE"


def parse_input_trace(raw):
    require(hashlib.sha256(raw).hexdigest() == INPUT_TRACE_SHA256,
            "input trace SHA-256 mismatch")
    lines = raw.decode("ascii").splitlines()
    require(len(lines) == 3 and lines[0] == HEADER, "unexpected input trace")
    before, after = [dict(part.split("=", 1) for part in line.split()) for line in lines[1:]]
    require(before["event"] == "tii_before" and after["event"] == "tii_after" and
            before["seq"] == "0" and after["seq"] == "1" and
            before["pc"] == "c1fc" and after["pc"] == "c203", "unexpected TII pair")
    require(before["mpr"] == after["mpr"] == "fff8687479706e00" and
            before["sp"] == after["sp"] == "eb" and
            before["level"] == after["level"] == "02" and
            before["direction"] == after["direction"] == "01", "unexpected TII context")
    old = before["x"] + before["y"]
    staged = before["staged_x"] + before["staged_y"]
    new = after["x"] + after["y"]
    require((old, staged, new) == ("0203", "0303", "0303"), "unexpected position copy")
    # Both guest port reads must be from the same input frame as the TII.
    for event in (before, after):
        require(event["frame"] == event["read0_frame"] == event["read1_frame"] == "333" and
                event["host"] == event["read0_host"] == event["read1_host"] == "0012" and
                event["read0_nibble"] == "d" and event["read1_nibble"] == "e",
                "unexpected host or pad reads")
    return before, old, staged, new


@unittest.skipUnless(os.environ.get(REQUIRED[0]) and os.environ.get(INPUT_TRACE_ENV)
                     and os.environ.get(REQUIRED[2]),
                     "private JP track, input trace and native probe required")
class NativeJPInputMotion(unittest.TestCase):
    def test_original_input_and_tii(self):
        code = source_code(Path(os.environ[REQUIRED[0]]))
        before, old, staged, new = parse_input_trace(Path(os.environ[INPUT_TRACE_ENV]).read_bytes())
        subprocess.run([os.environ[REQUIRED[2]], code.hex(), before["mpr"], before["sp"],
                        old, staged, new, before["direction"], "jp", before["host"],
                        before["read0_nibble"], before["read1_nibble"]], check=True)

    def test_reject_modified_input_trace(self):
        raw = Path(os.environ[INPUT_TRACE_ENV]).read_bytes()
        parse_input_trace(raw)
        with self.assertRaisesRegex(ValueError, "SHA-256 mismatch"):
            parse_input_trace(raw.replace(b"read0_nibble=d", b"read0_nibble=0", 1))


if __name__ == "__main__":
    if not (all(os.environ.get(k) for k in REQUIRED) or
            all(os.environ.get(k) for k in (REQUIRED[0], INPUT_TRACE_ENV, REQUIRED[2]))):
        sys.exit(77)
    unittest.main()
