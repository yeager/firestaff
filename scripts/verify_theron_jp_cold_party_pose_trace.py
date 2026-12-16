#!/usr/bin/env python3
"""Check the bounded JP cold party-pose trace emitted by the pose hook."""
import argparse
import sys


def require(condition, message):
    if not condition:
        raise ValueError(message)


def verify(lines):
    header = next(lines, "").strip()
    require(header == "source=mednafen-pce-fast-party-pose-v1 "
            "dedup=consecutive-value-per-pc-slot limit=131072", "unexpected trace header")
    events = []
    offsets = {0x29, 0x37, 0x3F, 0xB0, 0xB4, 0xB5, *range(0x7EE, 0x7F2)}
    for line in lines:
        kind, _, fields = line.strip().partition(" ")
        require(kind in ("party_pose_read", "party_pose_write"), "invalid or truncated trace")
        data = dict(item.split("=", 1) for item in fields.split())
        event = {key: int(data[key], 16) for key in
                 ("physical", "offset", "value", "pc", "physical_pc")}
        event["sequence"] = int(data["sequence"])
        event["old"] = int(data["old"])
        event["kind"] = kind.removeprefix("party_pose_")
        require(event["sequence"] == len(events), "nonconsecutive sequence")
        require(event["offset"] in offsets and event["physical"] == 0x1F0000 + event["offset"],
                "unexpected RAM address")
        pc = event["pc"]
        mpr = int(data[f"mpr{pc >> 13}"], 16)
        require(event["physical_pc"] == (mpr << 13 | pc & 0x1FFF),
                "inconsistent instruction mapping")
        require((event["old"] == -1) == (event["kind"] == "read"), "invalid access type")
        events.append(event)

    def locate(kind, offset, value, pc, start=0, stop=None):
        for event in events[start:stop]:
            if (event["kind"], event["offset"], event["value"], event["pc"]) == (
                    kind, offset, value, pc):
                return event["sequence"]
        raise ValueError(f"missing {kind} {offset:04x}={value:02x} at {pc:04x}")

    b4 = locate("write", 0xB4, 2, 0xC295)
    b5 = locate("write", 0xB5, 3, 0xC297, b4 + 1)
    selector = locate("read", 0x29, 0, 0x4F6E, b5 + 1)
    map_x = locate("read", 0xB4, 2, 0xC2AF, selector + 1)
    map_y = locate("read", 0xB5, 3, 0xC2AF, map_x + 1)
    facing = locate("read", 0x3F, 1, 0xD8EC, map_y + 1)
    xread = locate("read", 0xB4, 2, 0xC48E, facing + 1)
    xwrite = locate("write", 0x7EE, 2, 0xC490, xread + 1)
    yread = locate("read", 0xB5, 3, 0xC493, xwrite + 1)
    ywrite = locate("write", 0x7EF, 3, 0xC495, yread + 1)
    level = locate("read", 0xB0, 0, 0xC498, ywrite + 1)
    packed = locate("read", 0x37, 0xFF, 0x5104, level + 1)
    direction = locate("write", 0x7F1, 3, 0xC4A0, packed + 1)
    require(events[packed]["value"] >> 6 == events[direction]["value"], "facing decode mismatch")
    for offset, value, pc, before in ((0x29, 0, 0x4F77, selector),
                                      (0x3F, 1, 0x41F2, facing),
                                      (0x37, 0xFF, 0x5B6E, packed)):
        locate("write", offset, value, pc, 0, before)
    return len(events)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", nargs="?", default="-")
    args = parser.parse_args()
    try:
        if args.trace == "-":
            count = verify(iter(sys.stdin))
        else:
            with open(args.trace, encoding="utf-8") as trace:
                count = verify(iter(trace))
    except (ValueError, KeyError, OSError) as exc:
        raise SystemExit(f"FAIL: {exc}") from exc
    print(f"PASS: JP cold party-pose trace ({count} recorded accesses)")


if __name__ == "__main__":
    main()
