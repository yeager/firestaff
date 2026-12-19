"""Compare the composer slot writes with authenticated Ymir captures."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tarfile

ARCHIVES = {
    "control-down-captures": "aec86838b7b2ce233cd808d0c93a8db4357f70525457665bbead5a1de7e3c79c",
    "up-a-capture": "bd356db27b3bc5aa1706c376856b2ed16dd7c29e2627f1da8e5698c7451cce4c",
    "diag-up-right-a-capture": "648625e2d61f122fdbd33c35bbda096e79ce5b24074b5f60e3ab45032c348175",
    "right-a-capture": "b33ac894d74471b008832a6e8bf1a39a45ff2ce71e25dece41f2d5160f75c467",
    "diag-down-right-a-capture": "7a8e3c8423d67b2f59da3628406643236f7fa22d3157ad422f2e2bb2b337c094",
    "down-a-capture": "c898b58eb6da2b0885e9e1d74466adb7ee89f9bc89acecffb38d9778abba16d6",
    "diag-down-left-a-capture": "7eee3d5b680c641888f17a35ab8a50a78d0cdb96a8879f86b9864a9f61e21919",
    "four-action0-capture": "994fbffc33bf1f2dce04f2227f4b48e14183dd05fc0a411b9df772282e61ad83",
}


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_MAGIC_COMPOSER_EVIDENCE")
    if len(sys.argv) != 2 or not root:
        return 77
    captures = {}
    for name, digest in ARCHIVES.items():
        path = Path(root) / (name + ".tar.gz")
        if not path.is_file():
            return 77
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise SystemExit(f"Capture identity mismatch: {name}")
        with tarfile.open(path) as archive:
            members = [m for m in archive if m.name.endswith("/wram-hi.bin")]
            if name == "control-down-captures":
                members = [m for m in members if "clean-control" in m.name]
            if len(members) != 1:
                raise SystemExit(f"Unexpected capture members: {name}")
            ram = archive.extractfile(members[0]).read()
        if len(ram) != 0x100000:
            raise SystemExit("Unexpected high WRAM size")
        captures[name] = ram[0x7fba0 + 0x3d:0x7fba0 + 0x42].hex()

    def append(row, action, applied):
        output = subprocess.check_output(
            [sys.argv[1], row, str(action), str(applied)], text=True).split()
        return int(output[0]), output[1]

    initial = captures["control-down-captures"]
    names = ("up-a-capture", "diag-up-right-a-capture", "right-a-capture",
             "diag-down-right-a-capture", "down-a-capture", "diag-down-left-a-capture")
    for action, name in enumerate(names):
        if append(initial, action, 1) != (1, captures[name]):
            raise SystemExit(f"Composer mismatch for {name}")
    if append(initial, 0, 0) != (0, initial) or append(initial, 6, 1) != (-1, initial):
        raise SystemExit("Rejected action changed the composer")
    row = initial
    for cursor in range(4):
        result, row = append(row, 0, 1)
        if result != (2 if cursor == 3 else 1):
            raise SystemExit("Unexpected composer result")
    if row != captures["four-action0-capture"]:
        raise SystemExit("Full composer differs from Ymir")
    print("PASS: six actions and the four-entry composer match Ymir")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
