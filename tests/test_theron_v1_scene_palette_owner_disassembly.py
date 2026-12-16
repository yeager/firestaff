#!/usr/bin/env python3
"""Verify palette ownership instruction spans in optional authentic Track 02 media."""
import hashlib
import os
import sys
from pathlib import Path

REGIONS = {
    "JP": (
        "FIRESTAFF_THERON_TRACK02_JP_RAW", 0x81800,
        {"b7afb338ad31be1025b53f9aff12d73a", "62a39bbf43415c9739c41c2481080a49"},
        [
            (0x6a, 0xc1d1, 19, "9b06f62a4da7a5577be00052b0856d7427cdc7327568555101f6149542d59fa6"),
            (0x6a, 0xc276, 21, "a9e3e24542f31b5f99243e9bec4d5ffada20e147f8bdd8504020d881857be7c0"),
            (0x6d, 0xd9b5, 0x4a, "cc7946384e2c3f94587e569d1139fc5a2ffa33204474171d25230e4eac787ffe"),
            (0x6d, 0xd9ff, 0x2d, "cdb5cd907f9a17fb1b4bac665397ec684bd956dc1bfe150728b0b7cf783692b9"),
            (0x68, 0x44e7, 10, "372aad14b78c94fd5de68e166e7fff05a8b908a508a72bdb872905b0e4b1adc1"),
            (0x68, 0x4159, 5, "d7cb076da75110e61ad6cba4bd3211e32090015662014617e42ba6507539b95a"),
        ],
    ),
    "US": (
        "FIRESTAFF_THERON_TRACK02_RAW", 0x82000,
        {"f23601102138f87c33025877767ebf76", "ceb02343868f80cec899e9b239aff2da"},
        [
            (0x6a, 0xc1d1, 19, "0b9e69b996b91a9652e42a5dc9a2c836422ba299f5bb9df3a997d37a028617dd"),
            (0x6a, 0xc276, 21, "37838dc2cc5bdd5ba78c6537caa99a0bc7a7d83608b8700f6c31eb60a3ebb1aa"),
            (0x6d, 0xd9f0, 0x4a, "41bf2e061bc8e2e8164ccbf35f1b4188cf8141c3b9c4ba1fb31fc38766f1d5a9"),
            (0x6d, 0xda3a, 0x2d, "f1375010c10f8c72b0d55592f8a988450056ce5fc985971e029660944f72a05c"),
            (0x68, 0x44ed, 10, "372aad14b78c94fd5de68e166e7fff05a8b908a508a72bdb872905b0e4b1adc1"),
            (0x68, 0x4159, 5, "de8f552e9510cf210137afd641ea3a35932577e63b936c468d40ff7fdc99faa3"),
        ],
    ),
}


def user_bytes(raw, offset, size):
    result = bytearray()
    while size:
        sector, within = divmod(offset, 2048)
        take = min(size, 2048 - within)
        start = sector * 2352 + 16 + within
        result.extend(raw[start:start + take])
        offset += take
        size -= take
    return bytes(result)


def main():
    ran = False
    for region, (env, base, identities, spans) in REGIONS.items():
        path = os.environ.get(env)
        if not path:
            continue
        ran = True
        raw = Path(path).read_bytes()
        digest = hashlib.md5(raw).hexdigest()
        if digest not in identities:
            raise SystemExit(f"{region}: unrecognized media identity {digest}")
        for bank, pc, length, expected in spans:
            offset = base + (bank - 0x68) * 8192 + (pc & 8191)
            if digest in {"62a39bbf43415c9739c41c2481080a49", "ceb02343868f80cec899e9b239aff2da"}:
                offset -= (224 if region == "JP" else 225) * 2048
                span = raw[offset:offset + length]
            else:
                span = user_bytes(raw, offset, length)
            actual = hashlib.sha256(span).hexdigest()
            if actual != expected:
                raise SystemExit(f"{region} {bank:02x}:{pc:04x}: {actual} != {expected}")
        print(f"{region}: authenticated {len(spans)} palette ownership spans")
    return 0 if ran else 77


if __name__ == "__main__":
    sys.exit(main())
