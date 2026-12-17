#!/usr/bin/env python3
"""Compare the native reset display rows with the private System Card."""
import hashlib
import os
from pathlib import Path
import re


def main():
    path = os.environ.get("FIRESTAFF_THERON_SYSCARD3_RAW")
    if not path:
        return 77
    firmware = Path(path).read_bytes()
    if len(firmware) != 262656 or hashlib.sha256(firmware).hexdigest() != (
        "df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1"
    ):
        raise ValueError("Unexpected System Card identity")
    source = (Path(__file__).resolve().parents[1] / "src/theron/theron_v1_native_reset.c").read_text()
    source = source.split("static bool reset_display_data", 1)[1].split("static bool reset_display_read", 1)[0]
    arrays = {}
    for name, body in re.findall(r"(\w+)\[\]=\{([0-9a-fx,\s]+)\}", source):
        arrays[name] = bytes(int(x.strip(), 0) for x in body.split(","))
    for name, value in re.findall(r'static const uint8_t (\w+)\[\]="([^"]*)"', source):
        arrays[name] = value.encode("ascii")
    rows = re.findall(r"\{(0x[0-9a-f]+),(\d+),(\d+),(\d+),(\w+),sizeof \w+(?:-1)?\}", source)
    if len(rows) != 22:
        raise ValueError("Unexpected reset display row count")
    for address, high, low, row, name in rows:
        expected = bytes((int(high), int(low), int(row))) + arrays[name] + b"\xff"
        # MPR6 selects System Card bank 1 for the display table.
        offset = 512 + 0x2000 + (int(address, 16) & 0x1fff)
        if firmware[offset:offset + len(expected)] != expected:
            raise ValueError(f"Display row mismatch at {address}")
    print("PASS: authentic System Card reset display rows")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
