#!/usr/bin/env python3
"""Check the JP source windows and the two cold-trace record examples."""
import hashlib
import os
from pathlib import Path
import sys


def main():
    path = os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW")
    if not path:
        print("SKIP: private JP Track 02 is not staged")
        return 77
    raw = Path(path).read_bytes()
    if (len(raw) % 2352 or hashlib.sha256(raw).hexdigest() !=
            "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb"):
        raise ValueError("Unexpected JP Track 02 identity")
    payload = b"".join(raw[i + 16:i + 2064]
                       for i in range(0, len(raw), 2352))
    # The repeated code occurrence is a candidate, not a unique load path.
    code = {
        0x568d: "a536c9fed004a537c9fff013200c51c9039007d00a20a251854d20795180e1",
        0x5705: "7336204b20020060",
        0x5142: ("200c51aaa90c20e744dabde36985166417a5368514a53729038515"
                 "20b959fabdf36918651a853abd036a651b853bbd136a853c20e74460"),
        0x5179: "a536c9fed004a537c9fff00c44bbc2b13a8536c8b13a853760",
        0x51a2: "a905441f4a4a4a4a60",
        0x510c: "a537293c4a4a60",
        0x56af: "c9a0d00280d8",
    }
    for pc, text in code.items():
        expected = bytes.fromhex(text)
        offset = 0x7d800 + pc
        if payload[offset:offset + len(expected)] != expected:
            raise ValueError(f"Unexpected JP code at {pc:#x}")
    if hashlib.sha256(payload[0x7d800 + 0x59b9:0x7d800 + 0x5a41]).hexdigest() != (
            "8f4d2f3172918ae19586f0834b807ebdf37dd8f3b491d79649a426fecc8deb45"):
        raise ValueError("Unexpected JP multiply routine")
    # Bank $74 source projection and the actual type 1/type 3 table entries.
    for offset, expected in {
        0x9a1e4: "06", 0x9a1f4: "b7", 0x9a204: "75", 0x9a214: "0c",
        0x9a1e6: "08", 0x9a1f6: "93", 0x9a206: "77", 0x9a216: "0c",
        0x9adbd: "050c", 0x9afbb: "feff",
    }.items():
        data = bytes.fromhex(expected)
        if payload[offset:offset + len(data)] != data:
            raise ValueError(f"Unexpected JP data at {offset:#x}")
    print("PASS: authentic JP chain code, tables and record examples")
    return 0


if __name__ == "__main__":
    sys.exit(main())
