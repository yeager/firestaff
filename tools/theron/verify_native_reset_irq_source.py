#!/usr/bin/env python3
import hashlib, os, pathlib, sys
p=sys.argv[1] if len(sys.argv)>1 else os.environ.get("FIRESTAFF_THERON_SYSCARD3_RAW")
if not p or not pathlib.Path(p).is_file():
    raise SystemExit(77)
b=pathlib.Path(p).read_bytes()
assert hashlib.sha256(b).hexdigest()=="df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1"
r=b[512:]
def at(a,n): return r[a&8191:(a&8191)+n]
assert at(0xfff6,6)==bytes.fromhex("36 e7 70 e8 b3 e6")
assert at(0xe870,0x21)==bytes.fromhex(
    "9f f5 fa 48 da 5a ad 00 00 85 f6 5f f6 3b 03 05 "
    "a5 f3 8d 02 00 a5 f4 8d 03 00 ee 41 22 df f5 24 03")
assert at(0xe892,0x10)==bytes.fromhex(
    "73 0c 22 02 00 02 00 03 08 73 10 22 02 00 02 00")
assert at(0xe509,0x11)==bytes.fromhex(
    "ad 1f 22 d0 01 60 29 01 f0 02 d0 64 a9 e3 8d 86 22")
assert at(0xe8a5,0x0c)==bytes.fromhex("ee 49 22 a5 e7 c9 01 d0 03 20 cf e6")
assert at(0xe8b1,3)==bytes.fromhex("20 9a e4")
assert at(0xe49a,0x14)==bytes.fromhex(
    "a9 01 8d 00 10 a9 03 8d 00 10 c2 a9 01 8d 00 10 48 68 ea ea")
assert at(0xe6cf,0x17)==bytes.fromhex(
    "43 10 48 43 20 48 43 40 48 ad eb 22 53 10 ad ec 22 53 20 a9 02 53 40")
