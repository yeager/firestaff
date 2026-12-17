#!/usr/bin/env python3
"""Verify the source ROM used for the native reset prefix."""
import hashlib
import os
import pathlib
import sys

path = sys.argv[1] if len(sys.argv) > 1 else os.environ.get("FIRESTAFF_THERON_SYSCARD3_RAW")
if not path or not pathlib.Path(path).is_file():
    raise SystemExit(77)
rom = pathlib.Path(path).read_bytes()
assert len(rom) == 262656
assert hashlib.sha256(rom).hexdigest() == "df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1"
def window(address, size):
    offset = 512 + address - 0xe000
    return rom[offset:offset + size]
assert window(0xe0f3, 0x16) == bytes.fromhex(
    "78 d4 d8 a2 ff 9a 8a 53 01 a9 f8 53 02 44 38 a9 01 53 40 20 0f cb")
assert window(0xe13a, 0x12) == bytes.fromhex(
    "ad f5 ff 53 04 1a 53 08 1a 53 10 1a 53 20 1a 53 40 60")
assert rom[512 + 8192 + 0xb0f:512 + 8192 + 0xb22] == bytes.fromhex(
    "64 00 73 00 20 01 20 ff 00 9c 00 22 73 00 22 01 22 ff 1d")
assert rom[512 + 8192 + 0xb22:512 + 8192 + 0xb54] == bytes.fromhex(
    "44 0c 44 2e 58 44 3b 20 cf e3 20 c3 cb 60 "
    "a9 00 8d 84 22 a9 e0 8d 85 22 a9 80 85 e7 64 e6 "
    "a9 e2 8d 00 22 a9 e8 8d 01 22 f3 00 22 02 22 0a 00 64 f5 60")
assert window(0xe8e3, 0x1d) == bytes.fromhex(
    "a9 02 0c 04 18 a0 0a a2 3b ca d0 fd 88 d0 f8 ad "
    "04 18 29 fd 8d 04 18 a2 77 ca d0 fd 60")
assert rom[512 + 8192 + 0xb54:512 + 8192 + 0xb57] == bytes.fromhex("20 e3 e8")
assert window(0xf37f, 0x14) == bytes.fromhex(
    "a9 80 8d 0d 18 9c 0d 18 9c 0b 18 a9 6f 1c 02 18 9c 0e 18 60")
assert window(0xf354, 0x10) == bytes.fromhex(
    "93 10 03 18 f0 08 ad 07 18 8d 7e 22 18 60 38 60")
assert rom[512 + 8192 + 0xb57:512 + 8192 + 0xb64] == bytes.fromhex(
    "9c 02 18 9c 0f 18 20 7f f3 20 54 f3 60")
assert rom[512 + 8192 + 0xb63:512 + 8192 + 0xb89] == bytes.fromhex(
    "60 64 f7 9c 00 08 9c 01 08 9c 00 0c 9c 01 0c "
    "9c 03 14 9c 00 10 9c 02 14 64 f5 9c 1f 22 "
    "a9 10 8d 42 22 64 f3 64 f4")
assert window(0xe3a4, 0x11) == bytes.fromhex(
    "37 f4 47 f4 a9 05 85 f7 8d 00 00 a5 f4 8d 03 00 60")
assert window(0xe3d3, 0x0f) == bytes.fromhex(
    "37 f3 a9 05 85 f7 8d 00 00 a5 f3 8d 02 00 60")
assert rom[512 + 8192 + 0xb89:512 + 8192 + 0xb97] == bytes.fromhex(
    "20 a4 e3 20 d3 e3 62 a2 20 a0 1e 20 9d e2")
assert window(0xe29d, 0x2d) == bytes.fromhex(
    "8d 44 22 29 05 8d 44 22 8e 45 22 8c 46 22 ad 46 22 "
    "c9 0a 90 e0 c9 1f b0 dc 93 01 44 22 d0 42 ad 45 22 "
    "c9 0a 90 cf c9 23 b0 cb 44 78 a9")
assert window(0xe272, 0x20) == bytes.fromhex(
    "29 8f a8 a9 70 2d 42 22 8d 42 22 98 0d 42 22 8d 42 22 "
    "a9 09 85 f7 8d 00 00 ad 42 22 8d 02 00 60")
assert window(0xe6b0, 0x1f) == bytes.fromhex(
    "6c 04 22 af f5 fa 48 da 5a 8d 03 14 a5 e6 d0 0b "
    "e6 e6 58 a5 e7 d0 02 44 06 64 e6 7a fa 68 40")
assert window(0xe8df, 4) == bytes.fromhex("7a fa 68 40")
assert window(0xe267, 0x0b) == bytes.fromhex("29 07 0a 0a 0a 0a a8 a9 8f 80 05")
assert window(0xe49a, 0x14) == bytes.fromhex(
    "a9 01 8d 00 10 a9 03 8d 00 10 c2 a9 01 8d 00 10 48 68 ea ea")
assert window(0xe4ae, 0x32) == bytes.fromhex(
    "b9 28 22 99 32 22 ad 00 10 0a 0a 0a 0a 99 28 22 "
    "9c 00 10 48 68 ea ea ad 00 10 29 0f 19 28 22 49 ff "
    "99 28 22 59 32 22 39 28 22 99 2d 22 c8 c0 05 90 c5")
assert rom[512 + 8192 + 0xbb1:512 + 8192 + 0xbb4] == bytes.fromhex("20 9a e4")
assert rom[512 + 8192 + 0xb97:512 + 8192 + 0xba4] == bytes.fromhex(
    "a9 00 20 67 e2 a9 00 20 f8 e3 a9 00 8d")
assert window(0xe3f8, 0x13) == bytes.fromhex(
    "29 1f 8d 43 22 a9 0f 85 f7 8d 00 00 ad 43 22 8d 02 00 60")
assert rom[512 + 8192 + 0xb9e:512 + 8192 + 0xbb4] == bytes.fromhex(
    "20 f8 e3 a9 00 8d 14 22 a9 10 8d 15 22 9c 26 22 9c 27 22 20 9a e4")
assert window(0xe2c9, 0x35) == bytes.fromhex(
    "a9 0a 85 f7 8d 00 00 13 02 ad 45 22 aa ca 4a 49 ff 18 "
    "69 13 8d 03 00 18 6d 45 22 49 ff a8 a9 0b 85 f7 8d 00 00 "
    "8e 02 00 98 18 69 27 8d 03 00 62 20 72 e2 18 60")
assert window(0xe2fe, 0x43) == bytes.fromhex(
    "ad 45 22 c9 10 90 8d c9 2d b0 89 44 36 a9 0a 85 f7 "
    "8d 00 00 13 03 ad 45 22 aa ca 4a 49 ff 18 69 19 8d 03 00 "
    "18 6d 45 22 49 ff a8 a9 0b 85 f7 8d 00 00 8e 02 00 98 18 "
    "69 35 8d 03 00 a9 0a 20 72 e2 18 60")
assert window(0xe341, 0x41) == bytes.fromhex(
    "a9 0c 85 f7 8d 00 00 13 02 ad 46 22 0a 0a 0a aa ca 4a 49 ff 18 69 88 "
    "8d 03 00 a9 0d 85 f7 8d 00 00 8e 02 00 23 00 "
    "a9 0e 85 f7 8d 00 00 8a 1a 1a 4a 69 7d 8d 02 00 23 00 "
    "ad 44 22 49 04 8d 00 04 60")
assert window(0xe292, 0x0b) == bytes.fromhex("62 a2 20 a0 1e 44 04 a9 01 38 60")
assert window(0xe4e0, 0x29) == bytes.fromhex(
    "c2 ad 27 22 39 04 e5 f0 15 b9 2d 22 c9 04 d0 0e "
    "b9 28 22 c9 0c d0 07 a9 80 85 e7 6c 84 22 c8 c0 "
    "05 90 de 60 01 02 04 08 10")
assert rom[512 + 8192 + 0xbb4:512 + 8192 + 0xbc1] == bytes.fromhex(
    "20 9a e4 a9 1f 8d 27 22 20 da e5 20 0b")
assert window(0xe5da, 0x26) == bytes.fromhex(
    "a9 00 85 f7 8d 00 00 ad 14 22 8d 02 00 ad 15 22 "
    "8d 03 00 a9 02 85 f7 8d 00 00 82 13 00 23 00 ca "
    "d0 f9 9c 16 22 60")
assert window(0xe40b, 0x14) == bytes.fromhex(
    "a9 13 85 f7 8d 00 00 ad 14 22 8d 02 00 ad 15 22 8d 03 00 60")
assert rom[512 + 8192 + 0xbc2:512 + 8192 + 0xbc3] == b"\x60"
assert window(0xe109, 3) == bytes.fromhex("20 60 c8")
assert rom[512 + 8192 + 0x860:512 + 8192 + 0x86b] == bytes.fromhex(
    "a9 7b 85 f8 a9 c9 85 f9 20 50 c9")
assert rom[512 + 8192 + 0xb29:512 + 8192 + 0xb30] == bytes.fromhex("20 cf e3 20 c3 cb 60")
assert window(0xe3cf, 6) == bytes.fromhex("b7 f3 80 02 37 f3")
assert window(0xfff5, 1) == b"\x80"
assert window(0xfffe, 2) == b"\xf3\xe0"
print("System Card reset source verified")
assert rom[512 + 8192 + 0xbc3:512 + 8192 + 0xbe6] == bytes.fromhex(
    "44 2b a9 00 8d 20 22 a9 c8 8d 21 22 a9 00 8d 23 22 "
    "a9 c8 8d 24 22 a9 04 8d 22 22 8d 25 22 a9 02 8d 1f 22")
assert rom[512 + 8192 + 0xbf0:512 + 8192 + 0xc17] == bytes.fromhex(
    "a9 00 85 f7 8d 00 00 13 00 23 00 a9 02 85 f7 8d 00 00 "
    "a0 40 a2 40 a9 00 8d 02 00 a9 02 8d 03 00 ca d0 f3 88 d0 ee 60")

assert window(0xe733, 0x1e) == bytes.fromhex(
    "6c 00 22 8f f5 fa 48 da 5a 44 04 7a fa 68 40 "
    "ad 02 18 2d 03 18 05 f2 85 f2 2f f2 64 a9 04")
assert window(0xe7b6, 9) == bytes.fromhex("a9 40 1c 02 18 a9 40 14 f2")
assert window(0xe7c8, 9) == bytes.fromhex("a9 20 1c 02 18 a9 20 14 f2")
assert window(0xe830, 9) == bytes.fromhex("a9 10 1c 02 18 a9 10 14 f2")
assert window(0xe845, 9) == bytes.fromhex("a9 0c 1c 02 18 a9 08 14 f2")
assert window(0xe7b3, 3) == bytes.fromhex("6f f2 0f")
assert window(0xe7c5, 3) == bytes.fromhex("5f f2 65")
assert window(0xe82d, 3) == bytes.fromhex("4f f2 12")
assert window(0xe842, 3) == bytes.fromhex("3f f2 21")
assert window(0xe866, 1) == bytes.fromhex("60")

assert rom[512 + 8192 + 0xbe9:512 + 8192 + 0xbec] == bytes.fromhex("20 9e cc")
assert rom[512 + 8192 + 0xc9e:512 + 8192 + 0xcbd] == bytes.fromhex(
    "a9 00 85 f7 8d 00 00 13 00 23 20 a9 02 85 f7 8d 00 00 "
    "a9 00 85 ec a9 c0 85 ed 64 ee a2 02 c2")

# IRQ2 post-CLI service prefixes and live CD register accesses.
assert window(0xe7bf, 0x0a) == bytes.fromhex("58 a9 02 8d 0b 18 5f f2 65 a9")
assert window(0xe7d1, 0x17) == bytes.fromhex(
    "58 ad a4 22 f0 03 9c 0b 18 ad 01 18 8d 7b 22 f0 06 9c a4 22 20 ce f6")
assert window(0xe839, 4) == bytes.fromhex("58 20 5a f3")
assert window(0xe84e, 0x0a) == bytes.fromhex("a9 60 1c 0d 18 20 ce f6 58 ad")
