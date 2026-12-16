#!/usr/bin/env python3
"""Exercise the JP text RAM projection on authenticated media."""
import os
import subprocess
import sys


def main():
    checked = 0
    for variable, md5 in (
        ("FIRESTAFF_THERON_TRACK02_JP_RAW", "b7afb338ad31be1025b53f9aff12d73a"),
        ("FIRESTAFF_THERON_TRACK02_JP_ISO", "62a39bbf43415c9739c41c2481080a49"),
    ):
        path = os.environ.get(variable)
        if path:
            command = [sys.argv[1], path, md5]
            writes = os.environ.get("FIRESTAFF_THERON_V1_STAGE_TEXT_RAM_WRITES")
            measure = os.environ.get("FIRESTAFF_THERON_V1_STAGE_TEXT_RAM_MEASURE")
            if variable.endswith("_RAW") and writes and measure:
                command.extend((writes, measure))
            subprocess.run(command, check=True)
            checked += 1
    return 0 if checked else 77


if __name__ == "__main__":
    sys.exit(main())
