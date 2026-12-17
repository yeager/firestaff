#!/usr/bin/env python3
"""Verify Japanese marker descriptor spans and observed timer cadence."""
import csv
import hashlib
import pathlib
import struct
import sys

if len(sys.argv) != 3:
    raise SystemExit("usage: verify_nexus_title_marker_frames.py TITLE_TRACE_ROOT FRAME8037_ROOT")
root, frame_root = map(pathlib.Path, sys.argv[1:])
pins = {
    root / "retail-japan/TITLE.BIN": "51f1f18b68acf5993b00ffcb458ef2a7372b21595656f3ed5b95520c9a305fc3",
    root / "dumps/wram-hi.bin": "ef2f5b6a35488d092ba9e2dbc5f74633ea8f60946f3f2f00628b13e6546d7a48",
    root / "dumps/vdp2-cram.bin": "db282593790dec4a2bf8f76293c0458a1a140adc3351650bd56a417f0359e0de",
    root / "dumps/vdp1-command-trace.csv": "f12dfc0e0e5974b3c09b677d606801b104f98c949dbcd6fb50d04af994542daa",
    frame_root / "dumps/vdp1-vram.bin": "807d5f5eb7314e58c4c1207695e0bb5752aedeac6f58999aeb21848600cda84a",
    frame_root / "dumps/vdp2-cram.bin": "db282593790dec4a2bf8f76293c0458a1a140adc3351650bd56a417f0359e0de",
}
for path, expected in pins.items():
    if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
        raise ValueError(f"hash mismatch: {path.name}")
title = (root / "retail-japan/TITLE.BIN").read_bytes()
work = (root / "dumps/wram-hi.bin").read_bytes()
cram = (root / "dumps/vdp2-cram.bin").read_bytes()
vram = (frame_root / "dumps/vdp1-vram.bin").read_bytes()
frame_cram = (frame_root / "dumps/vdp2-cram.bin").read_bytes()
if int.from_bytes(work[0x951b4:0x951b8], "big") != 0x0604be44:
    raise ValueError("unexpected runtime descriptor table")
labels = (0x316, 0x446, 0x576, 0x6a6, 0x7d6, 0x9a6)
for i, image in enumerate(labels):
    src, size, pmod, colour, units = struct.unpack_from(">5H", work, 0x4be44 + 10*(0x330+i))
    expected_size = 0x808 if i < 4 else 0xd08
    expected_units = 32 if i < 4 else 52
    palette = (colour & 0x3f0)*2
    if (size != expected_size or pmod != 0x80 or units != expected_units or
        vram[src*8:src*8+units*8] != title[image:image+units*8] or
        frame_cram[palette:palette+32] != title[0x2f6:0x316]):
        raise ValueError(f"label descriptor mismatch {i}")
for i, sprite_id in enumerate((0x33e, 0x33e, 0x331, 0x332, 0x334)):
    packet = struct.unpack_from(">16H", vram, 0x1560 + i*32)
    desc = struct.unpack_from(">5H", work, 0x4be44 + 10*sprite_id)
    if (packet[2], packet[3], packet[4], packet[5]) != (desc[2], desc[3], desc[0], desc[1]):
        raise ValueError(f"selected menu command mismatch {i}")
frames = {}
for i in range(15):
    src, size, pmod, colour, _ = struct.unpack_from(">5H", work, 0x4be44 + 10*(0x336+i))
    image = 0xb76 + i*0x150
    palette = (colour & 0x3f0)*2
    if size != 0x318 or pmod != 0x80 or vram[src*8:src*8+288] != title[image:image+288]:
        raise ValueError(f"marker image mismatch {i}")
    if (cram[palette:palette+32] != title[image-32:image] or
        frame_cram[palette:palette+32] != title[image-32:image]):
        raise ValueError(f"marker palette mismatch {i}")
    frames[src] = i
observed = {}
with (root / "dumps/vdp1-command-trace.csv").open(newline="") as f:
    for row in csv.DictReader(f):
        frame = int(row["frame"])
        if not 7980 <= frame <= 8019:
            continue
        if (int(row["word0"], 16) & 0xc00f or int(row["word5"], 16) != 0x318 or
            int(row["word6"], 16) != 104 or int(row["word7"], 16) != 144):
            continue
        src = int(row["word4"], 16)
        if frame in observed or src not in frames:
            raise ValueError("unexpected marker command")
        observed[frame] = frames[src]
if len(observed) != 40:
    raise ValueError("incomplete marker cadence")
index, timer = 1, 4
for frame in range(7980, 8020):
    if observed[frame] != index:
        raise ValueError(f"timer mismatch at {frame}")
    timer -= 2
    if timer <= 0:
        timer += 5
        index = (index + 1) % 15
print("PASS: 15 retail image/palette spans and 40 Ymir frames match the timer rule")
print("The initial timer phase and elapsed value are inferred from the observed cadence.")
