#!/usr/bin/env python3
"""Verify the bounded private JP open-teleporter capture."""
import argparse
import hashlib
import os
from pathlib import Path

PINS = {
    "branch.tsv": "950fe40ffd77c036382fcd59d1a53cf6228ed95181a1eaa6a9016d367ecb2bcb",
    "destination.tsv": "85a4c42c165c46408dd0781e24ff4b26ee280e7f45815c01070fad5b2277b703",
    "input.tsv": "5388f89476de250817ea85ad815a7fdf51ba243a1785b55ef0e20ea16a1f6a2f",
    "pose.tsv": "4c39644bb051321dd9e8a044726868033a6035689a1141d2a3c62238336a216f",
    "writers.tsv": "03736ea4ee28c7ee5a912210c22b9a1daee9bc207ddcdc1c0a5bcdfbb4fbfca4",
    "run.sh": "6870c3f89d499970e7d742d67e4569e1c327d2ab7c999a653cf07c0efe51ff48",
}
ISO_SHA = "9af44aa835cc34c06904a7fa09aa21e38df2d92e2577fa112e66b6f1daeab4d5"
TRACK_SHA = "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb"
CUE_SHA = "0ef0f3e21612315d4a669c0a950515fb92445c7d4e1a70a2c3b15e1f7c983e77"
BINARY_SHA = "6f09b045d7d3cfa02aa3063ce6a341921d76eb30b6c85b8b622be5329012f34a"
BIOS_MD5 = "ff1a674273fe3540ccef576376407d1d"


def require(ok, message):
    if not ok:
        raise ValueError(message)


def check(path, expected, algorithm="sha256"):
    h = hashlib.new(algorithm)
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    require(h.hexdigest() == expected, f"{algorithm} mismatch: {path}")


def rows(path, prefix=None):
    for line in path.read_text().splitlines():
        if prefix is None or line.startswith(prefix + " "):
            yield dict(field.split("=", 1) for field in line.split() if "=" in field)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    names = ("capture", "iso", "track", "cue", "binary", "bios")
    for name in names:
        value = os.environ.get("FIRESTAFF_THERON_V1_GAMEPLAY_TELEPORT_" + name.upper())
        parser.add_argument("--" + name, type=Path, default=Path(value) if value else None)
    a = parser.parse_args()
    if not any(getattr(a, name) for name in names):
        print("SKIP: private Theron JP teleport reference is not configured.")
        return 77
    if not all(getattr(a, name) for name in names):
        parser.error("configure all six reference paths or none")
    for name, digest in PINS.items():
        check(a.capture / name, digest)
    for path, digest in ((a.iso, ISO_SHA), (a.track, TRACK_SHA),
                         (a.cue, CUE_SHA), (a.binary, BINARY_SHA)):
        check(path, digest)
    check(a.bios, BIOS_MD5, "md5")
    iso = a.iso.read_bytes()

    def code(bank, pc, length):
        offset = (bank - 0x68) * 0x2000 + (pc & 0x1fff) + 0x81800 - 224 * 2048
        require(offset >= 0 and offset + length <= len(iso), "source offset")
        return iso[offset:offset + length]

    require(code(0x6e, 0xc23f, 20) == bytes.fromhex(
        "20f150aa29e0c9a0f0034c32c38a2908d0034c46"), "tile gate source")
    require(code(0x6e, 0xc2a3, 12) == bytes.fromhex(
        "a5bac9ffd004a5bbc9ffd02d"), "copy gate source")
    for pc, expected in ((0xc2af, "73b42040200200"),
                         (0xc1fc, "73b42040200200"),
                         (0xc16f, "734520b4200200")):
        require(code(0x6e, pc, 7) == bytes.fromhex(expected), f"copy source {pc:04x}")

    inputs = list(rows(a.capture / "input.tsv", "pce_input_read"))
    down = [r for r in inputs if r["frame"] == "4550" and r["raw"] == "0042"]
    require({r["cpu_pc"] for r in down} == {"44c1", "44d2"}, "II+DOWN polls")
    quiet = [r for r in inputs if 4568 <= int(r["frame"]) <= 4647]
    require({(int(r["frame"]), r["cpu_pc"]) for r in quiet} ==
            {(frame, pc) for frame in range(4568, 4648) for pc in ("44c1", "44d2")}
            and all(r["raw"] == "0000" and r["scripted_mask"] == "0000"
                    for r in quiet), "input interval")
    branch = list(rows(a.capture / "branch.tsv"))
    require([r["pc"] for r in branch] ==
            ["c16f", "c1fc", "c23f", "c254", "c27a", "c2a3", "c2af", "c23f"],
            "observed branch order")
    require(all(r["frame"] == "4647" for r in branch), "branch frame")
    require(branch[3]["a"] == "08" and branch[4]["active"] == "01,02,03"
            and branch[5]["b4"] == branch[6]["b4"] == "06,00"
            and branch[5]["ba"] == branch[5]["bb"] == "ff"
            and branch[6]["a"] == "ff", "open tile and copy gate")
    writes = list(rows(a.capture / "destination.tsv"))
    position = [r for r in writes if r["frame"] == "4647"
                and r["addr"] in ("2040", "2041")]
    require([(r["addr"], r["value"], r["pc"]) for r in position] ==
            [("2040", "02", "c1fc"), ("2041", "03", "c1fc"),
             ("2040", "06", "c2af"), ("2041", "00", "c2af")], "position writes")
    require(all(r["bank"] == "6e" and r["move"] == "4"
                and r["code"] == "73b42040200200" for r in position),
            "position writer bank and TII")
    late = [r for r in writes if r["frame"] == "4659"
            and r["addr"] in ("2040", "2041")]
    require([(r["addr"], r["value"], r["pc"]) for r in late] ==
            [("2040", "06", "c1fc"), ("2041", "00", "c1fc")], "later recopy")
    pose = {r["frame"]: r for r in rows(a.capture / "pose.tsv")}
    require(pose["4646"]["active"] == "01,02,03"
            and pose["4648"]["active"] == "00,06,00", "active snapshots")
    print("PASS: JP frame 4647 open-teleporter gate copies (6,0); frame 4659 recopies it.")
    print("Scope: observed source path and quiet input interval, no general teleport parity claim.")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, KeyError) as exc:
        raise SystemExit(str(exc)) from exc
