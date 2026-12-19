#!/usr/bin/env python3
"""Check the bounded CD_SEEK projection against private System Card 3."""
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
    for address,expected in [
        (0xe00c,"4c cb ed"),
        (0xedcb,"9c 73 22 20 09 f3 20 ee f0 a9 08 8d 4c 22 20 04 f1 a2 04 a0 01 20 27 f3 a9 01 8d 50 22 20 00 e9"),
        (0xe221,"ad 7c 22 f0 3d c9 04 d0 05 8d 47 22 80 34 c9 0b f0 32 c9 0d f0 2e c9 11 f0 28 c9 15 f0 24 c9 16 f0 20 c9 1c f0 1e c9 1d f0 1a c9 20 f0 16 c9 21 f0 12 c9 22 f0 0e c9 25 f0 0a c9 2a f0 06 c9 2c f0 02 18 60 38 60"),
        (0xe20b,"c9 06 f0 54 c9 02 d0 50 a0 09 b9 4c 22"),
        (0xe263,"18 60 38 60"),
        (0xee02,"ad 7c 22 c9 10 90 c8 a9 01 8d 73 22 80 c1"),
        (0xf318,"da 48 a2 07 bd 60 22 95 f8 ca 10 f8 68 fa 60"),
        (0xedeb,"c9 c8 d0 03 20 5e eb 20 c5 e9 c9 00 f0 05 20 0b e2 90 01 60 20 18 f3"),
        (0xf309,"da 48 a2 07 b5 f8 9d 60 22 ca 10 f8 68 fa 60"),
        (0xf0ee,"da a2 09 9e 4c 22 ca d0 fa fa 60"),
        (0xf104,"ad 73 22 0a 18 6d 73 22 a8 a5 fe 18 79 76 22 85 fe a5 fd 79 75 22 85 fd a5 fc 79 74 22 85 fc 60"),
        (0xf327,"b5 f8 99 4c 22 b5 f9 99 4d 22 b5 fa 99 4e 22 60"),
    ]:
        code=bytes.fromhex(expected)
        offset=512+address-0xe000
        if data[offset:offset+len(code)]!=code:
            raise ValueError(f"Unexpected System Card code at {address:04x}")
    print("PASS: authentic System Card 3 CD_SEEK prefix")
    return 0

if __name__=="__main__":
    raise SystemExit(main())
