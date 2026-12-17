#!/usr/bin/env python3
"""Verify the Japanese Load heading's source surface and FONT012 glyphs."""
import argparse
import csv
import hashlib
from pathlib import Path

from analyze_nexus_load_nbg0_menu_rows import MENU_BPK_SHA256
from analyze_nexus_vdp2_bitmap_source import menu_surfaces
from verify_nexus_bkr_label_raster import RLOWFIX_SHA256, VRAM_SHA256, checked


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--menu", type=Path, required=True)
    parser.add_argument("--rlowfix", type=Path, required=True)
    parser.add_argument("--capture", type=Path, required=True)
    args = parser.parse_args()
    menu = checked(args.menu, MENU_BPK_SHA256)
    font = checked(args.rlowfix, RLOWFIX_SHA256)
    vram = checked(args.capture / "vdp2-vram.bin", VRAM_SHA256)
    surface = dict(menu_surfaces(menu)[0])["MENU.BPK[59]"]
    if len(surface) != 96 * 18:
        raise ValueError("Unexpected heading background dimensions")
    background = {(27 + y) * 512 + 107 + x: surface[y * 96 + x]
                  for y in range(18) for x in range(96)}
    glyphs = {}
    for ordinal, index in enumerate((161, 0, 125, 83, 26, 76)):
        start = 0x1c2c + 36 + index * 36
        glyph = font[start:start + 36]
        if len(glyph) != 36:
            raise ValueError("Truncated FONT012 glyph")
        for y in range(12):
            for x in range(12):
                value = (glyph[y * 3 + x // 4] >> (6 - 2 * (x % 4))) & 3
                if value:
                    glyphs[(30 + y) * 512 + 111 + ordinal * 12 + x] = value

    sh2, bus, text = set(), set(), {}
    with (args.capture / "sh2-vdp2-write-trace.csv").open(newline="") as stream:
        for row in csv.DictReader(stream):
            if row["sh2"] != "master" or row["vdp1_frame"] != "536":
                continue
            pc = int(row["pc"], 16)
            address = int(row["address"], 16) - 0x5e00000
            values = int(row["value"], 16).to_bytes(int(row["width"]), "big")
            for offset, value in enumerate(values):
                dest = address + offset
                if (pc == 0x6023128 and "0x6029188" in row["caller_stack_targets"]
                        and background.get(dest, -1) == value):
                    sh2.add(dest)
                if 0x6022a00 <= pc < 0x6022e00 and dest in background:
                    text[dest] = value
    with (args.capture / "vdp2-memory-write-trace.csv").open(newline="") as stream:
        for row in csv.DictReader(stream):
            if row["memory"] != "VRAM" or row["vdp1_frame"] != "536":
                continue
            address = int(row["address"], 16)
            for offset, value in enumerate(int(row["value"], 16).to_bytes(
                    int(row["width"]), "big")):
                dest = address + offset
                if background.get(dest, -1) == value:
                    bus.add(dest)
    if sh2 != set(background) or bus != set(background) or text != glyphs:
        raise ValueError("Heading source differs from the retail writer trace")
    background.update(glyphs)
    if any(vram[offset] != value for offset, value in background.items()):
        raise ValueError("Heading differs from final VRAM")
    print(f"verified {len(background)} heading pixels and {len(glyphs)} glyph writes")


if __name__ == "__main__":
    main()
