#!/usr/bin/env python3
"""Verify original Theron tracks using pcrecomp's BIN-to-ISO converter."""

import argparse
import hashlib
from pathlib import Path
import subprocess
import tempfile


VARIANTS = {
    "jp": ("b7afb338ad31be1025b53f9aff12d73a", 224, "62a39bbf43415c9739c41c2481080a49"),
    "us": ("f23601102138f87c33025877767ebf76", 225, "ceb02343868f80cec899e9b239aff2da"),
}
SECTOR_BYTES = 2048


def digest(path, algorithm, offset=0):
    result = hashlib.new(algorithm)
    with path.open("rb") as stream:
        stream.seek(offset)
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            result.update(chunk)
    return result.hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pcrecomp", type=Path, required=True, help="pcrecomp checkout")
    parser.add_argument("--jp", type=Path, help="original JP Track 02 BIN")
    parser.add_argument("--us", type=Path, help="original US Track 02 BIN")
    args = parser.parse_args()
    if not (args.jp or args.us):
        parser.error("provide at least one original track")
    converter = args.pcrecomp / "tools/assets/bin2iso.js"
    if not converter.is_file():
        parser.error(f"converter not found: {converter}")
    with tempfile.TemporaryDirectory(prefix="theron-pcrecomp-") as temporary:
        for region in VARIANTS:
            track = getattr(args, region)
            if track is None:
                continue
            raw_md5, pregap, iso_md5 = VARIANTS[region]
            if digest(track, "md5") != raw_md5:
                raise SystemExit(f"{region}: unrecognized original Track 02")
            output = Path(temporary) / f"{region}.iso"
            subprocess.run(["node", str(converter), str(track), str(output)],
                           check=True, stdout=subprocess.DEVNULL)
            offset = pregap * SECTOR_BYTES
            if digest(output, "md5", offset) != iso_md5:
                raise SystemExit(f"{region}: projected ISO does not match the known original")
            print(f"{region}: original={raw_md5} pregap_sectors={pregap} iso={iso_md5}")
            output.unlink()


if __name__ == "__main__":
    main()
