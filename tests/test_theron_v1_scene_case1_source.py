#!/usr/bin/env python3
"""Check the JP source selector, commands and optional live dispatch."""
import hashlib
import os
from pathlib import Path
import re
import sys


def main():
    raw_path = os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW")
    if not raw_path:
        print("SKIP: private JP Track 02 is not staged")
        return 77
    raw = Path(raw_path).read_bytes()
    if (len(raw) % 2352 or hashlib.sha256(raw).hexdigest() !=
            "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb"):
        raise ValueError("Unexpected JP Track 02 identity")
    payload = b"".join(raw[i + 16:i + 2064] for i in range(0, len(raw), 2352))
    windows = (
        (0x6a, 0xd9fb, "203a450386bbbd6f2985b9a5b9d0016020975b85baa5b92910f045a6bbbd77291d7b29f024a90120dd452c0e"),
        (0x68, 0x4e2c, "858a868b8a1869038507a901200545a48ad00a20a848000000481d8035c001d02820a848010000461da902204aba0214091affa902a68be8ec1c2ed002a908204aba1628091aff"),
        (0x68, 0x5b97, "8a1aa8c5dbd003a901606260"),
        (0x6a, 0xcdcc, "203450a536c9fed004a537c9fff019200c51c903900d204251a002b13a2980913a800520795180"),
    )
    for bank, address, text in windows:
        offset = 0x81800 + (bank - 0x68) * 0x2000 + (address & 0x1fff)
        expected = bytes.fromhex(text)
        if payload[offset:offset + len(expected)] != expected:
            raise ValueError(f"Unexpected JP bank {bank:02x} address {address:04x}")
    trace = os.environ.get("FIRESTAFF_THERON_V1_SCENE_FLOW")
    if trace:
        data = Path(trace).read_bytes()
        if hashlib.sha256(data).hexdigest() != "f02800f4bddec3b5ab4a1311cd6484115ac67be891ae0cde3af13dd44aea04b5":
            raise ValueError("Unexpected scene flow identity")
        rows = [dict(re.findall(rb"(\w+)=(\w+)", l)) for l in data.splitlines()]
        expected = (
            (b"cdcf", b"cc02", b"04"), (b"cdf4", b"cc02", b"04"),
            (b"ce19", b"cc02", b"04"), (b"ce55", b"cc02", b"04"),
            (b"d9fb", b"cc02", b"5f"), (b"da22", b"cc02", b"5f"),
            (b"4e2c", b"cc02", b"5f"), (b"4e57", b"cc02", b"5f"),
        )
        if [(r[b"pc"], r[b"map"], r[b"flag"]) for r in rows[1:]] != list(expected):
            raise ValueError("Unexpected live dispatch sequence")
        if rows[6][b"bounds"] != b"00af" or rows[7][b"a"] != b"01" or rows[7][b"x"] != b"00":
            raise ValueError("Unexpected case 1 input")
    print("PASS: authentic JP case 1 source" + (" and live dispatch" if trace else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())
