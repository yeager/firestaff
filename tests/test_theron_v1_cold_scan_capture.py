#!/usr/bin/env python3
"""Replay the captured cold scan against the authenticated initial map."""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import sys

RAM_SHA256 = "372709ce1342a0c1c2687c59458c34a078ab4576577da96d72e506a2a1de7b20"
TRACE_SHA256 = "b6b8a3a54a6dadd9f9f0dcc4729abd738b381c46779b95c3f9a7d439a43338e4"


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--runner", required=True)
    args = parser.parse_args()
    prefix = os.environ.get("FIRESTAFF_THERON_COLD_CAPTURE_PREFIX")
    trace = os.environ.get("FIRESTAFF_THERON_COLD_SCAN_TRACE")
    tracks = [(kind, os.environ.get("FIRESTAFF_THERON_TRACK02_JP_" + suffix))
              for kind, suffix in (("bin", "RAW"), ("iso", "ISO"))]
    if not prefix or not trace or not any(path for _, path in tracks):
        print("SKIP: authenticated JP media, cold RAM and scan trace required")
        return 77
    try:
        ram = Path(prefix + ".before.ram")
        trace = Path(trace)
        for path, digest in ((ram, RAM_SHA256), (trace, TRACE_SHA256)):
            if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
                raise ValueError(f"Unexpected SHA256 for {path.name}")
        rows = [dict(field.split("=", 1) for field in line.split()[1:])
                for line in trace.read_text().splitlines()]
        scan = [r for r in rows if r["pc"] == "cd9a"]
        if len(scan) != 30 or [int(r["b9"], 16) for r in scan] != list(range(30)):
            raise ValueError("Unexpected cold scan sequence")
        if [r["h"] for r in rows if r["pc"] == "cdba"] != ["d808", "d807", "d806"]:
            raise ValueError("Unexpected cold scan handles")
        if not any(r["pc"] == "cdcf" and r["h"] == "cc02" for r in rows):
            raise ValueError("Unexpected ground handle")
        for kind, track in tracks:
            if track:
                subprocess.run([args.runner, kind, track, str(ram)], check=True)
    except (OSError, ValueError, KeyError, subprocess.CalledProcessError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
