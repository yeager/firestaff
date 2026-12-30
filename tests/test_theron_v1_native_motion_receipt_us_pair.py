"""Verify the cold US control/UP witness and optionally the live native replay.

The emulator traces are private, hash-pinned reference observations. No guest
state is loaded or injected. A native replay must independently reach the
same source-qualified commit and pass the physical-pad checks.
"""
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import unittest

from test_theron_v1_native_motion_receipt_us import observations, RAW_MD5, RAW_OFFSET

HASHES = {
    ("control", "pose"): "f1b79d2bd8a8f22bd2a6623337858afdc6029596402106da69a642aa3aff95cc",
    ("move", "pose"): "5d7aa1c49907d3d3d6c2a227a39eff060383b6ee2dec028f13d252abc6a06b36",
    ("control", "motion"): "4f3808595e8d4c81e3126cd9d0af5872cd0e3788b4819417dede28c1abec18c7",
    ("move", "motion"): "b9654cfb61b6670c764d55e0f65fc14da1cd016f370e47f4e6fcbbd4b162c832",
}
REQUIRED = ("FIRESTAFF_THERON_TRACK02_US_RAW", "FIRESTAFF_THERON_US_PAIR_DIR",
            "THERON_MOTION_NATIVE_PROBE")


def require(ok, message):
    if not ok:
        raise ValueError(message)


def parse_pose(raw):
    rows = []
    for line in raw.decode("ascii").splitlines():
        parts = line.split()
        require(len(parts) == 17 and parts[0] == parts[9], "invalid pose row")
        rows.append(dict(part.split("=", 1) for part in parts))
    require([int(r["frame"]) for r in rows] == [3505, 3519, 3550, 3600],
            "unexpected pose frames")
    return rows


def verify_pair(root):
    data = {}
    for mode in ("control", "move"):
        for kind in ("pose", "motion"):
            raw = (root / mode / (kind + ".trace")).read_bytes()
            require(hashlib.sha256(raw).hexdigest() == HASHES[mode, kind],
                    f"{mode} {kind} SHA-256 mismatch")
            data[mode, kind] = raw
    for mode in ("control", "move"):
        poses = parse_pose(data[mode, "pose"])
        expected_xy = ["0203", "0203", "0303", "0303"] if mode == "move" else ["0203"] * 4
        require([r["x"] + r["y"] for r in poses] == expected_xy, "wrong pose")
        require(all(r["level"] == "02" and r["facing"] == "01" for r in poses),
                "wrong level or facing")
        host = ["0002", "0012", "0012", "0000"] if mode == "move" else [
            "0002", "0002", "0002", "0000"]
        for row, h in zip(poses, host):
            v = int(h, 16)
            require(row["host"] == row["read0_host"] == row["read1_host"] == h and
                    int(row["read0_nibble"], 16) == (15 ^ (v & 15)) and
                    int(row["read1_nibble"], 16) == (15 ^ ((v >> 4) & 15)),
                    "wrong physical pad read")
        changes = observations(data[mode, "motion"].decode("ascii"))
        require(len(changes) == (1 if mode == "move" else 0), "unexpected TII count")
        if changes:
            row, old, new = changes[0]
            require((row["frame"], row["sp"], row["mpr"], row["level"], row["direction"],
                     row["host"], old, row["staged_x"] + row["staged_y"], new) ==
                    ("3519", "eb", "fff8687479706e00", "02", "01", "0012",
                     "0203", "0303", "0303"), "unexpected source-qualified commit")
    return data


@unittest.skipUnless(all(os.environ.get(k) for k in REQUIRED), "private US pair and probe required")
class NativeUSPair(unittest.TestCase):
    def test_reference_and_native_adapters(self):
        digest = hashlib.md5()
        with Path(os.environ[REQUIRED[0]]).open("rb") as stream:
            for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                digest.update(chunk)
            stream.seek(RAW_OFFSET)
            code = stream.read(7)
        self.assertEqual(digest.hexdigest(), RAW_MD5)
        self.assertEqual(code.hex(), "73b42040200200")
        data = verify_pair(Path(os.environ[REQUIRED[1]]))
        row, old, new = observations(data["move", "motion"].decode("ascii"))[0]
        subprocess.run([os.environ[REQUIRED[2]], code.hex(), row["mpr"], row["sp"],
                        old, row["staged_x"] + row["staged_y"], new,
                        row["direction"], "us", row["host"],
                        row["read0_nibble"], row["read1_nibble"]], check=True)

    def test_modified_trace_rejected(self):
        import tempfile
        data = verify_pair(Path(os.environ[REQUIRED[1]]))
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            for (mode, kind), raw in data.items():
                (root / mode).mkdir(exist_ok=True)
                (root / mode / (kind + ".trace")).write_bytes(raw)
            path = root / "move" / "pose.trace"
            path.write_bytes(path.read_bytes().replace(b"facing=01", b"facing=02", 1))
            with self.assertRaisesRegex(ValueError, "SHA-256 mismatch"):
                verify_pair(root)

    @unittest.skipUnless(os.environ.get("THERON_US_PAIR_NATIVE_REPLAY") and
                         os.environ.get("FIRESTAFF_THERON_US_ZIP"),
                         "native cold replay executable and US ZIP required")
    def test_native_cold_pair(self):

        # A passing native pair must belong to this exact source tree and
        # executable, and its reference witness must still be authentic.
        sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
        from verify_theron_native_replay import (
            executable_digest, source_unchanged, verify_build_provenance)
        source = Path(__file__).resolve().parents[1]
        executable = Path(os.environ["THERON_US_PAIR_NATIVE_REPLAY"]).resolve()
        provenance = verify_build_provenance(executable, source)
        executable_hash = executable_digest(executable)
        verify_pair(Path(os.environ["FIRESTAFF_THERON_US_PAIR_DIR"]))
        digest = hashlib.md5()
        with Path(os.environ["FIRESTAFF_THERON_TRACK02_US_RAW"]).open("rb") as stream:
            for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                digest.update(chunk)
        self.assertEqual(digest.hexdigest(), RAW_MD5)
        events = ["run@240:240", "i@660:240", "i@1020:240"]
        events.extend(f"i@{1500+120*n}:60" for n in range(16))
        events.append("ii@3480:90")
        for mode in ("control", "move"):
            with self.subTest(mode=mode):
                plan = events + (["up@3510:60"] if mode == "move" else [])
                env = {k: v for k, v in os.environ.items()
                       if not k.startswith("FIRESTAFF_THERON_WORLD_")}
                env.update(FIRESTAFF_THERON_WORLD_PROBE="script",
                           FIRESTAFF_THERON_WORLD_PROBE_FRAME="3505",
                           FIRESTAFF_THERON_WORLD_PROBE_SCRIPT=",".join(plan),
                           FIRESTAFF_THERON_WORLD_VERIFY_REPLAY="1",
                           FIRESTAFF_THERON_WORLD_VERIFY_US_PAIR=mode)
                run = subprocess.run([os.environ["THERON_US_PAIR_NATIVE_REPLAY"], "us"],
                                     env=env, text=True, stdout=subprocess.PIPE,
                                     stderr=subprocess.STDOUT, timeout=600)
                self.assertTrue(source_unchanged(source, provenance),
                                "native source changed during paired replay")
                self.assertEqual(executable_digest(executable), executable_hash,
                                 "native executable changed during paired replay")
                self.assertEqual(run.returncode, 0, run.stdout[-8000:])
                self.assertIn(f"WORLD us-pair={mode} baseline=1 copies={int(mode == 'move')} "
                              f"bad=0 level=02 facing=01 final={'03' if mode == 'move' else '02'},03 matched=1",
                              run.stdout)


if __name__ == "__main__":
    if not all(os.environ.get(k) for k in REQUIRED):
        sys.exit(77)
    unittest.main()
