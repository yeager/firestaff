"""Check the Magic ring's clear operation against Ymir write traces."""
import csv
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import sys

CAPTURES = {
    1: ("c655ff4ea4562f70d487108b316f2d69bbbf5effe9a0e0e73fc14b1fc8ccdd79",
        "f7178b25fb2691c94c3dcf42f3d8b65b887082a41ceb6ebd50de343788fc6fec"),
    2: ("43126833fd80b0867b5bfd26da2924b6f7c7ac7313255b7d85d2d4382669a603",
        "cd8daf6205ebe0f7ff092d19382b26e51184ad8ce592ed52d73c15b4e3aa3e30"),
    4: ("70aab10f218d9c9938d8201927a3316210f7acf959c2b57730efb26c1c0d8a8a",
        "f46f7444ecf4464d7429b60fd30c7b8e5855d90383fae4f17d48d5f4d5ffe992"),
}


def checked(path, digest):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != digest:
        raise SystemExit(f"Capture identity mismatch: {path.name}")
    return data


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_MAGIC_CLEAR_EVIDENCE")
    dm = os.environ.get("FIRESTAFF_NEXUS_MAGIC_COMPOSER_DM")
    if len(sys.argv) != 2 or not root or not dm or not Path(dm).is_file():
        return 77
    checked(Path(dm), "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124")
    for count, (ram_hash, trace_hash) in CAPTURES.items():
        folder = Path(root) / "clear-evidence" / str(count)
        ram = checked(folder / "wram-hi.bin", ram_hash)
        trace = checked(folder / "sh2-memory-write-trace.csv", trace_hash).decode()
        bundle = (folder / "sh2-memory-write-trace-bundle.txt").read_text()
        if "bundle_complete=1" not in bundle or "master_dropped=0" not in bundle:
            raise SystemExit("Incomplete Ymir trace")
        writes = list(csv.DictReader(trace.splitlines()))
        mana_writes = [w for w in writes if w["address"] == "0x607fbb0"]
        clears = [w for w in writes if w["instruction_pc"] == "0x6041fbc"]
        if len(mana_writes) != count or len(clears) != 5:
            raise SystemExit(f"Unexpected clear trace: {count}")
        base = 0x7fba0
        actual = ram[base + 0x3d:base + 0x42].hex()
        actual_mana = struct.unpack_from(">i", ram, base + 0x10)[0]
        if actual_mana != int(mana_writes[-1]["value"], 16):
            raise SystemExit("Clear changed mana")
        # The captured clear state supplies the starting empty buffer.
        row = actual
        mana = int(mana_writes[0]["value"], 16) + Path(dm).read_bytes()[0x36ad8]
        mode = struct.unpack_from(">H", ram, 0x800f2)[0]
        condition = struct.unpack_from(">H", ram, base + 0x114)[0]
        flags = struct.unpack_from(">I", ram, base + 0x54)[0]
        for _ in range(count):
            out = subprocess.check_output(
                [sys.argv[1], "--apply", dm, row, "0", str(mode),
                 str(condition), "0", str(mana), str(flags)], text=True).split()
            if int(out[0]) not in (1, 2):
                raise SystemExit("Append failed")
            row, mana, flags = out[1], int(out[2]), int(out[3])
        result, cleared, remaining, _, cost, saved = subprocess.check_output(
            [sys.argv[1], "--select", dm, row, "6", str(mode), str(condition),
             "0", str(mana), str(flags), "8080808080"], text=True).split()
        if (result != "4" or cleared != actual or int(remaining) != actual_mana
                or cost != "0" or saved != ram[base + 0x12c:base + 0x131].hex()):
            raise SystemExit(f"Clear differs from Ymir: {count}")
    print("PASS: clearing one, two and four entries matches Ymir without a refund")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
