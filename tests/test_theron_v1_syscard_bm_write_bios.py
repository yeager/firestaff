#!/usr/bin/env python3
"""Verify private firmware and optional BRAM reference identities."""
import hashlib
import os
from pathlib import Path

def main():
    path=os.environ.get("FIRESTAFF_THERON_SYSCARD3_RAW")
    if not path:
        print("SKIP: private System Card 3 firmware not staged")
        return 77
    data=Path(path).read_bytes()
    if len(data)!=262656 or hashlib.md5(data).hexdigest()!="ff1a674273fe3540ccef576376407d1d":
        raise ValueError("Unexpected System Card 3 identity")
    for lo,hi,digest in [
        (0xe04e,0xe054,"a8a296945d5cff43fdd94db35104cfabfe1456c129d2ed254a9b62f75e61111d"),
        (0xf955,0xfa1a,"7a473121055e8864ac4d2312712d070bdedc82b9d1db5c11bf90317bd5df4c60"),
        (0xfb46,0xfb96,"dc580328ce54a954c981bc5ce7d65a6a4e681da619adb7fbf021dcac96ed7727"),
        (0xfb96,0xfbfc,"9034aaa75d2c35b2e9e59f3458986bcdff26c4cf496fed9a8dec38cd7dcb84bd"),
        (0xfbfc,0xfd7b,"9debcd683a65f09fc93c6ce5210796fd0e26ce09ea404e4a20d41cdba9d5d3f1"),
        (0xfd7b,0xfdb0,"d303751149fc7c51829a421e8e94712d02203e822d36cb75cdb5a02bda09b797")
    ]:
        if hashlib.sha256(data[512+lo-0xe000:512+hi-0xe000]).hexdigest()!=digest:
            raise ValueError(f"Unexpected BIOS span {lo:04x}")
    for region,digest in [
        ("JP","de8e415730226a1f0e39666b1ea291b6abec07bcaeb7223dc33ea01a71f89eaa"),
        ("US","4a0ab947abeb05e8892a5892389def9c64f3122b35b5b2bfe91c7aa009785af5")
    ]:
        path=os.environ.get("FIRESTAFF_THERON_BRAM_"+region)
        if path and hashlib.sha256(Path(path).read_bytes()).hexdigest()!=digest:
            raise ValueError("Unexpected "+region+" BRAM reference")
    print("PASS: authentic System Card 3 BM_WRITE spans")
    return 0

if __name__=="__main__":
    raise SystemExit(main())
