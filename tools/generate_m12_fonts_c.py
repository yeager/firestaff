#!/usr/bin/env python3
"""Embed the launcher's open-source typefaces at build time."""

import argparse
import hashlib
from pathlib import Path


FONTS = (
    ("AlegreyaSans-Medium.ttf", "g_m12FontText",
     "36eac3d13400eb5776453052d5c4b86fb8c2dab99b0087d88d9bc171f0696c03"),
    ("AlegreyaSans-Bold.ttf", "g_m12FontStrong",
     "76d5844551d11890a70d4633b6850383783e91881c1a09e980a3ed9f00c26cad"),
    ("AlegreyaSC-Bold.ttf", "g_m12FontTitle",
     "3e774f774fd27886306578343d9578f65c9ba7c27829401163cf7d7e136417b9"),
)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input-dir", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()

    lines = ['#include "menu_text_m12.h"', ""]
    for name, symbol, expected_sha256 in FONTS:
        data = (args.input_dir / name).read_bytes()
        digest = hashlib.sha256(data).hexdigest()
        if digest != expected_sha256:
            raise ValueError(f"{name} checksum mismatch: {digest}")
        lines.append(f"const unsigned int {symbol}Size = {len(data)}U;")
        lines.append(f"const unsigned char {symbol}[] = {{")
        for offset in range(0, len(data), 24):
            lines.append("    " + ", ".join(map(str, data[offset:offset + 24])) + ",")
        lines.extend(["};", ""])
    output = "\n".join(lines).encode("ascii")
    args.output.parent.mkdir(parents=True, exist_ok=True)
    if not args.output.exists() or args.output.read_bytes() != output:
        args.output.write_bytes(output)


if __name__ == "__main__":
    main()
