#!/usr/bin/env python3
"""Create a private test directory using verified retail resource files."""

import argparse
import hashlib
from pathlib import Path


JAPANESE = {
    "DM.BIN": "e88d60859f65f08fa622e1992b02280f",
    "TITLE.BIN": "693e0f451da462072ff39dfec553c544",
    "RLOWFIX.BIN": "bb650a4e6f7b6374ba8aa86a61f8f523",
}
SHARED_HUD = {
    "STABG.BIN": "e77d4dd48dd280ec299cfc8ee8851114",
    "FACE.BIN": "bd9ca16ea68043984e2804067b6cd66f",
}


def verify(path, expected):
    if not path.is_file() or hashlib.md5(path.read_bytes()).hexdigest() != expected:
        raise ValueError(f"Missing or noncanonical resource: {path}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("japanese", type=Path)
    parser.add_argument("hud_source", type=Path)
    parser.add_argument("output", type=Path, help="New directory for private test links")
    args = parser.parse_args()
    japanese = args.japanese.resolve()
    hud_source = args.hud_source.resolve()
    output = args.output.absolute()
    try:
        for name, digest in JAPANESE.items():
            verify(japanese / name, digest)
        hud = {}
        for name, digest in SHARED_HUD.items():
            source = japanese / name if (japanese / name).exists() else hud_source / name
            verify(source, digest)
            hud[name] = source
        files = {path.name: path for path in japanese.iterdir() if path.is_file()}
        files.update(hud)
        output.mkdir()
        for name, source in files.items():
            (output / name).symlink_to(source)
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
