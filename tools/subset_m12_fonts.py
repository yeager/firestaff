#!/usr/bin/env python3
"""Cut a Google Fonts Alegreya file down to what the launcher draws.

Keeps Latin and Cyrillic, and makes the lining figures the normal ones, so that
"V2.1" and "1987" stand as tall as the capitals around them.

    python3 tools/subset_m12_fonts.py AlegreyaSans-Medium.ttf assets/fonts/AlegreyaSans-Medium.ttf

Needs fonttools. The build does not run this; it embeds the files in
assets/fonts as they are.
"""
import sys

from fontTools import subset
from fontTools.ttLib import TTFont

CHARACTERS = (
    "U+0020-007E,U+00A0-017F,U+0218-021B,U+0400-045F,U+0490-0491,U+1E9E,"
    "U+2013-2014,U+2018-201E,U+2022,U+2026,U+2190-2193"
)


def main() -> int:
    if len(sys.argv) != 3:
        print(__doc__, file=sys.stderr)
        return 2
    font = TTFont(sys.argv[1], recalcTimestamp=False)
    for table in font["cmap"].tables:
        for digit in range(0x30, 0x3A):
            lining = table.cmap.get(digit, "") + ".lf"
            if lining in font.getGlyphSet():
                table.cmap[digit] = lining
    options = subset.Options()
    options.layout_features = ["kern", "mark", "ccmp", "locl"]
    options.hinting = False
    options.name_IDs = ["*"]
    cutter = subset.Subsetter(options)
    cutter.populate(unicodes=subset.parse_unicodes(CHARACTERS))
    cutter.subset(font)
    font.save(sys.argv[2])
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
