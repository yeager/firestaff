#!/usr/bin/env python3
"""Embed compiled DM2 scene shaders for the optional runtime GPU preview."""

import pathlib
import sys


def array(name: str, data: bytes) -> str:
    lines = []
    for offset in range(0, len(data), 12):
        values = ", ".join(f"0x{value:02x}" for value in data[offset : offset + 12])
        lines.append(f"    {values},")
    return f"static const unsigned char {name}[] = {{\n" + "\n".join(lines) + "\n};\n"


def main() -> int:
    if len(sys.argv) != 4:
        return 2
    output, vertex, fragment = map(pathlib.Path, sys.argv[1:])
    vertex_bytes = vertex.read_bytes()
    fragment_bytes = fragment.read_bytes()
    if not vertex_bytes or not fragment_bytes:
        return 1
    output.write_text(
        "/* Generated from the optional DM2 V2 scene shaders. */\n"
        + array("dm2_v2_scene_vertex_spirv", vertex_bytes)
        + array("dm2_v2_scene_fragment_spirv", fragment_bytes),
        encoding="ascii",
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
