#!/usr/bin/env python3
"""Check the partial bitmap source and optionally its private VDC trace."""
import hashlib
import os
from collections import Counter
from pathlib import Path
import sys

EDITIONS = {
    "JP": ("FIRESTAFF_THERON_TRACK02_JP_RAW", "b7afb338ad31be1025b53f9aff12d73a", 0x81800),
    "US": ("FIRESTAFF_THERON_TRACK02_RAW", "f23601102138f87c33025877767ebf76", 0x82000),
}
CODE_HASH = "69f0fe3a8be76df16557b0b57549485d69d085105c531b9d2fbdd6defe542130"


def verify_source(path, md5, base):
    raw = Path(path).read_bytes()
    if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != md5:
        raise ValueError("unexpected original Track 02 identity")
    start = base + 0x2a98
    code = bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                 for i in range(start, start + 0xbe))
    if hashlib.sha256(code).hexdigest() != CODE_HASH:
        raise ValueError("unexpected $CA98–$CB55 source")
    for offset, instruction in (
        (0x00, "0301"), (0x1c, "859a"), (0x20, "6908"),
        (0x22, "8599"), (0x24, "a90838e592"), (0x2b, "0f9b56"),
        (0x31, "3582b4621900a0"), (0x51, "0301"),
        (0x59, "0300"), (0x61, "0302fa"),
        (0x84, "b462b900a0"), (0x9d, "0300"), (0xa5, "0302fa"),
    ):
        expected = bytes.fromhex(instruction)
        if code[offset:offset + len(expected)] != expected:
            raise ValueError(f"unexpected instruction at $CA98+{offset:#x}")


PREFIX = ["ca98", "caa4", "caa7", "caaa", "caac", "caaf", "cab2"]
MASK_MID = ["cae9", "caeb", "caee", "caf1", "caf3", "caf6", "caf9"]
PLAIN_MID = ["cb35", "cb37", "cb3a", "cb3d"]
MASK_PAIR1, MASK_PAIR2 = ["cad0", "cadd"], ["cb06", "cb13"]
PLAIN_PAIR1, PLAIN_PAIR2 = ["cb21", "cb29"], ["cb45", "cb4d"]
PCS = set(PREFIX + MASK_MID + PLAIN_MID + MASK_PAIR1 + MASK_PAIR2 +
          PLAIN_PAIR1 + PLAIN_PAIR2)


def verify_trace(path):
    counts = Counter()
    current = None
    def finish(pcs):
        if not pcs or pcs[:len(PREFIX)] != PREFIX:
            raise ValueError("invalid partial upload prefix")
        tail = pcs[len(PREFIX):]
        for mode, pair1, middle, pair2 in (
            ("masked", MASK_PAIR1, MASK_MID, MASK_PAIR2),
            ("unmasked", PLAIN_PAIR1, PLAIN_MID, PLAIN_PAIR2),
        ):
            for rows in range(1, 9):
                if tail == pair1 * rows + middle + pair2 * rows:
                    counts[mode, rows] += 1
                    return
        raise ValueError("invalid partial upload sequence")

    with Path(path).open(encoding="ascii") as trace:
        for line in trace:
            if not line.startswith("vdc_io_write "):
                continue
            fields = dict(item.split("=", 1) for item in line.split() if "=" in item)
            pc = fields.get("writer_pc")
            if pc not in PCS:
                continue
            if pc == "ca98":
                if current is not None:
                    finish(current)
                current = []
            if current is None:
                raise ValueError("trace begins inside a partial upload")
            current.append(pc)
    if current is None:
        raise ValueError("no partial uploads in trace")
    finish(current)
    return counts


def main():
    checked = 0
    try:
        for name, (env, md5, base) in EDITIONS.items():
            path = os.environ.get(env)
            if path:
                verify_source(path, md5, base)
                print(f"PASS: {name} original $CA98 partial upload")
                checked += 1
        trace = os.environ.get("FIRESTAFF_THERON_V1_BITMAP_PARTIAL_TRACE")
        if trace:
            print("PASS: private partial upload trace", verify_trace(trace))
    except (OSError, UnicodeError, ValueError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1
    if not checked:
        print("SKIP: private original Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
