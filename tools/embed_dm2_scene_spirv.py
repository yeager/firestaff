#!/usr/bin/env python3
"""Embed compiled DM2 V2 shaders for the optional runtime GPU preview."""

import pathlib
import sys


def array(name: str, data: bytes) -> str:
    lines = []
    for offset in range(0, len(data), 12):
        values = ", ".join(f"0x{value:02x}" for value in data[offset : offset + 12])
        lines.append(f"    {values},")
    return f"static const unsigned char {name}[] = {{\n" + "\n".join(lines) + "\n};\n"


def main() -> int:
    if len(sys.argv) not in (4, 5):
        return 2
    output, vertex, fragment = map(pathlib.Path, sys.argv[1:4])
    prefix = sys.argv[4] if len(sys.argv) == 5 else "dm2_v2_scene"
    if not prefix.isidentifier():
        return 2
    vertex_bytes = vertex.read_bytes()
    fragment_bytes = fragment.read_bytes()
    if not vertex_bytes or not fragment_bytes:
        return 1
    output.write_text(
        "/* Generated from the optional DM2 V2 shaders. */\n"
        + array(f"{prefix}_vertex_spirv", vertex_bytes)
        + array(f"{prefix}_fragment_spirv", fragment_bytes),
        encoding="ascii",
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
