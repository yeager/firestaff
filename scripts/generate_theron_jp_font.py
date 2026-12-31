#!/usr/bin/env python3
"""Turn the public domain Shinonome 16-dot font into src/theron/theron_jp_font_data.c.

Usage: generate_theron_jp_font.py shnmk16.pcf.gz > src/theron/theron_jp_font_data.c

The input is the JIS X 0208 font of the Shinonome font set 0.9.11 by Yasuyuki
Furukawa and the /efont/ Project (Debian package xfonts-shinonome), which its
authors gave to the public domain. Only the rows that Japanese games use are
kept: 1 to 7 (signs and letters) and 16 to 47 (the common kanji).
"""
import gzip
import struct
import sys

ROWS = list(range(1, 8)) + list(range(16, 48))


def read_pcf(data):
    if data[:4] != b"\1fcp":
        raise ValueError("not a PCF font")
    tables = {}
    for i in range(struct.unpack_from("<I", data, 4)[0]):
        kind, _, size, offset = struct.unpack_from("<4I", data, 8 + 16 * i)
        tables[kind] = data[offset:offset + size]

    def order(table):
        form = struct.unpack_from("<I", table)[0]
        return form, ">" if form & 4 else "<"

    metrics = tables[4]
    form, e = order(metrics)
    boxes = []
    if form & 0x100:
        for i in range(struct.unpack_from(e + "H", metrics, 4)[0]):
            left, right, _, ascent, descent = (b - 128 for b in metrics[6 + 5 * i:11 + 5 * i])
            boxes.append((left, right, ascent, descent))
    else:
        for i in range(struct.unpack_from(e + "I", metrics, 4)[0]):
            left, right, _, ascent, descent = struct.unpack_from(e + "5h", metrics, 8 + 12 * i)
            boxes.append((left, right, ascent, descent))
    bitmaps = tables[8]
    form, e = order(bitmaps)
    count = struct.unpack_from(e + "I", bitmaps, 4)[0]
    offsets = struct.unpack_from(e + "%dI" % count, bitmaps, 8)
    bits = bitmaps[8 + 4 * count + 16:]
    pad, unit = 1 << (form & 3), 1 << (form >> 4 & 3)
    codes = tables[32]
    _, e = order(codes)
    first2, last2, first1, last1, _ = struct.unpack_from(e + "5H", codes, 4)
    accel = tables[2]
    ascent = struct.unpack_from(order(accel)[1] + "i", accel, 12)[0]
    width = last2 - first2 + 1

    def glyph(row, cell):
        if not (first1 <= row <= last1 and first2 <= cell <= last2):
            return None
        at = struct.unpack_from(e + "H", codes, 14 + 2 * ((row - first1) * width + cell - first2))[0]
        if at == 0xffff:
            return None
        left, right, up, down = boxes[at]
        stride = (((right - left) + 7) // 8 + pad - 1) // pad * pad
        out = [0] * 16
        for y in range(up + down):
            line = bits[offsets[at] + y * stride:offsets[at] + (y + 1) * stride]
            if (form >> 2 & 1) != (form >> 3 & 1) and unit > 1:
                line = b"".join(line[i:i + unit][::-1] for i in range(0, stride, unit))
            for x in range(right - left):
                bit = line[x >> 3] >> (7 - (x & 7) if form & 8 else x & 7) & 1
                if bit and 0 <= ascent - up + y < 16 and 0 <= left + x < 16:
                    out[ascent - up + y] |= 0x8000 >> (left + x)
        return out

    return glyph


def main():
    glyph = read_pcf(gzip.open(sys.argv[1]).read())
    print("/* Made by scripts/generate_theron_jp_font.py from the Shinonome 16-dot font")
    print(" * 0.9.11 by Yasuyuki Furukawa and the /efont/ Project: public domain. */")
    print('#include "theron_jp_font.h"\n')
    print("/* JIS rows 1 to 7 and 16 to 47, 94 characters each, 16 lines from the top. */")
    print("const uint16_t theron_jp_font_data[THERON_JP_FONT_GLYPHS][16] = {")
    for row in ROWS:
        for cell in range(1, 95):
            print("{" + ",".join("%d" % v for v in (glyph(row + 32, cell + 32) or [0] * 16)) + "},")
    print("};")


if __name__ == "__main__":
    main()
