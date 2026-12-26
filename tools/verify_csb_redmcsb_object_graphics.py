#!/usr/bin/env python3
"""Verify the CSB object bitmap mapper against local ReDMCSB F31 tables."""

import argparse
from pathlib import Path
import re
import struct
import sys

MAPPER = (Path(__file__).resolve().parents[1] /
          "src/csb/csb_v1_viewport_f0115_first_object_pc34_compat.c")
FAMILIES = (("weapon", 23, 46), ("armour", 69, 58),
            ("junk", 127, 53), ("potion", 2, 21))


def table_body(text, declaration, occurrence=0):
    parts = text.split(declaration)
    if len(parts) <= occurrence + 1:
        raise ValueError(f"Missing table {declaration}")
    return parts[occurrence + 1].split("};", 1)[0]


def source_tables(directory):
    dungeon = (directory / "DUNGEON.C").read_text()
    view = (directory / "DUNVIEW.C").read_text()
    info = table_body(dungeon,
        "OBJECT_INFO G0237_as_Graphic559_ObjectInfo[180] = {")
    info = re.findall(r"\{\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(0x[\da-fA-F]+)\s*\}", info)
    # MEDIA720 includes F31E and F31J. It is the third G0209 definition.
    aspects = table_body(view,
        "OBJECT_ASPECT G0209_as_Graphic558_ObjectAspects[C085_OBJECT_ASPECT_COUNT] = {", 2)
    aspects = re.findall(r"\{\s*(\d+)\s*,\s*(\d+)\s*,\s*(0x[\da-fA-F]+|\d+)\s*,\s*(\d+)\s*\}", aspects)
    if len(info) != 180 or len(aspects) != 85:
        raise ValueError(f"Unexpected table sizes {len(info)}, {len(aspects)}")
    return ([tuple(int(x, 0) for x in row) for row in info],
            [tuple(int(x, 0) for x in row) for row in aspects])


def mapper_values(text, family):
    body = table_body(text, f"static const int {family}_graphics[")
    body = body.split("{", 1)[1]
    body = re.sub(r"/\*.*?\*/", "", body, flags=re.S)
    return list(map(int, re.findall(r"\d+", body)))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, required=True,
                        help="ReDMCSB Toolchains/Common/Source directory")
    parser.add_argument("--mapper", type=Path, default=MAPPER)
    parser.add_argument("--memory-dump", type=Path,
                        help="Optional local Tsugaru F31 memory dump")
    args = parser.parse_args()
    try:
        info, aspects = source_tables(args.source)
        mapper = args.mapper.read_text()
        errors = 0
        for family, start, count in FAMILIES:
            actual = mapper_values(mapper, family)
            if len(actual) != count:
                raise ValueError(f"{family}: expected {count} entries, got {len(actual)}")
            for subtype, graphic in enumerate(actual):
                aspect = info[start + subtype][1]
                expected = 498 + aspects[aspect][0]
                if graphic != expected:
                    print(f"{family}/{subtype}: {graphic}, expected {expected}")
                    errors += 1
        if args.memory_dump:
            memory = args.memory_dump.read_bytes()
            for name, fmt, rows in (("G0237", "<hBBH", info),
                                    ("G0209", "<BBBB", aspects)):
                packed = b"".join(struct.pack(fmt, *row) for row in rows)
                offset = memory.find(packed)
                if offset < 0:
                    print(f"{name}: complete table absent from memory dump")
                    errors += 1
                else:
                    print(f"{name}: {len(rows)} rows match at {offset:#x}")
        print(f"Checked {sum(n for _, _, n in FAMILIES)} F31 object mappings")
        return int(errors != 0)
    except (OSError, ValueError, IndexError, struct.error) as error:
        print(error, file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
