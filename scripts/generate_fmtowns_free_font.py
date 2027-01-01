#!/usr/bin/env python3
"""Turn the public domain Shinonome 8x16 font into src/shared/fmtowns_free_font_ank.c.

Usage: generate_fmtowns_free_font.py shnm8x16r.pcf.gz > src/shared/fmtowns_free_font_ank.c

The input is the JIS X 0201 font (Latin letters and half-width kana) of the
Shinonome font set 0.9.11 by Yasuyuki Furukawa and the /efont/ Project (Debian
package xfonts-shinonome), which its authors gave to the public domain.
"""
import gzip
import sys

from generate_theron_jp_font import read_pcf


def main():
    glyph = read_pcf(gzip.open(sys.argv[1]).read())
    print("/* Made by scripts/generate_fmtowns_free_font.py from the Shinonome 8x16 font")
    print(" * 0.9.11 by Yasuyuki Furukawa and the /efont/ Project: public domain. */")
    print('#include "fmtowns_free_font.h"\n')
    print("/* JIS X 0201, 16 lines of eight pixels from the top. */")
    print("const uint8_t fmtowns_free_font_ank[256][16] = {")
    for code in range(256):
        print("{" + ",".join("%d" % (v >> 8) for v in (code >= 0x20 and glyph(0, code) or [0] * 16)) + "},")
    print("};")


if __name__ == "__main__":
    main()
