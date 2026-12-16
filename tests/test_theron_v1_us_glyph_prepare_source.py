"""Check US glyph preparation code and original JP/US compact font bytes."""
import hashlib
import os
import sys
import subprocess

sources = (
    ("FIRESTAFF_THERON_TRACK02_JP_RAW", "b7afb338ad31be1025b53f9aff12d73a",
     0x81800, None),
    ("FIRESTAFF_THERON_TRACK02_RAW", "f23601102138f87c33025877767ebf76",
     0x82000, "16c19d2312ca549a3d893760d855fd8a566c045fb7f625414aeb6f1e8a1b0c24"),
)

def user_slice(raw, offset, length):
    return bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                 for i in range(offset, offset + length))

def main():
    binary = os.environ.get("FIRESTAFF_THERON_V1_US_GLYPH_TEST_BINARY")
    checked = 0
    for env, md5, base, code_sha in sources:
        path = os.environ.get(env)
        if not path:
            continue
        with open(path, "rb") as f:
            raw = f.read()
        if hashlib.md5(raw).hexdigest() != md5:
            raise ValueError(f"{env}: unexpected Track 02 identity")
        table = user_slice(raw, base + 12 * 8192, 720)
        if hashlib.sha256(table).hexdigest() != (
                "35a3a8c252fca59661fc5ead8443bb94b1181b347c2442ff8be120c82ac3ddaa"):
            raise ValueError(f"{env}: unexpected compact font")
        if code_sha:
            code = user_slice(raw, base + 9 * 8192 + 0x110, 0x64)
            if hashlib.sha256(code).hexdigest() != code_sha:
                raise ValueError(f"{env}: unexpected US glyph instructions")
            assert code[:3] == bytes.fromhex("48 a5 07")
            assert bytes.fromhex("a9 0c 20 f7 44") in code
            assert bytes.fromhex("62 99 03 2f b1 9b a6 9d f0") in code
            assert bytes.fromhex("4a 7e 03 2f 88 d0") in code
            assert bytes.fromhex("99 fd 2e c8 c0 06 d0 e5") in code
        if binary:
            subprocess.run([binary, path, md5], check=True)
        checked += 1
        print(f"PASS: {env}")
    return 0 if checked and binary else 77

if __name__ == "__main__":
    sys.exit(main())
