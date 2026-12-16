#!/usr/bin/env python3
"""Verify the private Theron JP cold II+UP capture. No game media is embedded."""
import argparse
import hashlib
import os
from pathlib import Path

PINS = {
    "input.tsv": "7d47f6c5c4fe188131b82be80390070119bdc6158c4c82974b5cb453f528a695",
    "pose.tsv": "2bcfdbe4d959b748bf7df3919f87815093cda42e815a847946d5deb30a22c842",
    "writers.tsv": "1c96ae3a16ea1f84ba12337d18616d9bb0f05126dcad1ae9f270a3983d570920",
    "run.sh": "b016f8ec39db161c2aaf444309493b867a2ec070fdda895edb6744f5d3e2fe18",
    "screen-4350.png": "ff932c1fbbc6985c845a7b3ca206f46b52d0de4b35df61d0c97f495ba7f6586d",
    "screen-4410.png": "f374ec972f7e34a9dcdaf3d84e44a91236cbe72711a14b961fed9c4558d19ee4",
    "screen-4450.png": "f374ec972f7e34a9dcdaf3d84e44a91236cbe72711a14b961fed9c4558d19ee4",
    "screen-4500.png": "f374ec972f7e34a9dcdaf3d84e44a91236cbe72711a14b961fed9c4558d19ee4",
    "screen-4650.png": "f374ec972f7e34a9dcdaf3d84e44a91236cbe72711a14b961fed9c4558d19ee4",
}
ISO_SHA = "9af44aa835cc34c06904a7fa09aa21e38df2d92e2577fa112e66b6f1daeab4d5"
TRACK_SHA = "d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb"
CUE_SHA = "0ef0f3e21612315d4a669c0a950515fb92445c7d4e1a70a2c3b15e1f7c983e77"
BINARY_SHA = "46ff54b394f015b01e7ecba6bc7105fa76656fd1c8b2549204dfe67e5f4a50f0"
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

def records(path, prefix):
    for line in path.read_text().splitlines():
        if line.startswith(prefix + " "):
            yield dict(field.split("=", 1) for field in line.split()[1:] if "=" in field)

def main():
    p = argparse.ArgumentParser(description=__doc__)
    names = ("capture", "iso", "track", "cue", "binary", "bios")
    for name in names:
        key = "FIRESTAFF_THERON_V1_GAMEPLAY_IIUP_" + name.upper()
        value = os.environ.get(key)
        p.add_argument("--" + name, default=Path(value) if value else None, type=Path)
    a = p.parse_args()
    if not any(getattr(a, name) for name in names):
        print("SKIP: private Theron JP gameplay reference is not configured.")
        return 77
    if not all(getattr(a, name) for name in names):
        p.error("configure all six reference paths or none")
    for name, digest in PINS.items():
        check(a.capture / name, digest)
    for path, digest in ((a.iso, ISO_SHA), (a.track, TRACK_SHA),
                         (a.cue, CUE_SHA), (a.binary, BINARY_SHA)):
        check(path, digest)
    check(a.bios, BIOS_MD5, "md5")
    iso = a.iso.read_bytes()
    # Source bank mapping for the recorded copies, after the 224-sector ISO offset.
    def code(bank, pc, length):
        offset = (bank - 0x68) * 0x2000 + (pc & 0x1fff) + 0x81800 - 224 * 2048
        require(offset >= 0 and offset + length <= len(iso), "source offset")
        return iso[offset:offset + length]
    require(code(0x6e, 0xc1fc, 7) == bytes.fromhex("73b42040200200"),
            "position copy is not TII $20B4,$2040,$0002")
    for pc, dest in ((0xc490, 0x27ee), (0xc495, 0x27ef),
                     (0xc49a, 0x27f0), (0xc4a0, 0x27f1)):
        require(code(0x6e, pc, 3) == bytes((0x8d, dest & 255, dest >> 8)),
                f"unexpected pose store at {pc:04x}")
    for pc in (0x44c1, 0x44d2):
        require(code(0x68, pc, 3) == bytes.fromhex("ad0010"), "pad read opcode")

    inp = [r for r in records(a.capture / "input.tsv", "pce_input_read")
           if r["frame"] == "4400" and r["raw"] == "0012"]
    require({r["cpu_pc"] for r in inp} == {"44c1", "44d2"}, "missing pad polls")
    require(all(r["scripted_mask"] == "0012" and r["module"] == "pce_fast"
                for r in inp), "pad provenance")
    writes = [r for r in records(a.capture / "writers.tsv", "main_ram_write")
              if r["logical_address"] in ("2040", "2041")]
    require([(r["logical_address"], r["value"]) for r in writes] ==
            [("2040", "03"), ("2041", "03")], "position writes")
    require(all(r["frame"] == "4408" and r["pc"] == "c1fc"
                and r["pc_mpr"] == "6e" and r["physical_pc"] == "0dc1fc"
                for r in writes), "position writer provenance")
    require(int(inp[-1]["event_sequence"]) < int(writes[0]["event_sequence"])
            < int(writes[1]["event_sequence"]), "input/write event order")
    # Pose rows start with a key/value rather than a record name.
    pose = {}
    for line in (a.capture / "pose.tsv").read_text().splitlines():
        r = dict(field.split("=", 1) for field in line.split() if "=" in field)
        pose[r["frame"]] = r
    require(pose["4399"]["active"] == "01,02,03"
            and pose["4409"]["active"] == "01,03,03", "active state")
    require(pose["4399"]["pose"] == "02,03,00,03"
            and pose["4409"]["pose"] == "03,03,00,03", "pose copy")
    require(all(pose["4409"][f"writer{i}"].startswith(f"{pc:04x}/{phys:06x}/4408/1")
                for i, pc, phys in ((0, 0xc490, 0x0dc490), (1, 0xc495, 0x0dc495),
                                    (2, 0xc49a, 0x0dc49a), (3, 0xc4a0, 0x0dc4a0))),
            "pose writer provenance")
    print("PASS: cold JP II+UP poll at 4400 precedes TII position (2,3)→(3,3) at 4408.")
    print("PASS: source pose copy and captured artifacts match; screenshots are non-atomic.")
    print("Scope: one observed move, no general movement, collision, or native parity claim.")

if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, KeyError) as exc:
        raise SystemExit(str(exc)) from exc
