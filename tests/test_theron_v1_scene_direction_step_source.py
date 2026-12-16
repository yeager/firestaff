#!/usr/bin/env python3
"""Verify the bounded direction writers against original regional code."""
import hashlib
import os
from test_theron_v1_scene_intervening_source import identity, window

EDITIONS = (
    ("JP", "RAW", "b7afb338ad31be1025b53f9aff12d73a", 0x490d,
     "2eadde2d055f2b3a283ce61d0418d58c67bb83effcde1a8856516439f855c8c6"),
    ("US", "RAW", "f23601102138f87c33025877767ebf76", 0x491b,
     "3d058949e14b5b1abd60b156268f576b71a2d4c492a70543b15014b0b5059a45"),
    ("JP", "ISO", "62a39bbf43415c9739c41c2481080a49", 0x490d,
     "2eadde2d055f2b3a283ce61d0418d58c67bb83effcde1a8856516439f855c8c6"),
    ("US", "ISO", "ceb02343868f80cec899e9b239aff2da", 0x491b,
     "3d058949e14b5b1abd60b156268f576b71a2d4c492a70543b15014b0b5059a45"),
)


def main():
    count = 0
    for region, kind, md5, pc, digest in EDITIONS:
        path = os.environ.get(f"FIRESTAFF_THERON_TRACK02_{region}_{kind}")
        if not path and kind == "RAW":
            path = os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW" if region == "JP"
                                  else "FIRESTAFF_THERON_TRACK02_RAW")
        if not path:
            continue
        identity(path, md5)
        with open(path, "rb") as f:
            code = window(f, kind == "ISO", region == "JP", 0x6b, pc, 0x50)
            index = window(f, kind == "ISO", region == "JP", 0x68,
                           0x5b8d if region == "JP" else 0x5b8f, 9)
            reset = window(f, kind == "ISO", region == "JP", 0x6b,
                           0x4450 if region == "JP" else 0x445e, 26)
        reset_hash = ("7791a2f47991ab196f3e3362739b0901028ca472200e26c3cee7d36c5ac9f3d8"
                      if region == "JP" else
                      "31457fd0af01569b2130a378eea83926c721e6d13a1b60e57c8d4da31b726773")
        if hashlib.sha256(reset).hexdigest() != reset_hash:
            raise ValueError(f"Unexpected direction reset source in {region} {kind}")
        if hashlib.sha256(code).hexdigest() != digest or index.hex() != "0a0a858a8a18658aa8":
            raise ValueError(f"Unexpected direction source in {region} {kind}")
        count += 1
    if not count:
        print("SKIP: authenticated Track 02 media unavailable")
        return 77
    print(f"PASS: {count} original direction writer spans")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
