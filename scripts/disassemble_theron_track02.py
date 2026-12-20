#!/usr/bin/env python3
"""Disassemble a bounded, authenticated Theron Track 02 stage-two bank window."""

import argparse
import hashlib
from pathlib import Path
import subprocess
import sys
import tempfile


# Stage-two source offsets use the same user-sector coordinates as
# scene_media_copy_user and the startup source tests.
VARIANTS = {
    "b7afb338ad31be1025b53f9aff12d73a": ("jp", 0x81800),
    "f23601102138f87c33025877767ebf76": ("us", 0x82000),
    "62a39bbf43415c9739c41c2481080a49": ("jp", 0x81800),
    "ceb02343868f80cec899e9b239aff2da": ("us", 0x82000),
}
ISO_PREGAP = {"62a39bbf43415c9739c41c2481080a49": 224,
              "ceb02343868f80cec899e9b239aff2da": 225}
RAW_SECTOR = 2352
USER_SECTOR = 2048
USER_OFFSET = 16
BANK_BYTES = 8192
FIRST_BANK = 0x68
LAST_BANK = 0x87


def number(value):
    return int(value, 0)


def identify(track):
    digest = hashlib.md5()
    with track.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    identity = digest.hexdigest()
    if identity not in VARIANTS:
        raise ValueError(f"unrecognized original Track 02 MD5 {identity}")
    region, base = VARIANTS[identity]
    return region, base, identity


def read_window(track, base, bank, address, length, identity=None):
    """Read logical bytes from authenticated MODE1/2352 or 2048-byte ISO data."""
    if not FIRST_BANK <= bank <= LAST_BANK:
        raise ValueError("bank must be in $68..$87")
    if not 0 <= address <= 0xffff or not 1 <= length <= BANK_BYTES:
        raise ValueError("invalid address or length")
    offset = address & (BANK_BYTES - 1)
    if length > BANK_BYTES - offset:
        raise ValueError("window crosses an 8 KiB bank boundary")
    user = base + (bank - FIRST_BANK) * BANK_BYTES + offset
    if identity in ISO_PREGAP:
        user -= ISO_PREGAP[identity] * USER_SECTOR
        if user < 0:
            raise ValueError("window precedes the ISO data track")
        with track.open("rb") as stream:
            stream.seek(user)
            result = stream.read(length)
        if len(result) != length:
            raise ValueError("window exceeds the original track")
        return result
    result = bytearray()
    with track.open("rb") as stream:
        while len(result) < length:
            sector, within = divmod(user, USER_SECTOR)
            count = min(length - len(result), USER_SECTOR - within)
            stream.seek(sector * RAW_SECTOR + USER_OFFSET + within)
            chunk = stream.read(count)
            if len(chunk) != count:
                raise ValueError("window exceeds the original track")
            result.extend(chunk)
            user += count
    return bytes(result)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("track", type=Path, help="original JP or US Track 02 BIN or ISO")
    parser.add_argument("--bank", type=number, required=True, help="CD RAM bank, e.g. 0x6a")
    parser.add_argument("--address", type=number, required=True, help="logical start, e.g. 0xce0c")
    parser.add_argument("--length", type=number, required=True, help="bytes to disassemble")
    parser.add_argument("--scratch-dir", type=Path, required=True,
                        help="existing private directory for a temporary source window")
    parser.add_argument("--da65", default="da65", help="cc65 da65 executable")
    args = parser.parse_args()
    try:
        if not args.scratch_dir.is_dir():
            raise ValueError("scratch directory does not exist")
        region, base, identity = identify(args.track)
        window = read_window(args.track, base, args.bank, args.address, args.length, identity)
        print(f"; Theron {region} Track 02 MD5 {identity}, bank ${args.bank:02X}, "
              f"logical ${args.address:04X}, {len(window)} bytes", flush=True)
        # da65 requires a seekable input. Close it before launching the
        # subprocess so Windows can reopen the private temporary file.
        with tempfile.TemporaryDirectory(dir=args.scratch_dir,
                                         prefix="theron-disasm-") as directory:
            temporary = Path(directory) / "window.bin"
            temporary.write_bytes(window)
            result = subprocess.run(
                [args.da65, "--cpu", "huc6280", "-S", hex(args.address), str(temporary)],
                check=False)
        return result.returncode
    except (OSError, ValueError) as error:
        print(f"disassembly failed: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
