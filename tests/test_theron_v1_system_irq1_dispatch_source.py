import hashlib
import os
import sys
from pathlib import Path
path=os.environ.get("FIRESTAFF_THERON_TEST_SYSCARD_PATH")
if not path:
    sys.exit(77)
rom=Path(path).read_bytes()
assert hashlib.md5(rom).hexdigest()=="ff1a674273fe3540ccef576376407d1d"
def at(pc,n):
    off=0x200+pc-0xe000
    return rom[off:off+n]
assert at(0xe870,6)==bytes.fromhex("9f f5 fa 48 da 5a")
assert at(0xe876,8)==bytes.fromhex("ad 00 00 85 f6 5f f6 3b")
assert at(0xe86d,3)==bytes.fromhex("6c 02 22")
assert at(0xe86a,3)==bytes.fromhex("6c 08 22")
assert at(0xe8b4,5)==bytes.fromhex("4f f5 02 44 b1")
print("PASS: System Card IRQ1 source branches")

if len(sys.argv)>1:
    import subprocess
    variants=(
        ("FIRESTAFF_THERON_TRACK02_JP_RAW","b7afb338ad31be1025b53f9aff12d73a"),
        ("FIRESTAFF_THERON_TRACK02_JP_ISO","62a39bbf43415c9739c41c2481080a49"),
        ("FIRESTAFF_THERON_TRACK02_US_RAW","f23601102138f87c33025877767ebf76"),
        ("FIRESTAFF_THERON_TRACK02_US_ISO","ceb02343868f80cec899e9b239aff2da"),
    )
    if len(sys.argv)!=3 or sys.argv[1]!="--test":
        sys.exit(2)
    ran=False
    for key,md5 in variants:
        if os.environ.get(key):
            subprocess.run([sys.argv[2],os.environ[key],md5,path],check=True)
            ran=True
    if not ran:
        sys.exit(77)
