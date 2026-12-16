import hashlib
import os
from pathlib import Path
import sys


def main():
    editions = (
        ("JP", "FIRESTAFF_THERON_TRACK02_JP_RAW", "b7afb338ad31be1025b53f9aff12d73a", 0x93218),
        ("US", "FIRESTAFF_THERON_TRACK02_RAW", "f23601102138f87c33025877767ebf76", 0x93a9b),
    )
    checked = 0
    for name, variable, digest, first in editions:
        if not (path := os.environ.get(variable)):
            continue
        raw = Path(path).read_bytes()
        if len(raw) % 2352 or hashlib.md5(raw).hexdigest() != digest:
            raise ValueError(f"Unexpected {name} Track 02 identity")
        payload = b"".join(raw[i + 16:i + 2064] for i in range(0, len(raw), 2352))
        for bank in range(7):
            for copy in (0, 0x104):
                offset = first + bank * 0x40000 + copy
                span = payload[offset:offset + 44]
                if hashlib.sha256(span).hexdigest() != (
                    "39faea4ac47934a396dc277723d1aeb88ad586e665260c7be7f38ae4f7d467ff"
                ):
                    raise ValueError(f"Unexpected {name} plane write at {offset:#x}")
                if bytes.fromhex("49 ff 85 a8") not in payload[offset - 80:offset]:
                    raise ValueError("Missing complement-mask setup")
                for plane in range(4):
                    if span[plane * 11 + 4] != 0x0f + 0x10 * plane:
                        raise ValueError("Unexpected plane selector")
        print(f"PASS: {name} source plane writes")
        checked += 1
    if not checked:
        print("SKIP: private Track 02 BINs are not staged")
        return 77
    return 0


if __name__ == "__main__":
    sys.exit(main())
