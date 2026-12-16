#!/usr/bin/env python3
"""Verify one source descriptor and an independently captured tile activation."""
import argparse
import hashlib
import os
from pathlib import Path

PINS = {
    "activation-write.tsv": "19e4ff0486ec5f8ec7f4758fbd05a793e76aa254eb39fd65d9caea1d95ce865f",
    "activation-branch.tsv": "78fede13d62ec78c2d49a75ad74ba4826051cb73e5a5e4b7506aae1525b77882",
    "tile-write.tsv": "acfab4206f2c70b5cac7ac2d9e72f6543cc4311c63e70fa15ea5665d4ef29cec",
    "tile-snapshot.tsv": "c36db91e1b32abf91b8c640c50ee50adace48e20d22bb1cb7b46485758dfa111",
    "branch.tsv": "950fe40ffd77c036382fcd59d1a53cf6228ed95181a1eaa6a9016d367ecb2bcb",
    "destination.tsv": "85a4c42c165c46408dd0781e24ff4b26ee280e7f45815c01070fad5b2277b703",
    "input.tsv": "8f3374b16deb1e3854b1395af08aaa3ad2af1541681d41b0ee7bb886cee5214b",
    "pose.tsv": "8c570b325b2006fa5e7253b11c38a347872c7e8a63f0424fc2d1641260b67271",
    "run.sh": "4fdc3c4e10e02f7c8e74510ce8e0afdf52617695a0b67112edc471ea731eda9a",
}
IDENTITIES = {
    "iso": "9af44aa835cc34c06904a7fa09aa21e38df2d92e2577fa112e66b6f1daeab4d5",
    "track": "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb",
    "cue": "0ef0f3e21612315d4a669c0a950515fb92445c7d4e1a70a2c3b15e1f7c983e77",
    "binary": "f7824541e4bdd0518f9ae17f028d0f889bbfd14d8d49a821c7e956f8e7ece6d9",
    "bios": "ff1a674273fe3540ccef576376407d1d",
}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def check(path, expected, algorithm="sha256"):
    h = hashlib.new(algorithm)
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(chunk)
    require(h.hexdigest() == expected, f"{algorithm} mismatch: {path}")


def rows(path):
    return [dict(field.split("=", 1) for field in line.split() if "=" in field)
            for line in path.read_text().splitlines()]


def word(data, offset):
    require(0 <= offset <= len(data) - 2, "word outside image")
    return int.from_bytes(data[offset:offset + 2], "little")


def verify_source(data):
    # JP Akutuba. Offsets below refer to the 2048-byte ISO projection.
    # The source header gives dimensions, counts, and the column-major map.
    dims = 0x2991d + 0x800
    widths = data[dims:dims + 4]
    heights = data[dims + 4:dims + 8]
    require(list(widths) == [5, 18, 18, 12] and
            list(heights) == [7, 12, 16, 11], "map dimensions")
    counts = [word(data, dims + 36 + 2 * i) for i in range(16)]
    require(counts[:4] == [31, 68, 17, 180], "record counts")
    map_start = 0x29b03 + 0x800
    x, y = 2, 3
    tile_offset = map_start + x * heights[0] + y
    require(tile_offset == 0x2a314 and data[tile_offset] == 0xb4, "source tile")
    # Ground references follow the map/column/row order of the source.
    preceding = sum(bool(v & 0x10) for v in data[map_start:tile_offset])
    ref = word(data, 0x2a05d + 0x800 + 2 * preceding)
    require(preceding == 10 and ref == 0x0401, "ground reference")
    records = 0x2a53b + 0x800
    sizes = [4, 6, 4, 8]
    category, index = (ref >> 10) & 15, ref & 0x3ff
    require(category == 1 and index < counts[category], "teleporter reference")
    tele = records + counts[0] * sizes[0] + index * sizes[1]
    require(tele == 0x2adbd and data[tele:tele + 6] ==
            bytes.fromhex("05 0c 06 f0 00 01"), "teleporter bytes")
    next_ref, packed, level = (word(data, tele + n) for n in (0, 2, 4))
    require((packed & 31, (packed >> 5) & 31, (packed >> 10) & 3,
             (packed >> 12) & 1, (packed >> 13) & 3, packed >> 15,
             (level >> 8) & 63) == (6, 0, 0, 1, 3, 1, 1), "teleporter fields")
    category, index = (next_ref >> 10) & 15, next_ref & 0x3ff
    require(category == 3 and index == 5 and index < counts[category],
            "actuator link")
    act = records + sum(counts[i] * sizes[i] for i in range(3)) + index * sizes[3]
    require(act == 0x2afbb and data[act:act + 8] ==
            bytes.fromhex("fe ff 03 00 a4 07 80 18"), "actuator bytes")
    type_value, flags, target = (word(data, act + n) for n in (2, 4, 6))
    require((type_value & 127, type_value >> 7, (flags >> 2) & 1,
             (flags >> 3) & 3, (flags >> 5) & 1, (flags >> 6) & 1,
             (flags >> 7) & 15, (flags >> 11) & 1,
             (target >> 6) & 31, (target >> 11) & 31) ==
            (3, 0, 1, 0, 1, 0, 15, 0, 2, 3), "actuator fields")
    # The observed write instruction is STA ($14),Y following LDA $8C / ORA #$08.
    pc = (0x6c - 0x68) * 0x2000 + (0xdd71 & 0x1fff) + 0x81800 - 224 * 2048
    require(data[pc:pc + 6] == bytes.fromhex("a5 8c 09 08 91 14"),
            "activation write instruction")


def verify_capture(directory):
    writes = rows(directory / "tile-write.tsv")
    require([(r["frame"], r["physical"], r["old"], r["new"], r["pc"], r["bank"])
             for r in writes] ==
            [("4129", "0e8b14", "00", "b4", "ea9c", "00"),
             ("4647", "0e8b14", "b4", "bc", "dd75", "6c")],
            "tile writes")
    activation = rows(directory / "activation-write.tsv")
    require([(r["frame"], r["addr"], r["value"], r["pc"]) for r in activation] ==
            [("4408", "293a", "02", "4f4d"), ("4408", "293b", "03", "4f50"),
             ("4408", "293c", "00", "4f62"), ("4408", "293d", "00", "4f67"),
             ("4647", "293d", "00", "cc10"), ("4647", "293c", "00", "cc10"),
             ("4647", "293b", "03", "cc10"), ("4647", "293a", "02", "cc10"),
             ("4647", "293a", "02", "45d3"), ("4647", "293b", "03", "45d3"),
             ("4647", "293c", "00", "45d3"), ("4647", "293d", "00", "45d3")],
            "activation context writes")
    branch = rows(directory / "activation-branch.tsv")
    require([r["pc"] for r in branch] ==
            ["dd44", "dd4d", "dd53", "dd6a", "dd75", "dc09"] and
            all(r["frame"] == "4647" and r["state"] == "02,03,00,00"
                for r in branch), "activation branch")
    require(branch[1]["a"] == "b4" and branch[4]["a"] == "bc", "bit set")
    gate = rows(directory / "branch.tsv")
    require([(r["frame"], r["pc"]) for r in gate] ==
            [("4647", pc) for pc in
             ("c16f", "c1fc", "c23f", "c254", "c27a", "c2a3", "c2af", "c23f")],
            "teleport branch")
    destination = rows(directory / "destination.tsv")
    require([(r["addr"], r["value"]) for r in destination
             if r["frame"] == "4647" and r["addr"] in ("2040", "2041")] ==
            [("2040", "02"), ("2041", "03"), ("2040", "06"), ("2041", "00")],
            "position writes")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    names = ("capture", "iso", "track", "cue", "binary", "bios")
    for name in names:
        value = os.environ.get("FIRESTAFF_THERON_V1_ACTIVATION_" + name.upper())
        parser.add_argument("--" + name, type=Path, default=Path(value) if value else None)
    args = parser.parse_args()
    if not any(getattr(args, name) for name in names):
        print("SKIP: private Theron activation reference not configured.")
        return 77
    if not all(getattr(args, name) for name in names):
        parser.error("configure all six private paths or none")
    for name, digest in PINS.items():
        check(args.capture / name, digest)
    for name, digest in IDENTITIES.items():
        check(getattr(args, name), digest, "md5" if name == "bios" else "sha256")
    verify_source(args.iso.read_bytes())
    verify_capture(args.capture)
    print("PASS: linked JP descriptor, observed B4→BC write, and subsequent teleport.")
    print("Scope: event context and source descriptor agree. Queue creation identity is untraced.")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, KeyError, IndexError) as exc:
        raise SystemExit(str(exc)) from exc
