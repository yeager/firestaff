"""Verify the original US tile compositor and cursor instruction spans."""
import hashlib
import os
import sys

def user_slice(raw, offset, length):
    return bytes(raw[(i // 2048) * 2352 + 16 + i % 2048]
                 for i in range(offset, offset + length))

def main():
    path = os.environ.get("FIRESTAFF_THERON_TRACK02_RAW")
    if not path:
        return 77
    with open(path, "rb") as f:
        raw = f.read()
    if hashlib.md5(raw).hexdigest() != "f23601102138f87c33025877767ebf76":
        raise ValueError("unexpected US Track 02 identity")
    for addr, size, sha in (
        (0xa100, 16, "fca14bf7046456df8ae86d7fdd969cb363be2c6fb1b70f8d53c965372bb01f88"),
        (0xa172, 0x105, "b84b1465d7a75097afc57a31ba95d866509c885dcfc23542034135db217bcc75"),
        (0xa342, 0x20, "d54fd7a218e6632d8011cd54c01f6c77ecd81abbaf4deae794136aca96c34c66"),
    ):
        code = user_slice(raw, 0x82000 + 9 * 8192 + (addr & 8191), size)
        if hashlib.sha256(code).hexdigest() != sha:
            raise ValueError(f"unexpected US source at {addr:04x}")
    print("PASS: US glyph compositor source")
    return 0

if __name__ == "__main__":
    sys.exit(main())
