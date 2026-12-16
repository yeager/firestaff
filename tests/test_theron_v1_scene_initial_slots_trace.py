#!/usr/bin/env python3
"""Check the pinned private JP cold-window and slot-input writer captures."""
import hashlib
import os
from pathlib import Path
import re

WINDOW_SHA256 = "671f716f5aef8ff60f966ea203123385c4d5f0cca5fb7bf1ad1ab845bcc7ab0d"
PRODUCER_SHA256 = "28f8d8f51526e5ce424c20e56f7a3d77112201657ba3e977d92e954988b0af86"


def pinned(path, digest):
    data = Path(path).read_bytes()
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f"Unexpected capture identity: {path}")
    return data.decode("ascii").splitlines()


def check(condition, message):
    if not condition:
        raise ValueError(message)


def producers(path):
    pattern = re.compile(
        r"frame=(\d+) dst=([0-9a-f]{4}) value=([0-9a-f]{2}) handle=([0-9a-f]{4}) "
        r"x=([0-9a-f]{2}) y=([0-9a-f]{2}) ba=([0-9a-f]{2}) bb=([0-9a-f]{2}) "
        r"lo_writer=([0-9a-f]{4})/([0-9a-f]{6})/(\d+) "
        r"hi_writer=([0-9a-f]{4})/([0-9a-f]{6})/(\d+)")
    records = [pattern.fullmatch(line) for line in pinned(path, PRODUCER_SHA256)]
    check(len(records) == 3 and all(records), "Malformed producer capture")
    result = {}
    for match, handle, stage, frame in zip(records, (0xd806, 0xd807, 0xd808),
                                            (5, 4, 3), (4232, 4232, 4233)):
        g = match.groups()
        dst, value, actual_handle = (int(g[i], 16) for i in (1, 2, 3))
        check(int(g[0]) == frame and actual_handle == handle and
              dst == 0x2c0b + 4 * stage and value == (handle & 255) and
              int(g[6], 16) == 0 and int(g[7], 16) == stage,
              f"Unexpected slot input for {handle:04x}")
        check(g[8:14] == ("518a", "0d118a", "4232", "518f", "0d118f", "4232"),
              f"Unexpected linked-record writers for {handle:04x}")
        result[stage] = (handle, frame)
    return result


def windows(path, slots):
    lines = pinned(path, WINDOW_SHA256)
    header = re.compile(r"BEGIN frame=(\d+) pc=([0-9a-f]{4}) cursor=([0-9a-f]{2}) "
                        r"x=([0-9a-f]{2}) y=([0-9a-f]{2})")
    row = re.compile(r"addr=([0-9a-f]{4}) value=([0-9a-f]{2}) writer_frame=(\d+) "
                     r"pc=([0-9a-f]{4}) physical=([0-9a-f]{6}) old=([0-9a-f]{2}) "
                     r"written=([0-9a-f]{2}) valid=(\d+)")
    pos = 0
    for pc, cursor in (("cd9a", "00"), ("cdbd", "03"),
                       ("cdbd", "04"), ("cdbd", "05")):
        check(pos < len(lines), "Missing window header")
        match = header.fullmatch(lines[pos]); pos += 1
        check(match and match.groups() == ("4233", pc, cursor, "01", "00"),
              "Unexpected window boundary")
        for address in list(range(0x2c0b, 0x2c0b + 240)) + [0x2032]:
            check(pos < len(lines), "Truncated window")
            match = row.fullmatch(lines[pos]); pos += 1
            check(match, "Malformed window row")
            addr, value, frame, writer, physical, old, written, valid = match.groups()
            check(int(addr, 16) == address and value == written and valid == "1",
                  f"Inconsistent last writer at {address:04x}")
            value, frame = int(value, 16), int(frame)
            if address == 0x2032:
                expected = (1, 4233, "50ba", "0d10ba")
            else:
                index = address - 0x2c0b
                high = index >= 0x78
                index %= 0x78
                stage = index // 4
                if index % 4:
                    expected = (0, 4034, "3810", "1f1810")
                elif stage in slots:
                    handle, frame_written = slots[stage]
                    expected = ((handle >> 8) if high else (handle & 255), frame_written,
                                "d816" if high else "d811",
                                "0d5816" if high else "0d5811")
                else:
                    expected = (255, 4232, "d552" if high else "d54d",
                                "0d9552" if high else "0d954d")
            check((value, frame, writer, physical) == expected,
                  f"Unexpected value or last writer at {address:04x}")
        check(pos < len(lines) and lines[pos] == "END", "Missing window end")
        pos += 1
    check(pos == len(lines), "Unexpected trailing window records")


def main():
    window = os.environ.get("THERON_COLD_WINDOW_TRACE")
    producer = os.environ.get("THERON_COLD_SLOT_PRODUCER_TRACE")
    if not window and not producer:
        print("SKIP: private cold slot captures are not staged")
        return 77
    if not window or not producer:
        raise ValueError("Both cold slot captures are required for correlation")
    slots = producers(producer)
    windows(window, slots)
    print("PASS: pinned JP cold slot inputs, window values and last writers")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
