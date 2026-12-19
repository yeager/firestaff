#!/usr/bin/env python3
"""Check the world cursor direction vectors in authenticated original media."""
import hashlib
import os
import sys

VARIANTS = (
    (True, "JP_ISO", "62a39bbf43415c9739c41c2481080a49"),
    (False, "US_RAW", "f23601102138f87c33025877767ebf76"),
)


def read_user(f, jp, address, count):
    if jp:
        f.seek(address - 224 * 2048)
        data = f.read(count)
    else:
        data = bytearray()
        while count:
            sector, offset = divmod(address, 2048)
            size = min(count, 2048 - offset)
            f.seek(sector * 2352 + 16 + offset)
            chunk = f.read(size)
            if len(chunk) != size:
                raise ValueError("truncated raw track")
            data.extend(chunk)
            address += size
            count -= size
    if len(data) == 0:
        raise ValueError("empty source window")
    return data


def signed(byte):
    return byte if byte < 128 else byte - 256


def check(path, md5, jp):
    with open(path, "rb") as f:
        digest = hashlib.md5()
        for block in iter(lambda: f.read(1024 * 1024), b""):
            digest.update(block)
        if digest.hexdigest() != md5:
            raise ValueError("original track digest mismatch")
        bank = (0x81800 if jp else 0x82000) + 3 * 8192
        # $4728/$472E: II plus direction takes the repeat route, while
        # $474E/$4754 masks ordinary button edges with $0D. The source
        # calls $CC4D on a changed masked value and saves it at $291D.
        irq = read_user(f, jp, (0x81800 if jp else 0x82000) +
                        ((0x4728 if jp else 0x472e) & 8191), 86)
        expected_irq = ("44d5a6e895aad1b4c1b79df43e311d5781701924d2e2074d21b86f1ea3df8560"
                        if jp else "a7a58c4ce04d8ff6ec4217d148eb94c1d4fc736aaf1225b3b73c2a56e3d956d2")
        if (hashlib.sha256(irq).hexdigest() != expected_irq or
            irq[0x29:0x2b] != bytes((0x29, 0x0d)) or
            irq[0x4a:0x4d] != bytes((0x20, 0x4d, 0xcc))):
            raise ValueError("unexpected source button edge dispatch")
        rows = read_user(f, jp, bank + ((0xd616 if jp else 0xd624) & 8191), 16)
        table = read_user(f, jp, bank + ((0xd626 if jp else 0xd634) & 8191), 128)
        # $D26B uses the high input nibble. $D2A0..$D2D5
        # adds two fixed-point pairs, with one of four phases.
        # These values are in units of 1/256 active-raster pixels.
        expected = {1: (0, -192), 2: (256, 0), 4: (0, 192), 8: (-256, 0),
                    3: (256, -192), 6: (256, 192),
                    9: (-256, -192), 12: (-256, 192)}
        for key, (dx, dy) in expected.items():
            row = rows[key]
            if row & 0x80:
                raise ValueError("direction unexpectedly disabled")
            for phase in range(4):
                index = 2 * (row + 8 * phase)
                x = signed(table[index + 1]) * 256 + table[index]
                y = signed(table[65 + index]) * 256 + table[64 + index]
                if (x, y) != (dx * (phase + 1), dy * (phase + 1)):
                    raise ValueError("unexpected source direction vector")


def main():
    paths = [os.environ.get("FIRESTAFF_THERON_TRACK02_" + name)
             for _, name, _ in VARIANTS]
    if not all(paths):
        return 77
    for path, (jp, _, md5) in zip(paths, VARIANTS):
        check(path, md5, jp)
    print("PASS: authenticated regional world cursor directions")
    return 0


if __name__ == "__main__":
    sys.exit(main())
