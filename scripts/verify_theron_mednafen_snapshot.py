#!/usr/bin/env python3
"""Verify private authentic Theron US Mednafen state and Backup RAM receipts."""
import argparse
import gzip
import hashlib
import json
from pathlib import Path
import struct
import sys

STATE_SHA256 = "7ba8a32d904f40999a5acdbc8844659f4c8537f5b07e0b806a2d7467fc3224c7"
BRAM_SHA256 = "de8e415730226a1f0e39666b1ea291b6abec07bcaeb7223dc33ea01a71f89eaa"
RAM_SHA256 = "ad05c47692dda839252b87ef7276e43ce6f987f5a13380340655cdb2c8c91580"
CD_SHA256 = "7345b04a0a0b3e9b7aee0ff2ab1ec3c03d23c288c052f6fcd454e49449066564"
VRAM_SHA256 = "29934313865b89b60788ea0f284c77af2f60b036d7ca926e470d0bb898f8e51c"


def require(condition, message):
    if not condition:
        raise ValueError(message)


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def decode_state(compressed):
    """Read metadata from the pinned Mednafen 1.32.1 state. No memory is exported."""
    require(sha256(compressed) == STATE_SHA256, "state SHA-256 mismatch")
    data = gzip.decompress(compressed)
    def u32(pos):
        require(pos + 4 <= len(data), "truncated integer")
        return struct.unpack_from("<I", data, pos)[0]
    require(data[:8] == b"MDFNSVST" and u32(16) == 0x103201, "unexpected state header")
    require((u32(20) & 0x7fffffff) == len(data), "unexpected state length")
    pos = 32 + 3 * u32(24) * u32(28)
    require(pos <= len(data), "invalid preview size")
    sections, names = {}, set()
    while pos < len(data):
        require(pos + 36 <= len(data), "truncated section")
        name = data[pos:pos + 32].split(b"\0", 1)[0].decode("ascii")
        size = u32(pos + 32)
        pos += 36
        end = pos + size
        require(end <= len(data) and name not in names, "invalid section")
        names.add(name)
        if name in ("MAIN", "CPU", "HuC", "VDC0"):
            fields = {}
            while pos < end:
                length = data[pos]
                pos += 1
                require(pos + length + 4 <= end, "truncated field")
                key = data[pos:pos + length].decode("ascii")
                pos += length
                size = u32(pos)
                pos += 4
                require(pos + size <= end and key not in fields, "invalid field")
                fields[key] = data[pos:pos + size]
                pos += size
            sections[name] = fields
        pos = end
    ram = sections["MAIN"]["BaseRAM"]
    cd = sections["HuC"]["ROMSpace + 0x68 * 8192"]
    vram = sections["VDC0"]["VRAM"]
    require((len(ram), len(cd), len(vram)) == (8192, 262144, 65536), "unexpected memory sizes")
    require((sha256(ram), sha256(cd), sha256(vram)) ==
            (RAM_SHA256, CD_SHA256, VRAM_SHA256), "memory SHA-256 mismatch")
    cpu = sections["CPU"]
    keys = ("PC", "A", "P", "X", "Y", "S", "PI", "IRQMask", "IRQMaskDelay", "IRQlow", "IBM")
    require(len(cpu["MPR"]) == 8 and int.from_bytes(cpu["IBM"], "little") == 0,
            "unexpected CPU state")
    return {"sha256": STATE_SHA256,
            "cpu": {k: int.from_bytes(cpu[k], "little") for k in keys},
            "mpr": list(cpu["MPR"]), "position_2040": list(ram[0x40:0x42]),
            "ram_sha256": RAM_SHA256, "cd_ram_sha256": CD_SHA256,
            "vram_sha256": VRAM_SHA256}


def decode_bram(data):
    """Validate the pinned physical HUBM directory and identify its Theron record."""
    require(sha256(data) == BRAM_SHA256, "BRAM SHA-256 mismatch")
    require(len(data) == 2048 and data[:4] == b"HUBM", "invalid HUBM header")
    u16 = lambda i: int.from_bytes(data[i:i + 2], "little")
    limit, end = u16(4) - 0x8000, u16(6) - 0x8000
    require(16 <= end <= 2046 and end + 2 <= limit <= 2048, "invalid HUBM bounds")
    pos, records = 16, []
    while pos < end:
        require(end - pos >= 16, "truncated HUBM record")
        size = u16(pos)
        require(16 <= size <= end - pos, "invalid HUBM record size")
        require((u16(pos + 2) + sum(data[pos + 4:pos + size])) & 0xffff == 0,
                "HUBM checksum mismatch")
        if data[pos + 4:pos + 16] == b"\0\x0bDMS-SG.001":
            require(size == 0x1a9, "unexpected Theron record size")
            slot = data[pos + 16 + 0x198]
            require(slot < 3, "invalid Theron slot")
            records.append({"offset": pos, "size": size, "selected_slot": slot})
        pos += size
    require(pos == end and data[end:end + 2] == b"\0\0" and len(records) == 1,
            "unexpected HUBM directory")
    return {"sha256": BRAM_SHA256, "records": records}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--state", type=Path)
    parser.add_argument("--bram", type=Path)
    args = parser.parse_args()
    if not args.state and not args.bram:
        parser.error("provide --state and/or --bram")
    try:
        result = {}
        if args.state:
            result["state"] = decode_state(args.state.read_bytes())
        if args.bram:
            result["bram"] = decode_bram(args.bram.read_bytes())
        print(json.dumps(result, indent=2, sort_keys=True))
    except (OSError, ValueError, KeyError, EOFError, struct.error) as error:
        print(f"Verification failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
