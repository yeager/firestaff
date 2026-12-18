#!/usr/bin/env python3
"""Compare the gameplay compositor with paired, pinned Ymir movement screenshots."""
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import zlib

COMMON = {
    "vdp2-vram.bin": "4f80838441586898fc109bcd997adf5202b597cf3542d358e075d40478c51ce7",
    "vdp2-cram.bin": "3af75bcaa5ef07abadb7f2365df929f71dcfe58cd43c66cb036ad84ef2b48517",
    "vdp2-registers.bin": "e853e43bfc7d73d3425c56bf9c5258217c6db63d12859d4cbf587662be0799cd",
}
PAIRS = {
    "control": (
        "8ede95f1fd777eda69ebcfc91d0268194e501f145306eb1fc2971ed0113a2274",
        "d38b9b7128ef22e78346696f83fd1a7ae4c92ecfcba73aed95786d5125af9e90",
    ),
    "up": (
        "fd11814996ee6c15dd363963771c839eee84396e5bbcdefbadcf513147f8af66",
        "476f02c719d49f7f7bd22e43d477345b77dc1929534932ec19ba176e97476fcc",
    ),
}
VIEWPORTS = {
    "travel": (
        "fd11814996ee6c15dd363963771c839eee84396e5bbcdefbadcf513147f8af66",
        "476f02c719d49f7f7bd22e43d477345b77dc1929534932ec19ba176e97476fcc",
    ),
    "turn": (
        "215ca1814a21e4d053dde7f6b0417469f5f09a78d8d314bb2ca04e2832e6ac63",
        "5ec8f592c40987d15bc369f44bec2ad98e2bb331467c97fc7e2254fa764ff2a4",
    ),
}


def pinned(path, digest):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f"Evidence hash mismatch: {path}")
    return data


def paeth(a, b, c):
    p = a + b - c
    da, db, dc = abs(p - a), abs(p - b), abs(p - c)
    return a if da <= db and da <= dc else b if db <= dc else c


def screenshot_rgba(data):
    """Decode the pinned 8-bit RGBA PNG and remove its exact 2x scaling."""
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError("Invalid PNG signature")
    pos, compressed, header = 8, bytearray(), None
    while pos < len(data):
        size = struct.unpack_from(">I", data, pos)[0]
        kind = data[pos + 4:pos + 8]
        payload = data[pos + 8:pos + 8 + size]
        if len(payload) != size:
            raise ValueError("Truncated PNG")
        if kind == b"IHDR":
            header = struct.unpack(">IIBBBBB", payload)
        elif kind == b"IDAT":
            compressed.extend(payload)
        elif kind == b"IEND":
            break
        pos += size + 12
    if header != (640, 448, 8, 6, 0, 0, 0):
        raise ValueError(f"Unexpected screenshot format: {header}")
    raw = zlib.decompress(compressed)
    stride = 640 * 4
    if len(raw) != (stride + 1) * 448:
        raise ValueError("Unexpected PNG scanline size")
    previous = bytearray(stride)
    rows = []
    for y in range(448):
        start = y * (stride + 1)
        mode = raw[start]
        row = bytearray(raw[start + 1:start + 1 + stride])
        if mode > 4:
            raise ValueError("Unknown PNG filter")
        for i in range(stride):
            a = row[i - 4] if i >= 4 else 0
            b = previous[i]
            c = previous[i - 4] if i >= 4 else 0
            prediction = (0, a, b, (a + b) // 2, paeth(a, b, c))[mode]
            row[i] = (row[i] + prediction) & 255
        rows.append(row)
        previous = row
    result = bytearray()
    for y in range(0, 448, 2):
        for x in range(0, 640, 2):
            pixel = rows[y][x * 4:x * 4 + 4]
            for yy, xx in ((y, x + 1), (y + 1, x), (y + 1, x + 1)):
                if rows[yy][xx * 4:xx * 4 + 4] != pixel:
                    raise ValueError("Screenshot is not an exact 2x image")
            result.extend(pixel)
    return result


def main():
    viewport = len(sys.argv) > 3 and sys.argv[3] == "--viewport"
    pairs = VIEWPORTS if viewport else PAIRS
    root = os.environ.get("FIRESTAFF_NEXUS_VIEWPORT_SCREENSHOT_DIR" if viewport
                          else "FIRESTAFF_NEXUS_MOVEMENT_WRITER_CAPTURE_DIR")
    if not root:
        print("SKIP: paired Ymir movement capture unavailable")
        return 77
    root = Path(root)
    def dumps(name):
        return root / name if viewport else root / name / "dumps"

    common = dict(COMMON)
    if viewport:
        common["vdp2-cram.bin"] = "83b32a3a620e189144fe5369af228931fb403fb3b5651e545693b1ea924aa7c7"
    for name in pairs:
        paths = [root / name / "screenshot.png", dumps(name) / "vdp1-fbs.bin"]
        paths.extend(dumps(name) / f for f in common)
        if not all(p.is_file() for p in paths):
            print("SKIP: paired Ymir movement files unavailable")
            return 77
    with tempfile.TemporaryDirectory(dir=sys.argv[2]) as temporary:
        for name, (png_hash, fbs_hash) in pairs.items():
            directory = root / name
            image = screenshot_rgba(pinned(directory / "screenshot.png", png_hash))
            fbs = dumps(name) / "vdp1-fbs.bin"
            pinned(fbs, fbs_hash)
            for filename, digest in common.items():
                pinned(dumps(name) / filename, digest)
            reference = Path(temporary) / (name + ".rgba")
            reference.write_bytes(image)
            result = subprocess.run([
                sys.argv[1], str(fbs),
                *(str(dumps(name) / f) for f in common),
                str(reference), "--reference",
            ], check=False)
            if result.returncode:
                return result.returncode
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, struct.error, zlib.error) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        raise SystemExit(1)
