"""Check the original coordinate lookup instruction spans."""
import hashlib
import os
import sys

sources = (
    ("FIRESTAFF_THERON_TRACK02_JP_RAW", "b7afb338ad31be1025b53f9aff12d73a",
     0x81800, 0x4fc2, "32f3b7672ce2fb5e4276a95066d1b22d644cc939d4ee28973b9dfdf6fb5a8788"),
    ("FIRESTAFF_THERON_TRACK02_RAW", "f23601102138f87c33025877767ebf76",
     0x82000, 0x4fc7, "26b6859f09331c7beb709b1f61055ab53ca781edfdf80d144806bd2e200108c0"),
)

def main():
    checked = 0
    for env, md5, base, address, sha in sources:
        path = os.environ.get(env)
        if not path:
            continue
        with open(path, "rb") as f:
            raw = f.read()
        if hashlib.md5(raw).hexdigest() != md5:
            raise ValueError(f"{env}: unexpected Track 02 identity")
        offset = base + address - 0x4000
        code = bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                     for i in range(offset, offset + 0xa0))
        if hashlib.sha256(code).hexdigest() != sha:
            raise ValueError(f"{env}: unexpected coordinate lookup")
        assert bytes.fromhex("b1 14 29 10") in code
        assert bytes.fromhex("e6 ba d0 02 e6 bb") in code
        assert bytes.fromhex("86 36 84 37 60") in code
        checked += 1
        print(f"PASS: {env}")
    return 0 if checked else 77

if __name__ == "__main__":
    sys.exit(main())
