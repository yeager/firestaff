#!/usr/bin/env python3
"""Read-only verification of the bounded Japanese title NBG0 source rectangles."""
import csv
import hashlib
import pathlib
import sys

if len(sys.argv) != 2:
    raise SystemExit("usage: verify_nexus_title_nbg0_rectangles.py EVIDENCE_ROOT")
root = pathlib.Path(sys.argv[1])
pins = {
    "retail-japan/TITLE.BIN": "51f1f18b68acf5993b00ffcb458ef2a7372b21595656f3ed5b95520c9a305fc3",
    "dumps/sh2-memory-read-trace.csv": "5589ed2abea7fdd9fb4ad13f241a8ccfa47e8dfdcb5c0bcd8e608d3a65b1be97",
    "dumps/sh2-memory-read-register-snapshots.csv": "a7a0cad727f4d6f278cfc7f552399d17069234aa3bf136b3930591134b4097a0",
    "dumps/vdp2-memory-write-trace.csv": "0bbd1cf1b9d6a235091cf96acb0ed2b94bfb210278fad370757d6a21aa6eeda7",
    "dumps/wram-hi.bin": "ef2f5b6a35488d092ba9e2dbc5f74633ea8f60946f3f2f00628b13e6546d7a48",
    "dumps/sh2-vdp2-write-trace.csv": "b25ca8866a75721c366b44cee1ba2703dea34f4ffe9232650de0f50ef8cec48f",
    "dumps/vdp2-cram.bin": "db282593790dec4a2bf8f76293c0458a1a140adc3351650bd56a417f0359e0de",
    "dumps/vdp2-vram.bin": "de1a77427dc62457eb4b59fa0424fd25e9768ce229505445311929d3bdae405c",
}
for name, expected in pins.items():
    h = hashlib.sha256()
    with (root / name).open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    if h.hexdigest() != expected:
        raise ValueError(f"hash mismatch: {name}")
source = (root / "retail-japan/TITLE.BIN").read_bytes()
vram = (root / "dumps/vdp2-vram.bin").read_bytes()
# Frame, source offset, VRAM offset, width, height. Source rows are packed.
rectangles = [
    (6893, 0x2526, 0x1008, 304, 104),
    (7715, 0xa2b6, 0xf650, 160, 28),
    (7715, 0xb646, 0xd008, 304, 22),
    (7715, 0xd276, 0x18020, 256, 16),
]
workram = (root / "dumps/wram-hi.bin").read_bytes()
expected = {}
final = bytearray(len(vram))
last_source = {}
for frame, off, dest, width, height in rectangles:
    if workram[0xa9d80 + off:0xa9d80 + off + width * height] != source[off:off + width * height]:
        raise ValueError(f"WorkRAM source mismatch at {off:#x}")
    for y in range(height):
        for x in range(width):
            d, s = dest + y * 512 + x, off + y * width + x
            expected[frame, d] = s
            final[d] = source[s]
            last_source[d] = (frame, s)
observed = {}
duplicates = 0
with (root / "dumps/sh2-memory-read-register-snapshots.csv").open(newline="") as f, \
     (root / "dumps/sh2-memory-read-trace.csv").open(newline="") as trace:
    for row, read in zip(csv.DictReader(f), csv.DictReader(trace)):
        frame = int(row["vdp1_frame"])
        if frame not in (6893, 7715):
            continue
        if int(row["instruction_pc"], 16) != 0x06023124:
            raise ValueError("unexpected instruction")
        if (row["address"] != read["address"] or
            row["vdp1_frame"] != read["vdp1_frame"] or
            int(read["caller_target"], 16) != 0x06023108):
            raise ValueError("unexpected caller")
        s = int(row["r5"], 16) - 0x060a9d80
        d = int(row["r4"], 16) - 0x25e00000
        key = frame, d
        if key in observed:
            duplicates += 1
        observed[key] = s
if observed != expected:
    raise ValueError("register address map differs from rectangles")
print(f"SH2 distinct mappings={len(observed)} duplicate_reads={duplicates}")
last_write = {}
visible = {y * 512 + x for y in range(224) for x in range(320)}
with (root / "dumps/vdp2-memory-write-trace.csv").open(newline="") as f:
    for row in csv.DictReader(f):
        if row["memory"] != "VRAM":
            continue
        frame = int(row["vdp1_frame"])
        d, n, value = int(row["address"], 16), int(row["width"]), int(row["value"], 16)
        for i in range(n):
            if d + i in visible:
                last_write[d + i] = frame, (value >> (8 * (n - 1 - i))) & 255
nonzero = [d for d in visible if vram[d]]
for d in nonzero:
    frame, offset = last_source[d]
    if last_write.get(d) != (frame, source[offset]) or vram[d] != source[offset]:
        raise ValueError(f"source/write mismatch at {d:#x}")
mismatch = sum(final[d] != vram[d] for d in visible)
if mismatch:
    raise ValueError(f"{mismatch} visible bytes differ")
if final[:0x20000] != vram[:0x20000]:
    raise ValueError("the complete NBG0 bitmap differs from the endpoint")
print(f"NBG0 bytes={0x20000} exact={0x20000}")
print(f"visible bytes={len(visible)} exact={len(visible)} nonzero last-write joins={len(nonzero)}")
print("Source addresses are inferred from the verified RAM/file alignment.")
print("Zero-byte final state includes separate clear writes; the SH2 copy skips zero.")

palette = source[0x2326:0x2526]
cram = (root / "dumps/vdp2-cram.bin").read_bytes()
if cram[:512] != palette:
    raise ValueError("title palette differs from CRAM")
writes = []
with (root / "dumps/sh2-vdp2-write-trace.csv").open(newline="") as f:
    for row in csv.DictReader(f):
        if (row["origin"] == "cpu" and row["instruction_pc"] and
            int(row["instruction_pc"], 16) == 0x060856ec and
            int(row["vdp1_frame"]) == 6893 and
            0x05f00000 <= int(row["address"], 16) < 0x05f00200):
            writes.append((int(row["address"], 16), int(row["width"]),
                           int(row["value"], 16)))
if len(writes) != 256:
    raise ValueError("unexpected palette write count")
for i, (address, width, value) in enumerate(writes):
    if (address != 0x05f00000 + 2 * i or width != 2 or
        value != int.from_bytes(palette[2*i:2*i+2], "big")):
        raise ValueError(f"palette write mismatch at word {i}")
print("CRAM first bank: 256 ordered SH2 word writes match TITLE.BIN and endpoint")
print("The live source pointer is inferred from the matching WorkRAM snapshot.")
