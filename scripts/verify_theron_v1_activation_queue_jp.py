#!/usr/bin/env python3
"""Verify the bounded JP activation queue write/read sequence."""
import argparse
import os
from pathlib import Path

from verify_theron_v1_activation_jp import (
    IDENTITIES, check, require, rows, verify_capture, verify_source,
)

PINS = {
    "queue-writes.tsv": "46cea5bcdf60fd3374d565607c7496392edc01f83e961026a801b0d4b24283e1",
    "queue-context.tsv": "86137ab900d0ecf3b81cf0ff50a30f1346a1cbd8b6247d5ae29624bb137f2d46",
    "activation-write.tsv": "19e4ff0486ec5f8ec7f4758fbd05a793e76aa254eb39fd65d9caea1d95ce865f",
    "activation-branch.tsv": "78fede13d62ec78c2d49a75ad74ba4826051cb73e5a5e4b7506aae1525b77882",
    "tile-write.tsv": "acfab4206f2c70b5cac7ac2d9e72f6543cc4311c63e70fa15ea5665d4ef29cec",
    "branch.tsv": "950fe40ffd77c036382fcd59d1a53cf6228ed95181a1eaa6a9016d367ecb2bcb",
    "destination.tsv": "85a4c42c165c46408dd0781e24ff4b26ee280e7f45815c01070fad5b2277b703",
    "input.tsv": "c5c4a5bacd3e4461b0d15ddb044f3e7e736ddd7d436ee3c41e68e305c2df1c18",
    "pose.tsv": "8e434c77f319ce0f66f18be903afbfa55fef2538937b361d9deb785eb7df44f0",
    "run.sh": "a7deb1e6c2ae8add19d1a393fe04e62a37f77f44494a4ffa0c7ddd8d65449930",
}
BINARY = "174a1c21105061ba777cb6d68725c7279f4717328bd2bca4b10607303fc7bcbe"


def verify_queue(directory, iso):
    def code(pc, size):
        offset = (0x6d - 0x68) * 0x2000 + (pc & 0x1fff) + 0x81800 - 224 * 2048
        require(0 <= offset <= len(iso) - size, "code offset")
        return iso[offset:offset + size]

    require(code(0xcbc9, 9) == bytes.fromhex("b9 34 29 91 bc 88 10 f8 60"),
            "queue record copy")
    require(code(0xcc08, 16) == bytes.fromhex(
        "20 bd c9 5a a0 09 b1 bc 99 34 29 88 10 f8 7a 20"),
            "queue record restore")
    writes = rows(directory / "queue-writes.tsv")
    record = [r for r in writes if r["frame"] == "4409"
              and 0x60ff <= int(r["addr"], 16) <= 0x6108]
    require([int(r["addr"], 16) for r in record] == list(range(0x6108, 0x60fe, -1))
            and all(r["pc"] == "cbcc" and r["bank"] == "6d"
                    and int(r["physical"], 16) == 0xec000 + (int(r["addr"], 16) & 0x1fff)
                    for r in record), "queue slot writes")
    node = bytes(int(r["value"], 16) for r in reversed(record))
    require(node == bytes.fromhex("1a 00 00 00 08 00 02 03 00 00"), "queue payload")
    context = rows(directory / "queue-context.tsv")
    origin = [r for r in context if r["frame"] == "4408" and r["pc"] == "479c"]
    require(len(origin) == 1 and origin[0]["ctx"][8:] == node.hex()[8:],
            "pre-queue context")
    queued = [r for r in context if r["frame"] == "4409" and r["pc"] == "ca35"]
    require(len(queued) == 1 and queued[0]["ctx"] == node.hex(), "queued context")
    read = [r for r in context if r["frame"] == "4647" and r["pc"] == "cc0b"]
    require(len(read) == 1 and read[0]["ptr"] == "60ff" and read[0]["mpr3"] == "76"
            and read[0]["node"] == node.hex(), "same slot restored")
    cleared = [r for r in writes if r["frame"] == "4647" and r["addr"] == "6103"
               and r["pc"] == "cacd" and r["value"] == "00"]
    require(len(cleared) == 1, "slot type cleared")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    names = ("capture", "iso", "track", "cue", "binary", "bios")
    for name in names:
        value = os.environ.get("FIRESTAFF_THERON_V1_ACTIVATION_QUEUE_" + name.upper())
        parser.add_argument("--" + name, type=Path, default=Path(value) if value else None)
    a = parser.parse_args()
    if not any(getattr(a, name) for name in names):
        print("SKIP: private Theron activation queue reference not configured.")
        return 77
    if not all(getattr(a, name) for name in names):
        parser.error("configure all six private paths or none")
    for name, digest in PINS.items():
        check(a.capture / name, digest)
    for name, digest in IDENTITIES.items():
        check(getattr(a, name), BINARY if name == "binary" else digest,
              "md5" if name == "bios" else "sha256")
    iso = a.iso.read_bytes()
    verify_source(iso)
    verify_queue(a.capture, iso)
    verify_capture(a.capture)
    print("PASS: JP queue slot written at 4409, restored at 4647, then tile activation and teleport.")
    print("Scope: same queue slot and payload; original actuator dispatch identity is not directly traced.")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, KeyError, IndexError) as exc:
        raise SystemExit(str(exc)) from exc
