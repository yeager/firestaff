#!/usr/bin/env python3
"""Check authentic JP rectangle code and optionally compare cold VWR writes."""
import hashlib
import os
from pathlib import Path
import re
import struct
import subprocess
import sys


def main():
    path = os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW")
    if not path:
        print("SKIP: private JP Track 02 is not staged")
        return 77
    raw = Path(path).read_bytes()
    if (len(raw) % 2352 or hashlib.sha256(raw).hexdigest() !=
            "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb"):
        raise ValueError("Unexpected JP Track 02 identity")
    payload = b"".join(raw[i + 16:i + 2064]
                       for i in range(0, len(raw), 2352))
    # Code and data use the loaded bank's 8 KiB window.
    windows = (
        (0x70, 0xb8c3, "a5070a0a0a85b6aabd424864b30a26b30a26b30a26b30a26b385b260"),
        (0x70, 0xb920, "73a7202c2f150020815986b784bba003b10185bac8b101f04c"),
        (0x70, 0xb991, "ff7f3f1f0f07030180c0e0f0f8fcfeff"),
        (0x70, 0xb9f0, "78030073b420020002000302"),
        (0x70, 0xba05, "a5ba0aaaa5b81865bac9099002a90838e5ba"),
        (0x68, 0x4882, "0c04005250351c08"),
        (0x68, 0x485a, "09040048a4140900"),
        (0x6b, 0xc801, "0000006028"),
        (0x68, 0x4e50, "010000461d"),
    )
    for bank, address, text in windows:
        offset = 0x81800 + (bank - 0x68) * 0x2000 + (address & 0x1fff)
        expected = bytes.fromhex(text)
        if payload[offset:offset + len(expected)] != expected:
            raise ValueError(f"Unexpected JP bank {bank:02x} address {address:04x}")
    trace_path = os.environ.get("FIRESTAFF_THERON_V1_RECT_VRAM_TRACE")
    if trace_path:
        binary = os.environ.get("FIRESTAFF_THERON_V1_RECT_TEST_BINARY")
        if not binary:
            raise ValueError("A rectangle test binary is required for trace comparison")
        words = subprocess.check_output([binary, "--clear-vram"])
        if len(words) != 0x10000:
            raise ValueError("Unexpected native VRAM output size")
        scene = subprocess.check_output([binary, "--scene-vram"])
        mask = subprocess.check_output([binary, "--scene-mask"])
        if len(scene) != 0x10000 or len(mask) != 0x10000:
            raise ValueError("Unexpected native scene output size")
        digest = hashlib.sha256()
        writes = []
        with open(trace_path, "rb") as trace:
            for line in trace:
                digest.update(line)
                if len(writes) >= 3376 or not line.startswith(b"vram_commit "):
                    continue
                fields = dict(re.findall(rb"(\w+)=(\w+)", line))
                if fields.get(b"logical_pc") != b"b9fc":
                    continue
                if fields.get(b"physical_pc") != b"0e19fc":
                    raise ValueError("Unexpected rectangle writer")
                writes.append((int(fields[b"address"], 16), int(fields[b"value"], 16),
                               int(fields[b"event_sequence"])))
        if digest.hexdigest() != "55ac2c36b3414355c8c91046586f0849cae6b120de4816d7396578034fc25932":
            raise ValueError("Unexpected cold VWR trace identity")
        if len(writes) != 3376 or {a for a, _, _ in writes[:960]} != set(range(0x5200, 0x55c0)):
            raise ValueError("Incomplete clear rectangle")
        for index, (address, value, event) in enumerate(writes[:960]):
            if event != 3254 + index or struct.unpack_from("<H", words, address * 2)[0] != value:
                raise ValueError("Native clear differs from observed VWR commit")
        colored = writes[2800:3376]
        addresses = {0x4800 + y * 0x90 + x * 16 + w
                     for y in range(4) for x in range(9) for w in range(16)}
        if len(colored) != 576 or {a for a, _, _ in colored} != addresses:
            raise ValueError("Incomplete colored rectangle")
        for index, (address, value, event) in enumerate(colored):
            changed = struct.unpack_from("<H", mask, address * 2)[0]
            expected = struct.unpack_from("<H", scene, address * 2)[0]
            if event != 8252 + index or value & changed != expected:
                raise ValueError("Native colored pixels differ from observed VWR commit")
    print("PASS: authentic JP rectangle source" + (" and cold clear VWR" if trace_path else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())
