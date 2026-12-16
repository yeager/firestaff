#!/usr/bin/env python3
"""Check the JP source instructions and run the private-media palette test."""
import argparse
import hashlib
from pathlib import Path
import subprocess


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("format", choices=("iso", "bin", "us-iso", "us-bin"))
    parser.add_argument("media", type=Path)
    parser.add_argument("test", type=Path)
    args = parser.parse_args()
    data = args.media.read_bytes()
    expected = {"iso": "62a39bbf43415c9739c41c2481080a49",
                "bin": "b7afb338ad31be1025b53f9aff12d73a",
                "us-iso": "ceb02343868f80cec899e9b239aff2da",
                "us-bin": "f23601102138f87c33025877767ebf76"}
    if hashlib.md5(data).hexdigest() != expected[args.format]:
        raise SystemExit("Unrecognized JP media")

    def read_user(offset, count):
        if args.format.endswith("iso"):
            start = offset - (225 if args.format.startswith("us-") else 224) * 2048
            return data[start:start + count]
        return bytes(data[(i // 2048) * 2352 + 16 + i % 2048]
                     for i in range(offset, offset + count))

    def check(bank, address, code):
        base = 0x82000 if args.format.startswith("us-") else 0x81800
        offset = base + (bank - 0x68) * 8192 + (address & 0x1fff)
        expected_code = bytes.fromhex(code)
        if read_user(offset, len(expected_code)) != expected_code:
            raise SystemExit(f"Instruction mismatch at {bank:02x}:{address:04x}")

    if args.format.startswith("us-"):
        check(0x68, 0x435c,
              "a6d3 f01c 64d3 a5d1 8d0204 a5d2 8d0304 c2 "
              "b1cf 8d0404 c8 b1cf 8d0504 c8 ca d0f1 60")
        check(0x6d, 0xd9f7,
              "73f76bbc282000 73576cdc282000 a9828dec28 a9008ded28 "
              "a92885d0 a9bc85cf a91085d1 64d2 a92085d3 202c45 "
              "a9828dce28 a9008dcf28 a93085d1 a91085d3 202c45 60")
        check(0x6d, 0xda3a,
              "adfe2d 0a a8 b95bda 8d51da b95cda 8d52da a90e 20ed44 "
              "73776cbc282000 eeff2d 60")
        check(0x6d, 0xda5b, "f76b 176c 376c 576c 776c 976c")
    else:
        check(0x68, 0x4359,
          "a6d3 f01c 64d3 a5d1 8d0204 a5d2 8d0304  c2 "
          "b1cf 8d0404 c8 b1cf 8d0504 c8 ca d0f1 60")
        check(0x6d, 0xd9bc,
          "73f76bbc282000 73576cdc282000 a9828dec28 a9008ded28 "
          "a92885d0 a9bc85cf a91085d1 64d2 a92085d3 202645 "
          "a9828dce28 a9008dcf28 a93085d1 a91085d3 202645 60")
        check(0x6d, 0xd9ff, "adfd2d 0a a8 b920da 8d16da b921da 8d17da a90e 20e744 73776cbc282000 eefe2d 60")
        check(0x6d, 0xda20, "f76b 176c 376c 576c 776c 976c")
    subprocess.run([str(args.test.resolve()), args.format, str(args.media)],
                   check=True)


if __name__ == "__main__":
    main()
