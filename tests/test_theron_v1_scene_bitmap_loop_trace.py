#!/usr/bin/env python3
"""Verify the cold JP $C529 register projection against a private trace."""
import hashlib
import os
import sys
from pathlib import Path

TRACE_SHA256 = "d687a4573a74b767d140acb9e62394e9a65470eb5bc50455a538688b51b6a329"


def verify(text):
    checked = empty = nonempty = 0
    for line in text.splitlines():
        fields = dict(item.split("=", 1) for item in line.split())
        if fields["pc"] != "c529" or fields["advances"] != "1":
            raise ValueError("unexpected source call sequence")
        if "flag" in fields and bool(int(fields["flag"])) != (fields["nonempty"] == "1"):
            raise ValueError("source flag and $C6C3 disagree")
        if fields["nonempty"] not in ("0", "1"):
            raise ValueError("invalid $C6C3 observation")
        a = int(fields["zp21"], 16)
        y = int(fields["zp81" if fields["nonempty"] == "1" else "zp20"], 16)
        if int(fields["a"], 16) != a or int(fields["y"], 16) != y:
            raise ValueError(f"$C529 register mismatch at event {checked}")
        checked += 1
        if fields["nonempty"] == "1":
            nonempty += 1
        else:
            empty += 1
    if not checked:
        raise ValueError("no complete $C529 events")
    return checked, empty, nonempty


def main():
    path = os.environ.get("FIRESTAFF_THERON_BITMAP_LOOP_TRACE")
    if not path:
        return 77
    data = Path(path).read_bytes()
    if hashlib.sha256(data).hexdigest() not in (TRACE_SHA256,
        "8385a1aeca8da0d305dd69c61b6e4ed0a886e9d338e0c33d8f769baeabb0cf23"):
        raise ValueError("unexpected trace SHA256")
    checked, empty, nonempty = verify(data.decode("ascii"))
    print(f"PASS: {checked} $C529 events ({empty} empty, {nonempty} nonempty)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
