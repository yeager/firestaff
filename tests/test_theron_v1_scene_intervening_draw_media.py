#!/usr/bin/env python3
"""Exercise the bounded intervening draw against authenticated media."""
import os
import subprocess
import sys

EDITIONS = (
    ("FIRESTAFF_THERON_TRACK02_JP_RAW", "b7afb338ad31be1025b53f9aff12d73a"),
    ("FIRESTAFF_THERON_TRACK02_JP_ISO", "62a39bbf43415c9739c41c2481080a49"),
    ("FIRESTAFF_THERON_TRACK02_RAW", "f23601102138f87c33025877767ebf76"),
    ("FIRESTAFF_THERON_TRACK02_US_ISO", "ceb02343868f80cec899e9b239aff2da"),
)


def main():
    count = 0
    glyph = os.environ.get("FIRESTAFF_THERON_V1_GLYPH_TRACE_PREFIX")
    blit = os.environ.get("FIRESTAFF_THERON_V1_INTERVENING_BLIT_CAPTURE")
    for env, md5 in EDITIONS:
        path = os.environ.get(env)
        if not path:
            continue
        args = [sys.argv[1], path, md5]
        if env == "FIRESTAFF_THERON_TRACK02_JP_RAW" and glyph and blit:
            args.extend((glyph, blit))
        subprocess.run(args, check=True)
        count += 1
    if not count:
        print("SKIP: authenticated Track 02 media unavailable")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
