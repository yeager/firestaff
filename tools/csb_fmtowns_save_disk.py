#!/usr/bin/env python3
"""Wrap a local CSB save in an empty Tsugaru 1232 KB FM Towns disk image."""

import argparse
from pathlib import Path
import struct

SECTOR = 1024
DISK_SIZE = 1232 * SECTOR
FAT_OFFSETS = (1024, 3072)
FAT_SIZE = 2048
ROOT = 5120
DATA = 11264


def wrap_save(template: bytes, save: bytes) -> bytes:
    """Preserve the IPL4 sector and volume label of a blank Tsugaru image."""
    if len(template) != DISK_SIZE or template[:4] != b"IPL4":
        raise ValueError("Expected a 1232 KB IPL4 image")
    # Bytes per sector, sectors per cluster, reserved sectors, FAT count,
    # root entries, sectors, media byte, FAT sectors, sectors per track, heads.
    geometry = struct.unpack_from("<HBHBHHBHHH", template, 11)
    if geometry != (1024, 1, 1, 2, 192, 1232, 0xFE, 2, 8, 2):
        raise ValueError("Unexpected FM Towns disk geometry")
    for offset in FAT_OFFSETS:
        if template[offset:offset + 3] != b"\xfe\xff\xff" or any(
                template[offset + 3:offset + FAT_SIZE]):
            raise ValueError("Expected an empty FAT")
    if template[ROOT + 11] & 0x18 != 0x08:
        raise ValueError("Expected a volume label in the first root entry")
    if any(template[offset] != 0 for offset in range(ROOT + 32, DATA, 32)):
        raise ValueError("Expected an empty root directory")
    if not save or len(save) > DISK_SIZE - DATA:
        raise ValueError("Save does not fit the disk")

    image = bytearray(template)
    clusters = (len(save) + SECTOR - 1) // SECTOR
    for fat in FAT_OFFSETS:
        for cluster in range(2, 2 + clusters):
            value = cluster + 1 if cluster < 1 + clusters else 0xFFF
            pos = fat + cluster + cluster // 2
            old = int.from_bytes(image[pos:pos + 2], "little")
            word = (old & 0x000F) | (value << 4) if cluster & 1 else (old & 0xF000) | value
            image[pos:pos + 2] = word.to_bytes(2, "little")
    entry = bytearray(32)
    entry[:11] = b"CSBGAME DAT"
    entry[11] = 0x20
    # FAT date 1980-01-01. The game reads the file contents.
    struct.pack_into("<H", entry, 24, 0x21)
    struct.pack_into("<HI", entry, 26, 2, len(save))
    image[ROOT + 32:ROOT + 64] = entry
    image[DATA:DATA + len(save)] = save
    return bytes(image)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--template", type=Path, required=True,
                        help="Empty Tsugaru -GENFD image, size 1232")
    parser.add_argument("--save", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True,
                        help="New private disk image, must not already exist")
    args = parser.parse_args()
    try:
        image = wrap_save(args.template.read_bytes(), args.save.read_bytes())
        with args.output.open("xb") as output:
            output.write(image)
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
