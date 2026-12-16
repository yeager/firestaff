"""Verify the JP normalization instructions and the distinct US glyph path."""
import hashlib
import os
import sys

sources = (
    ("FIRESTAFF_THERON_TRACK02_JP_RAW", "b7afb338ad31be1025b53f9aff12d73a",
     0x81800, 0xA1A5, 0x64,
     "8f1a3b0a677857768314841a369fcd0184ef9572ac4fa35cdd80e48964425b7f"),
    ("FIRESTAFF_THERON_TRACK02_RAW", "f23601102138f87c33025877767ebf76",
     0x82000, 0xA111, 0x54,
     "e4e456504426e071ea27cb25c30210897a6739a915a8db22e5c27d3230b15401"),
)

def user_slice(raw, offset, length):
    return bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                 for i in range(offset, offset + length))

def main():
    checked = 0
    for env, md5, base, address, length, sha in sources:
        path = os.environ.get(env)
        if not path:
            continue
        with open(path, "rb") as f:
            raw = f.read()
        if hashlib.md5(raw).hexdigest() != md5:
            raise ValueError(f"{env}: unexpected Track 02 identity")
        offset = base + 9 * 8192 + (address & 8191)
        code = user_slice(raw, offset, length)
        if hashlib.sha256(code).hexdigest() != sha:
            raise ValueError(f"{env}: unexpected glyph instructions")
        if address == 0xA1A5:
            assert code[:7] == bytes.fromhex("ad 6f 5e f0 04 a0 10")
            assert code[9:17] == bytes.fromhex("62 a2 1f 1d 54 2f d0 06")
            assert code[-2:] == bytes.fromhex("84 a4")
        else:
            assert code[:5] == bytes.fromhex("a5 07 c9 0b d0")
        checked += 1
        print(f"PASS: {env}")
    return 0 if checked else 77

if __name__ == "__main__":
    sys.exit(main())
