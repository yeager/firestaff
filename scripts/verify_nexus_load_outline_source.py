#!/usr/bin/env python3
"""Check the Japanese retail menu callers' immediate outline colour index."""

import argparse
import hashlib
from pathlib import Path


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dm_bin", type=Path)
    args = parser.parse_args()
    data = args.dm_bin.read_bytes()
    if hashlib.sha256(data).hexdigest() != (
        "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124"
    ):
        raise ValueError("Expected authenticated Japanese retail DM.BIN")
    # Ghidra FUN_06032162 and FUN_0603242c call the outline writer with
    # argument 2 = 0xffffff83. SH-2 MOV #0x83,R5 sign-extends the byte.
    for function, instruction in ((0x06032162, 0x060321DA),
                                  (0x0603242C, 0x060325FA)):
        offset = instruction - 0x06010000
        if data[offset:offset + 2] != bytes.fromhex("e583"):
            raise ValueError(f"Unexpected instruction at {instruction:#x}")
        print(f"{function:#010x}: outline index 0x83 at {instruction:#010x}")


if __name__ == "__main__":
    main()
