#!/usr/bin/env python3
"""Validate the PC 3.4 native creature bitmap references used for Modern models."""

import argparse
import json
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
HEADER = ROOT / "include/dm1_v1_creature_render_pc34_compat.h"
SOURCE = ROOT / "src/dm1/dm1_v1_creature_render_pc34_compat.c"
INVENTORY = ROOT / "docs/dm1-creature-reference-inventory.json"
POSES = ("front", "side", "back", "attack")


def parse_sources(header: str, source: str) -> dict:
    """Read the same PC 3.4 roster and G0219 entries used by the renderer."""
    enum = re.search(
        r"enum\s*\{\s*(DM1_CREATURE_GIANT_SCORPION\s*=\s*0,.*?)"
        r"DM1_CREATURE_TYPE_COUNT\s*/\*\s*C027\s*=\s*27\s*\*/\s*\}",
        header, re.S)
    if not enum:
        raise ValueError("Missing or changed creature enum")
    names = re.findall(r"\bDM1_CREATURE_([A-Z_]+)(?:\s*=\s*0)?\s*,", enum[1])
    if len(names) != 27 or len(set(names)) != 27:
        raise ValueError("Expected 27 unique creature IDs")
    constants = {}
    for key in ("SIDE", "BACK", "ATTACK"):
        match = re.search(r"#define\s+DM1_GI_MASK_" + key + r"\s+(0x[0-9A-Fa-f]+)u?", header)
        if not match:
            raise ValueError(f"Missing {key} mask")
        constants[key] = int(match[1], 16)
    if constants != {"SIDE": 8, "BACK": 16, "ATTACK": 32}:
        raise ValueError("Unexpected native pose flags")
    first = re.search(r"#define\s+DM1_GRAPHIC_FIRST_CREATURE\s+(\d+)", header)
    table = re.search(r"s_aspects\[27\]\s*=\s*\{(.*?)\n\};", source, re.S)
    if not first or not table:
        raise ValueError("Missing PC 3.4 aspect table or first graphic")
    rows = re.findall(
        r"\{\s*(\d+)\s*,\s*\d+\s*,\s*0x[\da-fA-F]+\s*,"
        r"\s*0x[\da-fA-F]+\s*,\s*(0x[\da-fA-F]+)\s*\}", table[1])
    if len(rows) != len(names):
        raise ValueError("Aspect table and creature enum lengths differ")
    creatures = []
    previous_end = -1
    for creature_id, (name, (relative, info)) in enumerate(zip(names, rows)):
        relative, info = int(relative), int(info, 16)
        if relative <= previous_end:
            raise ValueError(f"Overlapping native graphic ranges at {name}")
        front = int(first[1]) + relative
        next_offset = 1
        poses = {"front": {"graphic_id": front, "source": "native"}}
        for pose in POSES[1:]:
            present = bool(info & constants[pose.upper()])
            poses[pose] = {
                "graphic_id": front + next_offset if present else front,
                "source": "native" if present else "front_reused",
            }
            if present:
                next_offset += 1
        previous_end = relative + next_offset - 1
        creatures.append({"id": creature_id, "symbol": "DM1_CREATURE_" + name,
                          "poses": poses})
    return {"edition": "DM1 PC 3.4 I34E", "creatures": creatures}


def serialize(inventory: dict) -> str:
    return json.dumps(inventory, indent=2, ensure_ascii=True) + "\n"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--check", action="store_true", help="Check the committed inventory (default)")
    mode.add_argument("--write", action="store_true", help="Regenerate the inventory from source")
    args = parser.parse_args()
    try:
        inventory = parse_sources(HEADER.read_text(), SOURCE.read_text())
        expected = serialize(inventory)
        if args.write:
            INVENTORY.write_text(expected)
        elif not INVENTORY.exists() or INVENTORY.read_text() != expected:
            raise ValueError("Inventory differs from the native source; review before regenerating")
    except (OSError, ValueError) as error:
        print(error, file=sys.stderr)
        return 1
    print(f"Validated {len(inventory['creatures'])} creatures and 108 pose references")
    return 0


if __name__ == "__main__":
    sys.exit(main())
