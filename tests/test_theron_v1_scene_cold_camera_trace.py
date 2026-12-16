#!/usr/bin/env python3
"""Verify the reviewed JP cold camera boundary against private capture and media."""
import hashlib
import os
from pathlib import Path
import re
import sys

TRACE_SHA256 = "2e1347834d49e9c4fc1be93699823d2837420a92ecb6eb8acf09dea606e08534"
BRANCH_SHA256 = "b507b4876f9cf9917f7335714da66b10c7706a02f58d76421a62e754a940796a"
BIN_MD5 = "b7afb338ad31be1025b53f9aff12d73a"
ISO_MD5 = "62a39bbf43415c9739c41c2481080a49"
# Source addresses are CPU addresses in the stated bank, not file offsets.
SPANS = (
    (0x68, 0x41ec, 23, "732eeca6625b24db2ee5fcfc295ca28dc42fdcac1ad6545b05499aa7ffdfbf29"),
    (0x6a, 0xcd86, 18, "808fca18291b09f1f4e06b4d21030fed17fa87997dba90123d3a2b55fadb9b80"),
    (0x68, 0x50af, 24, "87760c2175b685989e57832149d7d2decb5bcc813663dc592e310ccc554814b8"),
    (0x68, 0x5084, 8, "c4665c798bf416fe2c7df405e6cb8ac5d094762380a5f27ebf09f74f8789da62"),
)


def require(ok, message):
    if not ok:
        raise ValueError(message)


def digest_file(path, algorithm):
    digest = hashlib.new(algorithm)
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def read_user(path, raw, offset, length):
    with path.open("rb") as stream:
        if not raw:
            stream.seek(offset)
            data = stream.read(length)
        else:
            data = bytearray()
            while length:
                sector, within = divmod(offset, 2048)
                take = min(length, 2048 - within)
                stream.seek(sector * 2352 + 16 + within)
                part = stream.read(take)
                require(len(part) == take, "Truncated raw sector")
                data.extend(part)
                offset += take
                length -= take
            data = bytes(data)
    return data


def verify_media(path):
    identity = digest_file(path, "md5")
    require(identity in (BIN_MD5, ISO_MD5), "Unexpected JP media identity")
    raw = identity == BIN_MD5
    for bank, address, length, expected in SPANS:
        offset = 0x81800 + (bank - 0x68) * 8192 + (address & 8191)
        data = read_user(path, raw, offset if raw else offset - 224 * 2048, length)
        require(len(data) == length and hashlib.sha256(data).hexdigest() == expected,
                f"Source span mismatch at {bank:02x}:{address:04x}")


def verify_trace(path):
    require(digest_file(path, "sha256") == TRACE_SHA256, "Unexpected capture identity")
    text = path.read_text(encoding="ascii")
    blocks = text.split("END\n")
    require(len(blocks) == 3 and not blocks[-1], "Unexpected capture boundaries")
    cold = blocks[1].splitlines()
    require(cold[0] == ("BEGIN frame=4233 pc=50af physical=0d10af "
                        "a=01 x=00 y=00 s=f0 return=cd97"),
            "Unexpected camera call")
    pattern = re.compile(r"addr=([0-9a-f]{4}) value=([0-9a-f]{2}) frame=(\d+) "
                         r"pc=([0-9a-f]{4}) physical=([0-9a-f]{6}) "
                         r"old=([0-9a-f]{2}) written=([0-9a-f]{2}) valid=(\d+)")
    rows = {}
    for line in cold[1:-1]:
        match = pattern.fullmatch(line)
        require(match is not None, "Malformed writer row")
        address, value, frame, pc, physical, old, written, valid = match.groups()
        require(address not in rows and valid == "1" and value == written,
                "Invalid writer row")
        rows[address] = (value, frame, pc, physical)
    expected = {
        "2032": ("01", "4232", "50ba", "0d10ba"),
        "2033": ("00", "4232", "50c8", "0d10c8"),
        "203f": ("01", "4232", "41f2", "0d01f2"),
        "2040": ("00", "4232", "41f6", "0d01f6"),
        "2041": ("00", "4232", "41fa", "0d01fa"),
        "20b8": ("03", "4233", "4593", "0d0593"),
    }
    for address, writer in expected.items():
        require(rows.get(address) == writer, f"Unexpected owner of {address}")


def verify_branch(path):
    require(digest_file(path, "sha256") == BRANCH_SHA256, "Unexpected branch capture identity")
    lines = path.read_text(encoding="ascii").splitlines()
    expected = [
        "frame=4233 pc=cd8c physical=0d4d8c a=a0 x=06 y=01 p=10",
        "frame=4233 pc=cd8f physical=0d4d8f a=a0 x=06 y=01 p=10",
        "frame=4233 pc=cd91 physical=0d4d91 a=a0 x=00 y=01 p=10",
        "frame=4233 pc=cd93 physical=0d4d93 a=a0 x=00 y=00 p=10",
        "frame=4233 pc=cd95 physical=0d4d95 a=01 x=00 y=00 p=10",
    ]
    require(lines == expected, "Unexpected camera load path")


def main():
    explicit_media = os.environ.get("THERON_TRACK02_JP")
    media = (explicit_media or os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW")
             or os.environ.get("FIRESTAFF_THERON_TRACK02_JP_ISO"))
    trace = os.environ.get("THERON_COLD_CAMERA_TRACE")
    branch = os.environ.get("THERON_COLD_CAMERA_BRANCH_TRACE")
    if not explicit_media and not trace and not branch:
        print("SKIP: private JP media and cold camera trace not supplied")
        return 77
    require(media and trace and branch, "All three private inputs are required")
    verify_media(Path(media))
    verify_trace(Path(trace))
    verify_branch(Path(branch))
    print("PASS: authenticated JP source and reviewed cold camera call")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, UnicodeError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        sys.exit(1)
