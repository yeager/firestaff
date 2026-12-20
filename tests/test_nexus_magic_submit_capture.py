"""Verify C submission against the retail composer and event queue."""
import csv
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import sys

FILES = {
    "compose-control/wram-hi.bin": "d266e69750fc9ceead51c0df8ddbae7fb3dd0b2b7d69a121b20c0daa9868da0f",
    "compose-c/sh2-memory-write-trace.csv": "502bc4c53173d6068b6eac62b9bdfefdb30b902bf4e32bd6691090e98c6fbf36",
    "compose-empty/sh2-memory-write-trace.csv": "9ce819721916f028df2cda36c038995977d0e8e2692954c31939818a25ef9710",
    "cast-dispatch/sh2-memory-write-trace.csv": "85847b9b83dae4453ffacc09aa313a4feb7a81a80f28371e80ebb4340849855f",
    "cast-dispatch/smpc-input-trace.csv": "658a614c69eaacf058cf8450ec18623f2145f72f14b2fe5a81ff2325711d2b23",
    "cast-empty-dispatch/sh2-memory-write-trace.csv": "3cac91bb92279c8f9d8fa611f97f2cd950288a8fabcaec4e4180e3c75e1273fe",
}


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_MAGIC_SUBMIT_EVIDENCE")
    dm = os.environ.get("FIRESTAFF_NEXUS_MAGIC_COMPOSER_DM")
    if len(sys.argv) != 2 or not root or not dm or not Path(dm).is_file():
        return 77
    image = Path(dm).read_bytes()
    if hashlib.sha256(image).hexdigest() != (
        "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124"
    ):
        raise SystemExit("Retail DM.BIN identity mismatch")
    entry = 0x2b4 + (32 - 2) * 2
    assert 0x29e + struct.unpack_from(">h", image, entry)[0] == 0x822
    assert image[0x822:0x826] == bytes.fromhex("d143410b")
    assert struct.unpack_from(">I", image, 0x930)[0] == 0x602c5a4
    root = Path(root)
    for name, digest in FILES.items():
        path = root / name
        if not path.is_file():
            return 77
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise SystemExit(f"Capture identity mismatch: {name}")

    def rows(name):
        with (root / name).open(newline="") as stream:
            return list(csv.DictReader(stream))

    ram = (root / "compose-control/wram-hi.bin").read_bytes()
    cursor = ram[0x7fbdd]
    attributes = struct.unpack_from(">I", ram, 0x7fbf4)[0]
    assert cursor == 1
    pads = rows("cast-dispatch/smpc-input-trace.csv")
    previous, current = (int(pads[i]["value0"]) for i in (20, 21))
    assert previous ^ current == 0x200
    queue = rows("cast-dispatch/sh2-memory-write-trace.csv")
    event = [r for r in queue if r["caller_return_address"] == "0x602a410"]
    assert [(int(r["address"], 0), int(r["value"], 0)) for r in event] == [
        (0x6079814, 1), (0x60797bc, 0x20), (0x60797c0, 0), (0x60797c4, 0)]
    empty = rows("cast-empty-dispatch/sh2-memory-write-trace.csv")
    assert not any(int(r["value"], 0) == 0x20 and int(r["address"], 0) == 0x60797b0
                   for r in empty)
    for name in ("compose-c", "compose-empty"):
        writes = rows(name + "/sh2-memory-write-trace.csv")
        assert any(int(r["instruction_pc"], 0) == 0x602a41a and
                   int(r["value"], 0) == 0 for r in writes)
        assert any(int(r["instruction_pc"], 0) == 0x602a426 and
                   int(r["value"], 0) & 0x400000 for r in writes)

    def submit(position, prev, curr):
        return list(map(int, subprocess.check_output(
            [sys.argv[1], str(position), str(prev), str(curr), str(attributes)],
            text=True).split()))

    assert submit(cursor, previous, current) == [1, 0, attributes | 0x400000, 1, 32, 0, 0]
    assert submit(0, previous, current) == [0, 0, attributes | 0x400000, 0, 0, 0, 0]
    assert submit(cursor, current, current) == [0, cursor, attributes, 0, 0, 0, 0]
    print("C submission and empty composition agree with the captured queue")
    return 0


if __name__ == "__main__":
    sys.exit(main())
