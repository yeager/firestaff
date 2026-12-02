#!/usr/bin/env python3
"""Bind the authentic JP raw Track 02 image to its retail ISO projection."""

from __future__ import annotations

import argparse
import hashlib
from pathlib import Path


RAW_MD5 = "b7afb338ad31be1025b53f9aff12d73a"
ISO_MD5 = "62a39bbf43415c9739c41c2481080a49"
RAW_SECTOR_BYTES = 2352
RAW_USER_DATA_OFFSET = 16
USER_DATA_BYTES = 2048
RAW_SECTOR_PREFIX = 224
ISO_SECTORS = 3221
RAW_SECTORS = RAW_SECTOR_PREFIX + ISO_SECTORS


def md5(path: Path) -> str:
    digest = hashlib.md5()
    with path.open("rb") as source:
        for chunk in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def verify(raw_path: Path, iso_path: Path) -> dict[str, int | str]:
    raw_size = RAW_SECTORS * RAW_SECTOR_BYTES
    iso_size = ISO_SECTORS * USER_DATA_BYTES
    if raw_path.stat().st_size != raw_size:
        raise ValueError("raw JP Track 02 size does not match the authenticated image")
    if iso_path.stat().st_size != iso_size:
        raise ValueError("JP Track 02 ISO size does not match the canonical projection")
    raw_md5 = md5(raw_path)
    if raw_md5 != RAW_MD5:
        raise ValueError("raw Track 02 is not the authenticated JP image")
    iso_md5 = md5(iso_path)
    if iso_md5 != ISO_MD5:
        raise ValueError("ISO is not the canonical authenticated JP projection")

    with raw_path.open("rb") as raw, iso_path.open("rb") as iso:
        raw.seek(RAW_SECTOR_PREFIX * RAW_SECTOR_BYTES)
        for sector in range(ISO_SECTORS):
            raw_record = raw.read(RAW_SECTOR_BYTES)
            iso_payload = iso.read(USER_DATA_BYTES)
            if len(raw_record) != RAW_SECTOR_BYTES or len(iso_payload) != USER_DATA_BYTES:
                raise ValueError(f"short read while comparing sector {sector}")
            raw_payload = raw_record[
                RAW_USER_DATA_OFFSET : RAW_USER_DATA_OFFSET + USER_DATA_BYTES
            ]
            if raw_payload != iso_payload:
                raise ValueError(
                    f"ISO sector {sector} differs from raw sector "
                    f"{RAW_SECTOR_PREFIX + sector} user data"
                )

    return {
        "raw_md5": raw_md5,
        "iso_md5": iso_md5,
        "raw_sectors": RAW_SECTORS,
        "iso_sectors": ISO_SECTORS,
        "raw_sector_prefix": RAW_SECTOR_PREFIX,
        "user_data_offset": RAW_USER_DATA_OFFSET,
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("raw_track02", type=Path)
    parser.add_argument("iso_track02", type=Path)
    args = parser.parse_args()
    try:
        receipt = verify(args.raw_track02, args.iso_track02)
    except (OSError, ValueError) as error:
        print(f"FAIL: {error}")
        return 1
    print(
        "PASS: authentic JP raw/ISO projection "
        f"raw_md5={receipt['raw_md5']} iso_md5={receipt['iso_md5']} "
        f"raw_sectors={receipt['raw_sectors']} iso_sectors={receipt['iso_sectors']} "
        f"raw_prefix={receipt['raw_sector_prefix']} "
        f"user_data_offset={receipt['user_data_offset']}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
