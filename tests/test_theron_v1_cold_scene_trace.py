#!/usr/bin/env python3
"""Compare the native cold scene with an authenticated Mednafen capture."""
import argparse
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

TRACK_MD5 = {
    "b7afb338ad31be1025b53f9aff12d73a",
    "62a39bbf43415c9739c41c2481080a49",
}
CAPTURE_SHA256 = {
    "before.ram": "372709ce1342a0c1c2687c59458c34a078ab4576577da96d72e506a2a1de7b20",
    "before.vram": "477e185bbb73344786bb09fa5e36eec7da41f75fab3719dc99df2b30ad21a4b2",
    "after.vram": "4e7af894b8605f674e9ad7174289193cf8228f1640ac6c2d4c9b2a7986fdf34d",
    "before.regs": "4c5ffbabaeb4b08e92b030ac3156227bf95ee0de5a670f9a8fb4e9322e45ccfc",
    "vwr": "e8e8e1ba88369cebea352cfe85623c045340524a5f5662e474c326857293d8c3",
}
# CPU writes to the SAT staging area, observed at $6D:D6AE..D6E9.
SAT_RANGES = ((1872, 2128, 0x7f00), (2560, 2568, 0x7f00), (2584, 2592, 0x7f00))


def digest(path, algorithm):
    h = hashlib.new(algorithm)
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def require(condition, message):
    if not condition:
        raise ValueError(message)


def words(data):
    require(len(data) % 4 == 0, "partial VWR record")
    return list(struct.iter_unpack("<HH", data))


def replay(before, writes):
    out = bytearray(before)
    for address, word in writes:
        require(address < len(out) // 2, f"invalid VWR address {address:04x}")
        struct.pack_into("<H", out, address * 2, word)
    return bytes(out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runner", required=True, type=Path)
    parser.add_argument("--track", type=Path)
    parser.add_argument("--capture", type=Path, help="prefix of vdc.before.ram, vdc.vwr, etc.")
    args = parser.parse_args()
    track = args.track or os.getenv("FIRESTAFF_THERON_TRACK02_JP_RAW") or os.getenv(
        "FIRESTAFF_THERON_TRACK02_JP_ISO")
    capture = args.capture or os.getenv("FIRESTAFF_THERON_COLD_CAPTURE_PREFIX")
    if not track or not capture:
        print("SKIP: JP Track 02 and cold capture prefix are required", file=sys.stderr)
        return 77
    track, capture = Path(track), Path(capture)
    md5 = digest(track, "md5")
    require(md5 in TRACK_MD5, "unrecognized JP Track 02 identity")
    files = {}
    for suffix, expected in CAPTURE_SHA256.items():
        path = Path(str(capture) + "." + suffix)
        require(digest(path, "sha256") == expected, f"capture hash mismatch: {suffix}")
        files[suffix] = path.read_bytes()
    require(len(files["before.ram"]) == 8192 and len(files["before.vram"]) == 65536
            and len(files["after.vram"]) == 65536, "invalid snapshot sizes")
    require(b"cr=00c8" in files["before.regs"] and b"mwr=005a" in files["before.regs"],
            "unsupported VDC register state")
    source = words(files["vwr"])
    require(len(source) == 3664, "unexpected source VWR count")
    excluded = set()
    for start, end, address in SAT_RANGES:
        for i in range(start, end):
            require(source[i][0] == address + i - start, f"unexpected SAT address at {i}")
            excluded.add(i)
    require(len(excluded) == 272, "unexpected SAT exclusion count")
    selected = [write for i, write in enumerate(source) if i not in excluded]
    require(len(selected) == 3392, "unexpected scene VWR count")
    require(replay(files["before.vram"], source) == files["after.vram"],
            "source VWR replay does not reproduce captured VRAM")
    with tempfile.TemporaryDirectory(prefix="theron-cold-scene-", dir=os.environ.get(
            "FIRESTAFF_TEST_SCRATCH_ROOT", os.getcwd())) as tmp:
        native_vwr = Path(tmp) / "native.vwr"
        native_vram = Path(tmp) / "native.vram"
        subprocess.run([str(args.runner.resolve()), str(track.resolve()), md5,
                        str(capture.resolve()), str(native_vwr), str(native_vram)], check=True)
        native = words(native_vwr.read_bytes())
        require(len(native) == len(selected), f"native VWR count {len(native)}")
        for i, (actual, expected) in enumerate(zip(native, selected)):
            require(actual == expected, f"VWR {i}: native {actual!r}, source {expected!r}")
        final = native_vram.read_bytes()
        require(final == replay(files["before.vram"], native),
                "native observer replay differs from native device VRAM")
        require(final == files["after.vram"], "native final VRAM differs from captured VRAM")
    print("PASS: 3392 ordered scene VWR writes and 65536 VRAM bytes; 272 SAT writes excluded")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        sys.exit(1)
