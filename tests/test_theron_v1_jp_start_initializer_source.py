#!/usr/bin/env python3
"""Check the JP initializer and first pad against private authenticated media."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys

JP_SHA256 = "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb"
US_SHA256 = "f0474eae8f7c660b94dba7053b2a8e32b7c41330d7e7d3f255b113489731f565"


def main():
    path = os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW")
    if not path:
        print("SKIP: authenticated JP Track 02 not staged")
        return 77
    raw = Path(path).read_bytes()
    if hashlib.sha256(raw).hexdigest() != JP_SHA256:
        raise ValueError("Unexpected JP Track 02 identity")
    ud = b"".join(raw[i + 16:i + 2064] for i in range(0, len(raw), 2352))
    base = 225 * 2048
    # Code copies recur in each quest bank. Execution is established only
    # for the cold JP route described in the source-lock note.
    init = bytes.fromhex("a901853fa2008640a0008441")
    for n in range(7):
        assert ud[0x819f0 + n * 0x40000:0x819fc + n * 0x40000] == init
    assert ud[base + 0x29b03] == 0xb8
    assert ud[base + 0x29b03 + 2 * 7 + 3] == 0xb4
    ref = int.from_bytes(ud[base + 0x2a05d:base + 0x2a05f], "little")
    assert ref == 0x0400
    # Akutuba category 1, record zero, after the category-0 door records.
    door_count_offset = base + 0x2991d + 9 * 4
    door_count = int.from_bytes(ud[door_count_offset:door_count_offset + 2], "little")
    record = base + 0x2a53b + door_count * 4
    assert ud[record:record + 6] == bytes.fromhex("000862740000")
    if len(sys.argv) > 1:
        subprocess.run([sys.argv[1], path, "jp-bin"], check=True)
        us = os.environ.get("FIRESTAFF_THERON_TRACK02_RAW")
        if us:
            if hashlib.sha256(Path(us).read_bytes()).hexdigest() != US_SHA256:
                raise ValueError("Unexpected US Track 02 identity")
            subprocess.run([sys.argv[1], us, "us-bin"], check=True)
        for env, fmt, identity in (
            ("FIRESTAFF_THERON_TRACK02_JP_ISO", "jp-iso", "62a39bbf43415c9739c41c2481080a49"),
            ("FIRESTAFF_THERON_TRACK02_US_ISO", "us-iso", "ceb02343868f80cec899e9b239aff2da"),
        ):
            image = os.environ.get(env)
            if image:
                if hashlib.md5(Path(image).read_bytes()).hexdigest() != identity:
                    raise ValueError(f"Unexpected {env} identity")
                subprocess.run([sys.argv[1], image, fmt], check=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
