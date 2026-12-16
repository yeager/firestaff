#!/usr/bin/env python3
"""Check US stage text against available authenticated media and traces."""
import os
import subprocess
import sys


def main():
    raw = os.environ.get("FIRESTAFF_THERON_TRACK02_US_RAW")
    iso = os.environ.get("FIRESTAFF_THERON_TRACK02_US_ISO")
    raw_md5 = "f23601102138f87c33025877767ebf76"
    iso_md5 = "ceb02343868f80cec899e9b239aff2da"
    if not raw and not iso:
        return 77
    command = [sys.argv[1]]
    if raw:
        command.extend((raw, raw_md5))
        if iso:
            command.extend((iso, iso_md5))
            writes = os.environ.get("FIRESTAFF_THERON_V1_STAGE_TEXT_US_RAM_WRITES")
            measure = os.environ.get("FIRESTAFF_THERON_V1_STAGE_TEXT_US_RAM_MEASURE")
            if writes and measure:
                command.extend((writes, measure))
    else:
        command.extend((iso, iso_md5))
    subprocess.run(command, check=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
