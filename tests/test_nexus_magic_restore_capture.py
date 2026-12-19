"""Verify saving and restoring the Magic ring with Ymir write traces."""
import csv
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import sys

CAPTURES = {
    "1": ((0,), "b7723324d73094b62ffdf5c4d214da2f7800a74e4a604d8fe9aba7c4f7a35b23",
          "1fa3e596ef892ff2fe6762d287d70f69f4fb52e053db6672d37dcccb92b05cc0"),
    "2": ((0, 0), "5737fb9daa05735d96a0d55b86dc9a5c22597f83dd29ac06a39ed8383aa9711c",
          "7d3089c294069938df42914e1f664b091091cb0d7c1e393c8e0b6ad991024c4b"),
    "4": ((0, 0, 0, 0), "68dc82cc8a424c8410aad193e2c1c08a50963ada3d6322c4c40cf9146408e51d",
          "fbfe16a7c9987d326ac5235fe46ce68566d81b49396cdb00aa9c7f88f660e3be"),
    "mixed-1-2": ((1, 2), "eb151e340f9622f03dfb6f1683b24c9234dec0460330c69700e1c23568c0872a",
          "a78afbbc9a89070d7fbf0619ba06f1b7c107e2d41035485a0aac3bb6f3d59d12"),
    "mixed-2-0": ((2, 0), "afa2627e51f03f2bf13645f30f84a84e8ea9b385b4c774e1d75c33ad11fce5ed",
          "8b86e1c99552ef0ee12bb5d5ede0d4c1ea4001c4ee48313bdc43c25741e31988"),
    "mixed-4": ((4,), "a29d4882f3f08cef96ebb3171d5afcaa97a2a8163a4ba267c5dd05f1a6db0065",
          "a750398898d1aab8136e929080136e2ac1d74c742931ad8d93732d0c0840fb29"),
    "mixed-5": ((5,), "8e2894bc05fc9fa0886cdc6823f9200302202981df3e87bb8da1304cbf51182f",
          "883137a1edaca767445dc78cf60afcf935347c147d19e661a9985260e3e6375e"),
}


def checked(path, digest):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != digest:
        raise SystemExit(f"Capture identity mismatch: {path.name}")
    return data


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_MAGIC_RESTORE_EVIDENCE")
    dm = os.environ.get("FIRESTAFF_NEXUS_MAGIC_COMPOSER_DM")
    if len(sys.argv) != 2 or not root or not dm or not Path(dm).is_file():
        return 77
    dm_bytes = checked(Path(dm), "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124")

    def select(row, mana, flags, mode, condition, index, saved):
        out = subprocess.check_output(
            [sys.argv[1], "--select", dm, row, str(index), str(mode),
             str(condition), "0", str(mana), str(flags), saved], text=True
        ).split()
        return int(out[0]), out[1], int(out[2]), int(out[3]), int(out[4]), out[5]

    for name, (actions, ram_hash, trace_hash) in CAPTURES.items():
        count = len(actions)
        folder = Path(root) / "evidence" / name
        ram = checked(folder / "wram-hi.bin", ram_hash)
        trace = checked(folder / "sh2-memory-write-trace.csv", trace_hash).decode()
        bundle = (folder / "sh2-memory-write-trace-bundle.txt").read_text()
        if "bundle_complete=1" not in bundle or "master_dropped=0" not in bundle:
            raise SystemExit("Incomplete Ymir trace")
        writes = list(csv.DictReader(trace.splitlines()))
        mana_writes = [w for w in writes if w["address"] == "0x607fbb0"
                       and w["instruction_pc"] == "0x602d20e"]
        restored = [w for w in writes if w["instruction_pc"] == "0x602a380"]
        if len(mana_writes) != count + 1 or len(restored) != count:
            raise SystemExit(f"Unexpected restore trace: {count}")
        base = 0x7fba0
        actual = ram[base + 0x3d:base + 0x42].hex()
        saved_actual = ram[base + 0x12c:base + 0x131].hex()
        mana_actual = struct.unpack_from(">i", ram, base + 0x10)[0]
        mode = struct.unpack_from(">H", ram, 0x800f2)[0]
        condition = struct.unpack_from(">H", ram, base + 0x114)[0]
        row = "0080808080"
        mana = int(mana_writes[0]["value"], 16) + dm_bytes[0x36ad8 + actions[0]]
        flags = 0
        saved = "8080808080"
        for action in actions:
            result, row, mana, flags, _, saved = select(
                row, mana, flags, mode, condition, action, saved)
            if result not in (1, 2):
                raise SystemExit("Append failed")
        result, row, mana, flags, _, saved = select(
            row, mana, flags, mode, condition, 6, saved)
        if result != 4 or saved != saved_actual:
            raise SystemExit("Saved sequence differs from Ymir")
        resource_flags = [w for w in writes if w["instruction_pc"] == "0x602d21e"]
        callback_flags = [w for w in writes if w["instruction_pc"] == "0x602a3ea"]
        if not resource_flags or not callback_flags:
            raise SystemExit("Missing resource flag writes")
        if (int(resource_flags[-1]["value"], 16) & 0x100 != 0x100
                or int(callback_flags[-1]["value"], 16) & 0x400100 != 0x400100):
            raise SystemExit("Unexpected resource flags")
        result, row, mana, flags, cost, saved = select(
            row, mana, flags, mode, condition, 6, saved)
        if (result != 5 or row != actual or mana != mana_actual
                or mana != int(mana_writes[-1]["value"], 16)
                or flags & 0x400100 != 0x400100 or cost <= 0):
            raise SystemExit(f"Restored sequence differs from Ymir: {name}, {result=} {row=} {actual=} {mana=} {mana_actual=} {flags=:x} {cost=}")
        if name == "4":
            result, empty, zero_mana, _, _, saved = select(
                row, mana, flags, mode, condition, 6, saved)
            if result != 4:
                raise SystemExit("Clear after restore failed")
            result, unchanged, remaining, _, cost, _ = select(
                empty, zero_mana, flags, mode, condition, 6, saved)
            if result != 0 or unchanged != empty or remaining != zero_mana or cost != -1:
                raise SystemExit("Insufficient mana changed the empty composer")
    print("PASS: saved sequences and aggregate restore match seven Ymir captures")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
