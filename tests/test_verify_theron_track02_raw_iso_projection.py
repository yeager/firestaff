#!/usr/bin/env python3
"""Exercise the raw-sector projection verifier's comparison and rejection paths."""

from __future__ import annotations

import hashlib
import importlib.util
import tempfile
from pathlib import Path


REPO = Path(__file__).resolve().parents[1]
VERIFIER = REPO / "scripts/verify_theron_track02_raw_iso_projection.py"


def load_verifier():
    spec = importlib.util.spec_from_file_location("raw_iso_projection", VERIFIER)
    if spec is None or spec.loader is None:
        raise AssertionError("could not load raw/ISO projection verifier")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def main() -> None:
    verifier = load_verifier()
    with tempfile.TemporaryDirectory(prefix="theron-raw-iso-projection-") as temp:
        root = Path(temp)
        raw_path = root / "raw.bin"
        iso_path = root / "track.iso"
        prefix = 2
        sector_count = 3
        raw_records = []
        iso_payloads = []
        for sector in range(prefix + sector_count):
            payload = bytes([sector]) * verifier.USER_DATA_BYTES
            record = (
                bytes([0xA5]) * verifier.RAW_USER_DATA_OFFSET
                + payload
                + bytes(
                    verifier.RAW_SECTOR_BYTES
                    - verifier.RAW_USER_DATA_OFFSET
                    - verifier.USER_DATA_BYTES
                )
            )
            raw_records.append(record)
            if sector >= prefix:
                iso_payloads.append(payload)
        raw_path.write_bytes(b"".join(raw_records))
        iso_path.write_bytes(b"".join(iso_payloads))

        verifier.RAW_MD5 = hashlib.md5(raw_path.read_bytes()).hexdigest()
        verifier.ISO_MD5 = hashlib.md5(iso_path.read_bytes()).hexdigest()
        verifier.RAW_SECTOR_PREFIX = prefix
        verifier.RAW_SECTORS = prefix + sector_count
        verifier.ISO_SECTORS = sector_count
        receipt = verifier.verify(raw_path, iso_path)
        assert receipt["raw_sectors"] == prefix + sector_count
        assert receipt["iso_sectors"] == sector_count

        altered = bytearray(iso_path.read_bytes())
        altered[verifier.USER_DATA_BYTES + 17] ^= 0x01
        iso_path.write_bytes(altered)
        verifier.ISO_MD5 = hashlib.md5(altered).hexdigest()
        try:
            verifier.verify(raw_path, iso_path)
        except ValueError as error:
            assert "differs from raw sector" in str(error)
        else:
            raise AssertionError("projection verifier accepted mismatched sector data")

    print("test_verify_theron_track02_raw_iso_projection: PASS")


if __name__ == "__main__":
    main()
