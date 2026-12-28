#!/usr/bin/env python3
"""Compare literal native startup byte guards with authenticated Track 02 media.

This checks inline literal guards in the regional startup headers. Runtime stack
and mapper conditions and guards expressed as hashes remain runtime checks.
"""
import argparse
import hashlib
from pathlib import Path
import re
import sys

TRACKS = {
    "jp": (0x81800, "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb"),
    "us": (0x82000, "f0474eae8f7c660b94dba7053b2a8e32b7c41330d7e7d3f255b113489731f565"),
}
GUARD = re.compile(
    r'(?:gr_code|lus_c12c_bytes)\(b,\s*(0x[0-9a-f]+)u?,\s*'
    r'\(const uint8_t\[\]\)\{([^}]+)\}', re.I
)


def track_bytes(path, region):
    base, digest = TRACKS[region]
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f"{region}: Track 02 SHA-256 mismatch")
    return base, data


def source_bytes(base, raw, address, count):
    if not 0x4000 <= address < 0xe000 or address + count > ((address >> 13) + 1) * 8192:
        raise ValueError(f"unsupported source range ${address:04X}")
    # The checked startup windows use banks $68, $70 and $69 respectively.
    bank = 0x68 if address < 0xa000 else 0x70 if address < 0xc000 else 0x69
    offset = base + (bank - 0x68) * 8192 + (address & 8191)
    return bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                 for i in range(offset, offset + count))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--jp", type=Path)
    parser.add_argument("--us", type=Path)
    args = parser.parse_args()
    if not (args.jp or args.us):
        parser.error("provide at least one original Track 02 file")
    root = Path(__file__).resolve().parents[1] / "include"
    errors = 0
    for region in ("jp", "us"):
        path = getattr(args, region)
        if path is None:
            continue
        try:
            base, raw = track_bytes(path, region)
            files = sorted(root.glob(f"theron_v1_startup_low_{region}_scene*.h"))
            if region == "us":
                files += sorted(root.glob("theron_v1_startup_low_us_bacd.h"))
                files += sorted(root.glob("theron_v1_startup_low_us_4b33.h"))
            count = 0
            for file in files:
                for match in GUARD.finditer(file.read_text()):
                    address = int(match[1], 16)
                    values = [part.strip().rstrip("uU") for part in match[2].split(",")]
                    try:
                        expected = bytes(int(value, 0) for value in values if value)
                    except ValueError:
                        continue
                    if address < 0x4000:
                        continue
                    actual = source_bytes(base, raw, address, len(expected))
                    count += 1
                    if expected != actual:
                        line = file.read_text().count("\n", 0, match.start()) + 1
                        print(f"{file.name}:{line}: source mismatch at ${address:04X}", file=sys.stderr)
                        errors += 1
            if not count:
                raise ValueError(f"{region}: no literal guards found")
            print(f"{region}: checked {count} literal guards")
        except (OSError, ValueError, IndexError) as exc:
            print(exc, file=sys.stderr)
            errors += 1
    return bool(errors)


if __name__ == "__main__":
    sys.exit(main())
