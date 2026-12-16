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
    branch = bytes.fromhex(
        "b114 2910 d005 a2ff a0ff 60 a90c 20e744 "
        "8a 0a a8 b134 85ba c8 b134 85bb c2 20c750")
    helper = bytes.fromhex("08 48 18 6500 5308 68 28 60")
    for offset in (0x827d4, 0xc27d4, 0x1027d4,
                   0x1427d4, 0x1827d4, 0x1c27d4):
        if payload[offset:offset + len(branch)] != branch:
            raise ValueError(f"Unexpected JP branch at {offset:#x}")
    if payload[0x81ce7:0x81ce7 + len(helper)] != helper:
        raise ValueError("Unexpected JP bank helper")
    print("PASS: authentic JP Track 02 map bit 4 branch")
    return 0


if __name__ == "__main__":
    sys.exit(main())
