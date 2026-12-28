#!/usr/bin/env python3
"""Check the private FM Towns save wrapper with synthetic disk data."""

from pathlib import Path
import struct
import sys
import unittest

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import csb_fmtowns_save_disk as disk


def blank_image():
    image = bytearray(disk.DISK_SIZE)
    image[:4] = b"IPL4"
    struct.pack_into("<HBHBHHBHHH", image, 11, 1024, 1, 1, 2, 192, 1232, 0xFE, 2, 8, 2)
    for fat in disk.FAT_OFFSETS:
        image[fat:fat + 3] = b"\xfe\xff\xff"
    image[disk.ROOT:disk.ROOT + 12] = b"TEST       " + bytes([0x08])
    return image


def fat_entry(image, fat, cluster):
    offset = fat + cluster + cluster // 2
    word = int.from_bytes(image[offset:offset + 2], "little")
    return word >> 4 if cluster & 1 else word & 0xFFF


class SaveDiskTest(unittest.TestCase):
    def test_round_trip_and_fat_boundaries(self):
        template = blank_image()
        save = bytes(range(256)) * 13 + b"end"
        result = disk.wrap_save(template, save)
        self.assertEqual(template[disk.ROOT + 32], 0)
        self.assertEqual(result[:disk.SECTOR], template[:disk.SECTOR])
        self.assertEqual(result[disk.ROOT + 32:disk.ROOT + 43], b"CSBGAME DAT")
        self.assertEqual(struct.unpack_from("<HI", result, disk.ROOT + 32 + 26), (2, len(save)))
        self.assertEqual(result[disk.DATA:disk.DATA + len(save)], save)
        for fat in disk.FAT_OFFSETS:
            self.assertEqual([fat_entry(result, fat, i) for i in range(2, 6)],
                             [3, 4, 5, 0xFFF])

    def test_rejects_nonblank_or_incompatible_images(self):
        for offset in (0, 11, disk.FAT_OFFSETS[0] + 4, disk.ROOT + 32):
            image = blank_image()
            image[offset] ^= 1
            with self.assertRaises(ValueError):
                disk.wrap_save(image, b"save")
        with self.assertRaises(ValueError):
            disk.wrap_save(blank_image(), b"")
        with self.assertRaises(ValueError):
            disk.wrap_save(blank_image(), bytes(disk.DISK_SIZE - disk.DATA + 1))



if __name__ == "__main__":
    unittest.main()
