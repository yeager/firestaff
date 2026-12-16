#!/usr/bin/env python3
"""Verify the bounded JP cold-to-live pose trace against original media."""
import hashlib
import os
from pathlib import Path
import re
import sys

LIVE_SHA = "62679a49b6a5b9f6006070339e4b41d894acd926cbfd74f9cf70549b60a8ea4b"
COLD_SHA = "2e1347834d49e9c4fc1be93699823d2837420a92ecb6eb8acf09dea606e08534"
BIN_MD5 = "b7afb338ad31be1025b53f9aff12d73a"
ISO_MD5 = "62a39bbf43415c9739c41c2481080a49"
# Bank, CPU address, length, source SHA-256. No game data is distributed.
SPANS = (
    (0x68, 0x41ec, 23, "732eeca6625b24db2ee5fcfc295ca28dc42fdcac1ad6545b05499aa7ffdfbf29"),
    (0x68, 0x4185, 5, "20aa3bc57428ba9b1c38aa67ad3a55548e46cb2d1d6fb5c8776fda3e8b859a4d"),
    (0x68, 0x411f, 16, "a7245c1fe5cb8b4f347892add1cc4256357d0af0329c99aac3ee3734918fafe3"),
    (0x68, 0x4f6e, 13, "adcafbb6ef7e9b3beb52d4775e57e51d35fd9d3ce0d2e1485f6d0230cc37ea67"),
    (0x68, 0x502f, 6, "aa7ef202467026077249e8ea0dd798a0cff9b3e088ed23b93341e0c4f385d00e"),
    (0x68, 0x5034, 7, "f017a50ce4f3bafc2d6325c8eb0ddb0d993ba686241b8ce4ef43070d69a7c7e2"),
    (0x68, 0x510c, 54, "b8a0f7f77ac6e5d5ac806854ee27f3a661aa41f5fba52bd750c1178388abf2bb"),
    (0x68, 0x5142, 55, "3fccdba3c82b036da2d664b2c06d499822cb984ab69b7e5e66d2f34ae42d3d1a"),
    (0x68, 0x5372, 33, "c9c6bb8f0be59b9f197df8fa05e00a04de604f38d99d7629dda942259b8bf4b4"),
    (0x6e, 0xc254, 9, "45e4895ac27fb2fc57fe3660a0f3c57cb2d6591c72eeb8ac04458972aa6c5d2d"),
    (0x6e, 0xc27a, 34, "821b05c7ce0379026058ec71f5e4b316407b13893a9ee0457c00345485ac9a1c"),
    (0x6e, 0xc295, 6, "46e09ea725e24d617c577de0092f6f76c030a6f9c7304e37c3e96e8b8e08a688"),
    (0x6e, 0xc2af, 7, "fadc22c463ccb79681c608d294ea7ce1fd974db3b3fdc5ca38f44f5e48a5c16e"),
    (0x6e, 0xc48e, 12, "9e3fb6e710f9f575500404209586409abf026dfe64b5f32d0d36fc11c41c1fa1"),
    (0x70, 0xa097, 10, "286848b74b282b16851b41f636ad0a82c2bbd26f779a912e4aa1624997deb1eb"),
    (0x74, 0x69e3, 52, "cbeabd7dc198fe16d426f08ba5974879a4b647ee6ccabd326a2e169a01c1eb01"),
    (0x74, 0x75b7, 6, "b989a63264ea9b61d53fda1948fea7094cbc9f2d7d2448acd3e92786bd46dbfd"),
)


def require(ok, message):
    if not ok:
        raise ValueError(message)


def digest(path, algorithm):
    h = hashlib.new(algorithm)
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def read_user(path, raw, offset, length):
    with path.open("rb") as stream:
        if not raw:
            stream.seek(offset - 224 * 2048)
            return stream.read(length)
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
        return bytes(data)


def verify_media(path):
    identity = digest(path, "md5")
    require(identity in (BIN_MD5, ISO_MD5), "Unexpected JP media identity")
    record = tables = None
    for bank, address, length, expected in SPANS:
        offset = 0x81800 + (bank - 0x68) * 8192 + (address & 8191)
        data = read_user(path, identity == BIN_MD5, offset, length)
        require(len(data) == length and hashlib.sha256(data).hexdigest() == expected,
                f"Source span mismatch at {bank:02x}:{address:04x}")
        if (bank, address) == (0x74, 0x75b7):
            record = data
        if (bank, address) == (0x74, 0x69e3):
            tables = data
    require(record is not None and tables is not None, "Missing source record or tables")
    base = tables[0x11] | tables[0x21] << 8
    require(base == 0x75b7 and tables[1] == 6 and tables[0x31] == 0x0c,
            "Unexpected type-one descriptor table")
    return record


def ordered(lines, wanted):
    cursor = 0
    for fragment in wanted:
        for i in range(cursor, len(lines)):
            if lines[i].startswith(fragment):
                cursor = i + 1
                break
        else:
            raise ValueError(f"Missing ordered event {fragment}")


def verify_live(path, record):
    require(digest(path, "sha256") == LIVE_SHA, "Unexpected live capture identity")
    lines = path.read_text(encoding="ascii").splitlines()
    require(lines.count("INPUT_PATH count=512") == 1 and
            lines.count("INPUT_END") == 1, "Unexpected input path boundaries")
    start = lines.index("INPUT_PATH count=512")
    stop = lines.index("INPUT_END")
    ring = lines[start + 1:stop]
    require(len(ring) == 512, "Incomplete instruction ring")
    ordered(ring, (
        "ins pc=4185 physical=0d0185",
        "ins pc=4187 physical=0d0187 a=00 x=00",
        "ins pc=411f physical=0d011f a=00 x=00",
        "ins pc=4126 physical=0d0126 a=00 x=00",
        "ins pc=412a physical=0d012a a=ff x=00",
        "ins pc=412c physical=0d012c a=ff x=00",
    ))
    ordered(lines, (
        "write frame=4232 addr=2029 old=00 value=ff pc=412a physical=0d012a",
        "read frame=4232 addr=2029 value=ff pc=4f6e physical=0d0f6e",
        "write frame=4232 addr=2029 old=ff value=00 pc=4f77 physical=0d0f77",
        "read frame=4238 addr=20b4 value=00 pc=c254 physical=0dc254",
        "read frame=4238 addr=20b5 value=00 pc=c256 physical=0dc256",
        "write frame=4238 addr=2037 old=ff value=04 pc=5038 physical=0d1038",
        "write frame=4238 addr=203a old=5d value=b7 pc=5167 physical=0d1167",
        "write frame=4238 addr=203b old=70 value=75 pc=516e physical=0d116e",
    ))
    rows = [line for line in lines if line.startswith("record ")]
    require(len(rows) == 1, "Unexpected record count")
    match = re.fullmatch(
        r"record frame=4238 ptr=([0-9a-f]{4}) bank=([0-9a-f]{2}) "
        r"b2=([0-9a-f]{2}) b3=([0-9a-f]{2}) b5=([0-9a-f]{2}) "
        r"ptr0_writer=5167/0d1167/4238 ptr1_writer=516e/0d116e/4238", rows[0])
    require(match is not None, "Malformed record provenance")
    ptr, bank, b2, b3, b5 = (int(s, 16) for s in match.groups())
    require((ptr, bank) == (0x75b7, 0x74) and
            (b2, b3, b5) == (record[2], record[3], record[5]),
            "Live record does not match authenticated initial bank")
    x, y = b2 & 31, (b2 >> 5) | ((b3 & 3) << 3)
    require((x, y) == (2, 3), "Unexpected decoded pose")
    ordered(lines[lines.index(rows[0]) + 1:], (
        "write frame=4238 addr=20b4 old=00 value=02 pc=c295 physical=0dc295",
        "write frame=4238 addr=20b5 old=00 value=03 pc=c297 physical=0dc297",
        "read frame=4238 addr=20b4 value=02 pc=c2af physical=0dc2af",
        "write frame=4238 addr=2040 old=00 value=02 pc=c2af physical=0dc2af",
        "read frame=4238 addr=20b5 value=03 pc=c2af physical=0dc2af",
        "write frame=4238 addr=2041 old=00 value=03 pc=c2af physical=0dc2af",
        "write frame=4238 addr=27ee old=00 value=02 pc=c490 physical=0dc490",
        "write frame=4238 addr=27ef old=00 value=03 pc=c495 physical=0dc495",
        "SNAP kind=later frame=4239 pc=a097 physical=0e0097",
        "owner addr=203f value=01 frame=4232 pc=41f2 physical=0d01f2",
        "owner addr=2040 value=02 frame=4238 pc=c2af physical=0dc2af",
        "owner addr=2041 value=03 frame=4238 pc=c2af physical=0dc2af",
        "owner addr=27ee value=02 frame=4238 pc=c490 physical=0dc490",
        "owner addr=27ef value=03 frame=4238 pc=c495 physical=0dc495",
    ))


def verify_cold(path):
    require(digest(path, "sha256") == COLD_SHA, "Unexpected cold capture identity")
    text = path.read_text(encoding="ascii")
    require("BEGIN frame=4233 pc=50af physical=0d10af a=01 x=00 y=00" in text and
            "addr=203f value=01 frame=4232 pc=41f2" in text and
            "addr=2040 value=00 frame=4232 pc=41f6" in text and
            "addr=2041 value=00 frame=4232 pc=41fa" in text,
            "Unexpected cold pose")


def main():
    media = os.environ.get("THERON_TRACK02_JP")
    cold = os.environ.get("THERON_COLD_CAMERA_TRACE")
    live = os.environ.get("THERON_LIVE_POSE_TRACE")
    if not media and not cold and not live:
        print("SKIP: private media and captures not supplied")
        return 77
    require(media and cold and live, "All three private inputs are required")
    record = verify_media(Path(media))
    verify_cold(Path(cold))
    verify_live(Path(live), record)
    print("PASS: authenticated JP cold-to-live pose provenance")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, UnicodeError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        sys.exit(1)
