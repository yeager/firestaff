#!/usr/bin/env python3
"""Verify static JP Track 02 reader-target candidates in authentic media."""

from __future__ import annotations

import argparse
import hashlib
import sys
from pathlib import Path


RAW_SIZE = 8_102_640
RAW_MD5 = "b7afb338ad31be1025b53f9aff12d73a"
RAW_SHA256 = "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb"
RAW_SECTOR_SIZE = 2_352
RAW_TRACK_PREFIX_SECTORS = 224
RAW_USER_DATA_OFFSET = 16
TRACK02_START_LBA = 3_590
TRACK02_INDEX1_OFFSET = RAW_TRACK_PREFIX_SECTORS * RAW_SECTOR_SIZE
ISO_SECTOR_SIZE = 2_048
ISO_SECTOR_COUNT = 3_221
ISO_MD5 = "62a39bbf43415c9739c41c2481080a49"
COPY_STRIDE = 0x40000
COPY_COUNT = 7

C5AE_BASE = 0x1DDAE
C5AE_WINDOWS = (
    bytes.fromhex("a640a441205c5df014"),
    bytes.fromhex("a640a441205f5df014"),
)
C5DC_BASE = 0x1DDDC
C5DC_WINDOW = bytes.fromhex("a640a4412060c180072034c7a5b08544")
C160_BASE = 0x1D960
C160_WINDOWS = (
    bytes.fromhex("44ec4c4a5d44e720bb5d60"),
    bytes.fromhex("44ec4c4d5d44e720be5d60"),
)


def authenticate_and_project(raw_path: Path) -> bytes:
    raw = raw_path.read_bytes()
    if len(raw) != RAW_SIZE:
        raise ValueError(f"raw JP Track 02 size mismatch: {len(raw)}")
    if hashlib.md5(raw).hexdigest() != RAW_MD5:
        raise ValueError("input is not the authenticated JP Rev. 1 Track 02 BIN")
    if hashlib.sha256(raw).hexdigest() != RAW_SHA256:
        raise ValueError("JP Rev. 1 Track 02 SHA-256 mismatch")

    first_sector = RAW_TRACK_PREFIX_SECTORS
    projected = b"".join(
        raw[
            (first_sector + sector) * RAW_SECTOR_SIZE + RAW_USER_DATA_OFFSET :
            (first_sector + sector) * RAW_SECTOR_SIZE
            + RAW_USER_DATA_OFFSET
            + ISO_SECTOR_SIZE
        ]
        for sector in range(ISO_SECTOR_COUNT)
    )
    if len(projected) != ISO_SECTOR_COUNT * ISO_SECTOR_SIZE:
        raise ValueError("projected JP Track 02 has the wrong size")
    if hashlib.md5(projected).hexdigest() != ISO_MD5:
        raise ValueError("raw BIN does not produce the authenticated MODE1/2048 projection")
    return projected


def verify_window(data: bytes, offset: int, expected: bytes, label: str) -> None:
    actual = data[offset : offset + len(expected)]
    if actual != expected:
        raise ValueError(
            f"{label} mismatch at projection offset 0x{offset:x}: "
            f"expected {expected.hex()}, found {actual.hex()}"
        )


def source_location(
    projection_offset: int, track02_start_lba: int = TRACK02_START_LBA
) -> tuple[int, int]:
    """Return the supplied CUE's candidate LBA and raw-file byte offset."""
    sector, payload_offset = divmod(projection_offset, ISO_SECTOR_SIZE)
    lba = track02_start_lba + sector
    raw_offset = (
        TRACK02_INDEX1_OFFSET
        + sector * RAW_SECTOR_SIZE
        + RAW_USER_DATA_OFFSET
        + payload_offset
    )
    return lba, raw_offset


def find_occurrences(data: bytes, needle: bytes) -> list[int]:
    offsets: list[int] = []
    start = 0
    while True:
        offset = data.find(needle, start)
        if offset < 0:
            return offsets
        offsets.append(offset)
        start = offset + 1


def verify_occurrences(
    data: bytes, needle: bytes, expected_offsets: list[int], label: str
) -> None:
    actual_offsets = find_occurrences(data, needle)
    if actual_offsets != expected_offsets:
        actual = ",".join(f"0x{offset:x}" for offset in actual_offsets)
        expected = ",".join(f"0x{offset:x}" for offset in expected_offsets)
        raise ValueError(
            f"{label} occurrence set mismatch: expected [{expected}], found [{actual}]"
        )


def verify(raw_path: Path, track02_start_lba: int = TRACK02_START_LBA) -> list[str]:
    projected = authenticate_and_project(raw_path)
    verified: list[str] = []

    c5ae_regular = [
        C5AE_BASE + copy * COPY_STRIDE for copy in range(COPY_COUNT - 1)
    ]
    c5ae_variant = [C5AE_BASE + (COPY_COUNT - 1) * COPY_STRIDE]
    c5dc_offsets = [
        C5DC_BASE + copy * COPY_STRIDE for copy in range(COPY_COUNT)
    ]
    c160_regular = [
        C160_BASE + copy * COPY_STRIDE for copy in range(COPY_COUNT - 1)
    ]
    c160_variant = [C160_BASE + (COPY_COUNT - 1) * COPY_STRIDE]
    verify_occurrences(projected, C5AE_WINDOWS[0], c5ae_regular, "$C5AE regular")
    verify_occurrences(projected, C5AE_WINDOWS[1], c5ae_variant, "$C5AE variant")
    verify_occurrences(projected, C5DC_WINDOW, c5dc_offsets, "$C5DC")
    verify_occurrences(projected, C160_WINDOWS[0], c160_regular, "$C160 regular")
    verify_occurrences(projected, C160_WINDOWS[1], c160_variant, "$C160 variant")

    for copy in range(COPY_COUNT):
        call_window = C5AE_WINDOWS[1 if copy == COPY_COUNT - 1 else 0]
        offset = C5AE_BASE + copy * COPY_STRIDE
        verify_window(projected, offset, call_window, f"$C5AE copy {copy}")
        verified.append(f"$C5AE copy {copy} at 0x{offset:x}")

        offset = C5DC_BASE + copy * COPY_STRIDE
        verify_window(projected, offset, C5DC_WINDOW, f"$C5DC copy {copy}")
        verified.append(f"$C5DC copy {copy} at 0x{offset:x}")

        target_window = C160_WINDOWS[1 if copy == COPY_COUNT - 1 else 0]
        offset = C160_BASE + copy * COPY_STRIDE
        verify_window(projected, offset, target_window, f"$C160 copy {copy}")
        verified.append(f"$C160 copy {copy} at 0x{offset:x}")

    return verified


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("jp_track02_raw_bin", type=Path)
    parser.add_argument(
        "--track02-start-lba",
        type=int,
        default=TRACK02_START_LBA,
        help="Track 02 INDEX 01 LBA from the matching CUE (default: legacy reference geometry)",
    )
    args = parser.parse_args()
    try:
        verified = verify(args.jp_track02_raw_bin, args.track02_start_lba)
    except (OSError, ValueError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1

    print(
        "PASS: authenticated JP Rev. 1 Track 02 projection; "
        "seven $C5AE/$C5DC/$C160 candidate windows verified"
    )
    print("$C5AE copies 0-5 call $5D5C; copy 6 calls $5D5F")
    print("$C5DC copies 0-6 call $C160; $C160 copy 6 has alternate targets")
    for row in verified:
        projection_offset = int(row.rsplit("0x", 1)[1], 16)
        lba, raw_offset = source_location(projection_offset, args.track02_start_lba)
        print(f"{row}; candidate LBA {lba}, raw file offset 0x{raw_offset:x}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
