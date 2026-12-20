"""Compare the source-derived undo with authentic Ymir write traces."""
import csv
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import sys

CAPTURES = {
    "single": (1, "9ac85f4c31653966a7999acae9915540a7dc0508fb85754356c273bdb2d0e60a",
               "9a3f0c193f95c34962c7a26a6369bf2c13c459353f4d037981372d9690232cee"),
    "two": (2, "77764e1e5ebfa9c26577e1f3ef475e39f5968381990b539c34400927d651bd54",
            "5658ea3fba0a2de3eed6107b8ecd0240e8491f07bee6c7587863a187eb3ca0bb"),
    "full": (4, "7225c84fa62683c1cc4757963ba210bad86b418a1c36a79873756cefc45ca154",
             "f7d2406d3819f5e96183b6994dc4e3bc34685c101e59c241894e848909d14d4d"),
}


def checked(path, digest):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != digest:
        raise SystemExit(f"Capture identity mismatch: {path.name}")
    return data


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_MAGIC_UNDO_EVIDENCE")
    dm = os.environ.get("FIRESTAFF_NEXUS_MAGIC_COMPOSER_DM")
    if len(sys.argv) != 2 or not root or not dm or not Path(dm).is_file():
        return 77
    checked(Path(dm), "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124")

    def apply(state, operation, selection=0):
        row, mana, flags, condition, mode = state
        output = subprocess.check_output(
            [sys.argv[1], operation, dm, row, str(selection), str(mode), str(condition),
             "0", str(mana), str(flags)], text=True).split()
        result, row, mana, flags, cost = output
        return int(result), (row, int(mana), int(flags), condition, mode), int(cost)

    initial_ram = checked(Path(root) / "single/wram-hi.bin", CAPTURES["single"][1])
    base = 0x7fba0
    initial = (initial_ram[base + 0x3d:base + 0x42].hex(),
               struct.unpack_from(">i", initial_ram, base + 0x10)[0],
               struct.unpack_from(">I", initial_ram, base + 0x54)[0],
               struct.unpack_from(">H", initial_ram, base + 0x114)[0],
               struct.unpack_from(">H", initial_ram, 0x800f2)[0])
    for name, (count, ram_hash, trace_hash) in CAPTURES.items():
        folder = Path(root) / name
        ram = checked(folder / "wram-hi.bin", ram_hash)
        trace = checked(folder / "sh2-memory-write-trace.csv", trace_hash).decode()
        bundle = (folder / "sh2-memory-write-trace-bundle.txt").read_text()
        if "bundle_complete=1" not in bundle or "master_dropped=0" not in bundle:
            raise SystemExit("Incomplete Ymir trace")
        writes = list(csv.DictReader(trace.splitlines()))
        refunds = [w for w in writes if w["instruction_pc"] == "0x602d214"
                   and w["address"] == "0x607fbb0"]
        clears = [w for w in writes if w["instruction_pc"] == "0x602a350"]
        if len(refunds) != 1 or len(clears) != 1:
            raise SystemExit(f"Unexpected undo trace: {name}")
        base = 0x7fba0
        actual = (ram[base + 0x3d:base + 0x42].hex(),
                  struct.unpack_from(">i", ram, base + 0x10)[0])
        condition = struct.unpack_from(">H", ram, base + 0x114)[0]
        mode = struct.unpack_from(">H", ram, 0x800f2)[0]
        state = initial
        if state[3:] != (condition, mode):
            raise SystemExit("Capture conditions differ")
        for _ in range(count):
            result, state, _ = apply(state, "--apply")
            if result not in (1, 2):
                raise SystemExit("Append failed")
        result, state, _ = apply(state, "--select", 7)
        if result != 3 or state[:2] != actual or state[1] != int(refunds[0]["value"], 16):
            raise SystemExit(f"Undo differs from Ymir: {name}")
        if int(clears[0]["address"], 16) != 0x06000000 + base + 0x3e + min(count - 1, 3):
            raise SystemExit(f"Undo cleared the wrong slot: {name}")
    print("PASS: single, double and full-buffer undo match Ymir")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
