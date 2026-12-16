#!/usr/bin/env python3
"""Verify the bounded bitmap mutation against original media and a private trace."""
from collections import Counter
import hashlib
import os
from pathlib import Path
import subprocess
import sys

EDITIONS = {
    "JP": ("FIRESTAFF_THERON_TRACK02_JP_RAW", "b7afb338ad31be1025b53f9aff12d73a",
           0x81800, 0x11a05),
    "US": ("FIRESTAFF_THERON_TRACK02_RAW", "f23601102138f87c33025877767ebf76",
           0x82000, 0x11a88),
}
CODE_HASH = "acb49f910f6c63f0277cd0a11be83b3d28569e4f1d07c4d44102e9c356762d56"
TRACE_ENV = "FIRESTAFF_THERON_BITMAP_MUTATION_TRACE"
HELPER_ENV = "FIRESTAFF_THERON_BITMAP_MUTATION_HELPER"


def verify_source(path, md5, base, offset):
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != md5:
        raise ValueError("unexpected original Track 02 identity")
    start = base + offset
    code = bytes(raw[i // 2048 * 2352 + 16 + i % 2048]
                 for i in range(start, start + 0x45))
    if hashlib.sha256(code).hexdigest() != CODE_HASH:
        raise ValueError("unexpected bitmap mutation instructions")
    for pos, opcode in ((0, "a5ba0aaa"), (6, "1865bac9099002a90838e5ba"),
                        (0x17, "0fb70205a99562"), (0x22, "1fb702"),
                        (0x2d, "2fb702"), (0x38, "3fb702"),
                        (0x3f, "e8e888d0cf60")):
        expected = bytes.fromhex(opcode)
        if code[pos:pos + len(expected)] != expected:
            raise ValueError(f"unexpected instruction at +{pos:#x}")


def verify_trace(path, helper=None):
    counts, records, expected_outputs = Counter(), [], []
    pending = None
    with Path(path).open(encoding="ascii") as trace:
        for line in trace:
            fields = dict(part.split("=", 1) for part in line.split())
            pc = int(fields["pc"], 16)
            if pc == 0xba05:
                if pending is not None:
                    raise ValueError("nested or incomplete mutation")
                inputs = tuple(int(fields[k], 16) for k in ("ba", "b8", "b7", "a8", "a9"))
                data = bytes.fromhex(fields["buffer"])
                if len(data) != 32:
                    raise ValueError("invalid input buffer length")
                pending = (inputs, data)
            elif pc == 0xba49:
                if pending is None:
                    raise ValueError("mutation return without entry")
                inputs, data = pending
                if tuple(int(fields[k], 16) for k in ("ba", "b8", "b7", "a8", "a9")) != inputs:
                    raise ValueError("mutation inputs changed")
                after = bytes.fromhex(fields["buffer"])
                first, height, planes, keep, set_bits = inputs
                end = min((first + height) & 255, 8)
                if first >= 8 or end <= first or len(after) != 32:
                    raise ValueError("trace outside bounded mutation")
                result = bytearray(data)
                for row in range(first, end):
                    for plane, offset in enumerate((0, 1, 16, 17)):
                        index = offset + 2 * row
                        result[index] = (result[index] & keep) | (
                            set_bits if planes & (1 << plane) else 0)
                if result != after:
                    raise ValueError("source mutation differs from captured buffer")
                counts[end - first] += 1
                if helper:
                    records.append(" ".join(f"{n:02x}" for n in inputs) + " " + data.hex() + "\n")
                    expected_outputs.append(after.hex())
                pending = None
            else:
                raise ValueError("unexpected trace PC")
    if pending is not None or not counts:
        raise ValueError("empty or incomplete trace")
    if helper:
        run = subprocess.run([helper, "--stream"], input="".join(records), text=True,
                             capture_output=True, check=True)
        if run.stdout.splitlines() != expected_outputs:
            raise ValueError("native helper differs from captured buffer")
    return counts


def main():
    checked = 0
    try:
        for name, (env, md5, base, offset) in EDITIONS.items():
            path = os.environ.get(env)
            if path:
                verify_source(path, md5, base, offset)
                print(f"PASS: {name} original bitmap mutation")
                checked += 1
        trace = os.environ.get(TRACE_ENV)
        if trace:
            print("PASS: private mutation trace", verify_trace(trace, sys.argv[1] if len(sys.argv) > 1 else os.environ.get(HELPER_ENV)))
    except (OSError, UnicodeError, ValueError, KeyError, subprocess.SubprocessError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1
    if not checked:
        print("SKIP: private original Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
