#!/usr/bin/env python3
"""Compare the world-backed scene step with the pinned JP live capture."""
import os
from pathlib import Path
import re
import subprocess
import sys

import test_theron_v1_scene_live_pose_trace as trace


def main():
    media = os.environ.get("THERON_TRACK02_JP")
    capture = os.environ.get("THERON_LIVE_POSE_TRACE")
    if not media and not capture:
        return 77
    trace.require(media and capture, "Both JP media and live capture are required")
    media_path, capture_path = Path(media), Path(capture)
    record = trace.verify_media(media_path)
    trace.verify_live(capture_path, record)
    line = next(line for line in capture_path.read_text(encoding="ascii").splitlines()
                if line.startswith("record "))
    match = re.fullmatch(
        r"record frame=4238 ptr=([0-9a-f]{4}) bank=74 b2=([0-9a-f]{2}) "
        r"b3=([0-9a-f]{2}) b5=([0-9a-f]{2}) "
        r"ptr0_writer=5167/0d1167/4238 ptr1_writer=516e/0d116e/4238", line)
    trace.require(match, "Missing captured descriptor")
    kind = "bin" if trace.digest(media_path, "md5") == trace.BIN_MD5 else "iso"
    subprocess.run([sys.argv[1], "--capture-jp", media, kind, *match.groups()], check=True)
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, StopIteration, subprocess.CalledProcessError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        sys.exit(1)
