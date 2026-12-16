#!/usr/bin/env python3
"""Verify the bounded stage-2 palette upload with original Track 02 media."""
import hashlib
import os
import subprocess
import sys
from pathlib import Path

editions = (
    ("FIRESTAFF_THERON_TRACK02_JP_RAW", "b7afb338ad31be1025b53f9aff12d73a"),
    ("FIRESTAFF_THERON_TRACK02_RAW", "f23601102138f87c33025877767ebf76"),
)
if not os.environ.get("FIRESTAFF_THERON_VCE_TEST_BINARY"):
    sys.exit(77)
ran = False
for variable, md5 in editions:
    path = os.environ.get(variable)
    if not path:
        continue
    if hashlib.md5(Path(path).read_bytes()).hexdigest() != md5:
        raise ValueError(f"Unexpected original Track 02 identity for {variable}")
    subprocess.run([os.environ["FIRESTAFF_THERON_VCE_TEST_BINARY"], path, md5],
                   check=True)
    ran = True
sys.exit(0 if ran else 77)
