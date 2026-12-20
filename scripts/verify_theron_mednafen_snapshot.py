#!/usr/bin/env python3
"""Verify private authentic Theron Mednafen state and Backup RAM receipts."""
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

JP_STATE_SHA256 = "25e0cdf65430420f06841d3c995c5eb5eec5dd236872f3f568387943cb86e565"
JP_MOVED_SHA256 = "e113097fc053ed774d789373414472bc95615e09cb63518fc433d511ba7007e6"
# Independently pinned original snapshots. The same physical BRAM receipt
# was produced in both sessions.
STATE_PROFILES = {
    STATE_SHA256: ("US", RAM_SHA256, CD_SHA256, VRAM_SHA256),
    JP_STATE_SHA256: (
        "JP",
        "5f54aaae24a9f2fbd273a5350fd49dc0bf6a758980599dbde1829e6f4f749560",
        "1443e873f186d1612a02afef028e8f12498e3b95785854dd76e7a8189cc53432",
        "6d640c063dfb0cdf0c767d650fb80b87d358fc43ef42064218eb5d33b6768f69",
    ),
    JP_MOVED_SHA256: (
        "JP",
        "1147d78dd7a2478a5b3e68b35ccaee31be9a081cfa1c327e94c60da5d1ec02bb",
        "a21474baf6c8312690d5bf9432dc39dbc5f6cc301dc0d52784d7781e898beadb",
        "b05a6a9bb9aa658ac6b683be3d674ae5028e7ca0f52b731115b29441a7c7084f",
    ),
}


def require(condition, message):
    if not condition:
        raise ValueError(message)


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def decode_state(compressed):
    """Read metadata from the pinned Mednafen 1.32.1 state. No memory is exported."""
    state_hash = sha256(compressed)
    require(state_hash in STATE_PROFILES, "state SHA-256 mismatch")
    region, ram_hash, cd_hash, vram_hash = STATE_PROFILES[state_hash]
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
            (ram_hash, cd_hash, vram_hash), "memory SHA-256 mismatch")
    cpu = sections["CPU"]
    keys = ("PC", "A", "P", "X", "Y", "S", "PI", "IRQMask", "IRQMaskDelay", "IRQlow", "IBM")
    require(len(cpu["MPR"]) == 8 and int.from_bytes(cpu["IBM"], "little") == 0,
            "unexpected CPU state")
    return {"sha256": state_hash, "region": region,
            "cpu": {k: int.from_bytes(cpu[k], "little") for k in keys},
            "mpr": list(cpu["MPR"]), "position_2040": list(ram[0x40:0x42]),
            "ram_sha256": ram_hash, "cd_ram_sha256": cd_hash,
            "vram_sha256": vram_hash}


def decode_jp_pair(before, after):
    """Check the ordered, independently pinned JP position snapshots."""
    initial, moved = decode_state(before), decode_state(after)
    require(initial["sha256"] == JP_STATE_SHA256 and
            moved["sha256"] == JP_MOVED_SHA256, "unexpected JP state pair")
    require(initial["position_2040"] == [2, 3] and
            moved["position_2040"] == [3, 3], "unexpected position transition")
    return {"before_sha256": initial["sha256"], "after_sha256": moved["sha256"],
            "before_position": initial["position_2040"],
            "after_position": moved["position_2040"], "delta": [1, 0]}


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
    parser.add_argument("--moved-state", type=Path,
                        help="paired JP state after movement; requires the initial --state")
    args = parser.parse_args()
    if args.moved_state and not args.state:
        parser.error("--moved-state requires --state")
    if not args.state and not args.bram:
        parser.error("provide --state and/or --bram")
    try:
        result = {}
        if args.state:
            initial = args.state.read_bytes()
            result["state"] = decode_state(initial)
            if args.moved_state:
                result["jp_pair"] = decode_jp_pair(initial, args.moved_state.read_bytes())
        if args.bram:
            result["bram"] = decode_bram(args.bram.read_bytes())
        print(json.dumps(result, indent=2, sort_keys=True))
    except (OSError, ValueError, KeyError, EOFError, struct.error) as error:
        print(f"Verification failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
