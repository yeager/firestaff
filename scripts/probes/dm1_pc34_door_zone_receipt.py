#!/usr/bin/env python3
"""Read-only PC34 C696/F0635 door-zone receipt; never writes game media."""

import hashlib
import os
import struct
import sys
import zipfile
import zlib

EXPECTED_SHA256 = "2c3aa836925c64c09402bafb03c645932bd03c4f003ad9a86542383b078ecf8e"
LAYOUT_OFFSET = 0x47A6F


def graphics_dat(archive):
    with zipfile.ZipFile(archive) as package:
        entry = next((item for item in package.infolist()
                      if item.filename.upper().replace("\\", "/").endswith("DATA/GRAPHICS.DAT")), None)
        if entry is None:
            raise ValueError("PC34 GRAPHICS.DAT is absent")
        # Original DOS archive has backslashes in the local header and forward
        # slashes in the central directory, which Python's ZipFile.read rejects.
        with open(archive, "rb") as stream:
            stream.seek(entry.header_offset)
            header = stream.read(30)
            if len(header) != 30 or struct.unpack_from("<I", header)[0] != 0x04034B50:
                raise ValueError("invalid local ZIP header")
            name_length, extra_length = struct.unpack_from("<HH", header, 26)
            stream.seek(name_length + extra_length, 1)
            payload = stream.read(entry.compress_size)
        if len(payload) != entry.compress_size:
            raise ValueError("truncated GRAPHICS.DAT")
        if entry.compress_type == zipfile.ZIP_STORED:
            data = payload
        elif entry.compress_type == zipfile.ZIP_DEFLATED:
            data = zlib.decompress(payload, -15)
        else:
            raise ValueError("unsupported ZIP compression")
        if len(data) != entry.file_size or hashlib.sha256(data).hexdigest() != EXPECTED_SHA256:
            raise ValueError("GRAPHICS.DAT is not authenticated PC34 English")
        return data


def layout_records(data):
    if struct.unpack_from("<H", data, LAYOUT_OFFSET)[0] != 0xFC0D:
        raise ValueError("missing C696 layout header")
    count = struct.unpack_from("<H", data, LAYOUT_OFFSET + 2)[0]
    if not 0 < count <= 256:
        raise ValueError("invalid C696 bank count")
    cursor = LAYOUT_OFFSET + 4 + 4 * count
    result = {}
    for bank in range(count):
        first, last = struct.unpack_from("<HH", data, LAYOUT_OFFSET + 4 + bank * 4)
        if last < first or cursor + (last - first + 1) * 8 > len(data):
            raise ValueError("invalid C696 bank")
        for zone in range(first, last + 1):
            if zone in result:
                raise ValueError("duplicate C696 zone")
            result[zone] = struct.unpack_from("<hhhh", data, cursor + (zone - first) * 8)
        cursor += (last - first + 1) * 8
    return result


def clipped_blit(records, zone, bitmap_width, bitmap_height, input_width=0, source_shift_x=0):
    """Bounded F0635 type 1/2/4 -> parent type 1/9 chain used by D3C.

    COORD.C F0635:2052-2412 anchors type 2 to its right edge and type 4
    to its bottom edge, intersects parent type-9 dimensions, and returns
    source offsets. DUNVIEW.C F0111:4307-4332 supplies half width and shifts
    the first split blit's source X; F0791:3394-3473 performs the final blit.
    """
    kind, parent, x, y = records[zone]
    if kind not in (1, 2, 4) or parent != 132:
        raise ValueError("unexpected D3C zone chain")
    if records[132] != (1, 126, 90, 29) or records[126] != (9, 4, 44, 40):
        raise ValueError("unexpected D3C parent geometry")
    if records[4] != (1, 3, 0, 0) or records[3] != (9, 0, 224, 136):
        raise ValueError("unexpected viewport root")
    width = input_width or bitmap_width
    left = 90 + x - (width - 1 if kind == 2 else 0)
    top = 29 + y - (bitmap_height - 1 if kind == 4 else 0)
    right = left + width
    bottom = top + bitmap_height
    clipped_left = max(left, 90, 0)
    clipped_top = max(top, 29, 0)
    clipped_right = min(right, 134, 224)
    clipped_bottom = min(bottom, 69, 136)
    if clipped_right <= clipped_left or clipped_bottom <= clipped_top:
        return None
    source_x = clipped_left - left + source_shift_x
    source_y = clipped_top - top
    clipped_width = clipped_right - clipped_left
    clipped_height = clipped_bottom - clipped_top
    if source_x + clipped_width > bitmap_width or source_y + clipped_height > bitmap_height:
        raise ValueError("F0635 output exceeds native bitmap")
    return clipped_left, clipped_top, clipped_width, clipped_height, source_x, source_y


def main():
    archive = os.environ.get("FIRESTAFF_DM1_PC34_ARCHIVE")
    if not archive:
        print("SKIP: FIRESTAFF_DM1_PC34_ARCHIVE is not set")
        return 0
    records = layout_records(graphics_dat(archive))
    # These are the exact record families compiled into the bounded GL
    # fixture. Reject an asset change before interpreting any geometry.
    families = (
        (3790, 138, (1, 138, 0, 1), (22, 44, 66), (12, 24, 36), (84, 72, 60),
         (1, 128, 64, 15), (9, 4, 96, 87)),
        (3760, 135, (1, 135, 0, 0), (16, 31, 46), (8, 16, 24), (56, 48, 40),
         (1, 127, 80, 24), (9, 4, 64, 59)),
        (3730, 132, (1, 132, 0, 1), (10, 20, 30), (6, 12, 18), (42, 36, 30),
         (1, 126, 90, 29), (9, 4, 44, 40)),
    )
    for base, parent, closed, vertical_y, first_x, second_x, parent_record, size_record in families:
        if records[base] != closed or records[parent] != parent_record or \
           records[parent_record[1]] != size_record:
            raise ValueError(f"C696 door family {base} parent changed")
        for state in range(3):
            if records[base + state + 1] != (4, parent, 0, vertical_y[state]) or \
               records[base + state + 4] != (2, parent, first_x[state], 0) or \
               records[base + state + 7] != (1, parent, second_x[state], 0):
                raise ValueError(f"C696 door family {base} state {state + 1} changed")
    expected = {
        1: ((90, 29, 7, 38, 15, 0), (132, 29, 2, 38, 22, 0)),
        2: ((90, 29, 13, 38, 9, 0), (126, 29, 8, 38, 22, 0)),
        3: ((90, 29, 19, 38, 3, 0), (120, 29, 14, 38, 22, 0)),
    }
    for state, pair in expected.items():
        first = clipped_blit(records, 3730 + state + 3, 44, 38, 22)
        second = clipped_blit(records, 3730 + state + 6, 44, 38, 22, 22)
        if (first, second) != pair:
            raise ValueError(f"D3C split state {state} changed: {(first, second)}")
        print(f"D3C split state {state}: left-half {first}; right-half {second}")
    for state, expected_height in ((1, 11), (2, 21), (3, 31)):
        vertical = clipped_blit(records, 3730 + state, 44, 38)
        if vertical != (90, 29, 44, expected_height, 0, 38 - expected_height):
            raise ValueError(f"D3C vertical state {state} changed: {vertical}")
        print(f"D3C vertical state {state}: {vertical}")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, zipfile.BadZipFile, zlib.error) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        sys.exit(1)
