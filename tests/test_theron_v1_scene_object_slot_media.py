#!/usr/bin/env python3
"""Check the bounded JP object-slot store on original media."""
import os
import subprocess
import sys


def main():
    checked = 0
    for kind in ("bin", "iso"):
        suffix = "RAW" if kind == "bin" else "ISO"
        path = os.environ.get(f"FIRESTAFF_THERON_TRACK02_JP_{suffix}")
        if path:
            command = [sys.argv[1], kind, path]
            trace = os.environ.get("FIRESTAFF_THERON_V1_SCENE_OBJECT_SLOT_TRACE")
            if kind == "bin" and trace:
                command.append(trace)
            subprocess.run(command, check=True)
            checked += 1
    return 0 if checked else 77


if __name__ == "__main__":
    sys.exit(main())
