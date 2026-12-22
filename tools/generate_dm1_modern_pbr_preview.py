#!/usr/bin/env python3
"""Generate and verify nine synthetic Modern DM1 PBR preview PNGs."""

import argparse
import json
import math
import struct
import zlib
from pathlib import Path

SIZE = 64
MATERIALS = ("wall", "floor", "door")
CHANNELS = ("albedo", "normal", "roughness")
ROOT = Path(__file__).resolve().parents[1] / "assets-v2/dm1/modern-pbr-preview"


def noise(x, y, seed):
    n = ((x & 63) * 73856093) ^ ((y & 63) * 19349663) ^ (seed * 83492791)
    n = (n ^ (n >> 13)) * 1274126177 & 0xFFFFFFFF
    return ((n ^ (n >> 16)) & 255) / 255.0 - 0.5


def byte(value):
    return max(0, min(255, round(value)))


def sample(material, x, y):
    fine, broad = noise(x, y, 1), noise(x // 4, y // 4, 2)
    if material == "wall":
        seam = ((x + (y // 16 & 1) * 8) & 15) < 2 or (y & 15) < 2
        height = .44 + broad * .09 + fine * .025 - (.13 if seam else 0)
        shift = broad * 15 + fine * 6 - (15 if seam else 0)
        color = (216 + shift, 207 + shift * .92, 193 + shift * .82)
        rough = .83 + fine * .07 + (.08 if seam else 0)
    elif material == "floor":
        seam = (x & 31) < 2 or ((y + (x // 32 & 1) * 16) & 31) < 2
        height = .41 + broad * .07 + fine * .035 - (.11 if seam else 0)
        shift = broad * 13 + fine * 9 - (18 if seam else 0)
        color = (207 + shift, 200 + shift * .93, 188 + shift * .85)
        rough = .88 + fine * .06 + (.06 if seam else 0)
    else:
        seam = (x & 15) < 2
        band = y in (16, 17, 47, 48)
        brass = band and (x & 15) in (4, 5, 6, 12, 13)
        grain = math.sin((x + broad * 2) * math.tau / 7) * 2.8
        height = .42 + fine * .025 + grain * .004 - (.10 if seam else 0)
        shift = fine * 9 + broad * 8 + grain - (10 if seam else 0)
        color = (151 + shift, 135 + shift * .75, 118 + shift * .6)
        rough = .68 + fine * .06 + (.10 if seam else 0)
        if band:
            color, rough, height = (163 + shift, 154 + shift, 137 + shift), .45, height + .045
        if brass:
            color, rough, height = (210 + shift, 180 + shift, 105 + shift * .5), .30, height + .02
    return height, tuple(map(byte, color)), max(.04, min(1.0, rough))


def chunk(kind, payload):
    return struct.pack(">I", len(payload)) + kind + payload + struct.pack(">I", zlib.crc32(kind + payload))


def png(pixels):
    rows = b"".join(b"\0" + bytes(pixels[y * SIZE * 4:(y + 1) * SIZE * 4]) for y in range(SIZE))
    return (b"\x89PNG\r\n\x1a\n" +
            chunk(b"IHDR", struct.pack(">IIBBBBB", SIZE, SIZE, 8, 6, 0, 0, 0)) +
            chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b""))


def fnv64(data):
    value = 14695981039346656037
    for item in data:
        value = ((value ^ item) * 1099511628211) & 0xFFFFFFFFFFFFFFFF
    return f"{value:016x}"


def generate(root):
    root.mkdir(parents=True, exist_ok=True)
    manifest = {"format": "dm1-modern-pbr-preview-1", "provenance": "authored_synthetic",
                "explicitOptIn": False, "generator": "tools/generate_dm1_modern_pbr_preview.py",
                "maps": {}}
    for material in MATERIALS:
        samples = [sample(material, x, y) for y in range(SIZE) for x in range(SIZE)]
        heights = [item[0] for item in samples]
        output = {channel: bytearray() for channel in CHANNELS}
        for y in range(SIZE):
            for x in range(SIZE):
                _, color, roughness = samples[y * SIZE + x]
                dx = heights[y * SIZE + ((x + 1) & 63)] - heights[y * SIZE + ((x - 1) & 63)]
                dy = heights[((y + 1) & 63) * SIZE + x] - heights[((y - 1) & 63) * SIZE + x]
                strength = 1.1 if material != "door" else .75
                nx, ny, nz = -dx * strength, -dy * strength, 1.0
                length = math.sqrt(nx * nx + ny * ny + nz * nz)
                normal = tuple(byte((v / length * .5 + .5) * 255) for v in (nx, ny, nz))
                value = byte(roughness * 255)
                output["albedo"].extend((*color, 255))
                output["normal"].extend((*normal, 255))
                output["roughness"].extend((value, value, value, 255))
        manifest["maps"][material] = {}
        for channel in CHANNELS:
            name = f"{material}_{channel}.png"
            data = png(output[channel])
            (root / name).write_bytes(data)
            manifest["maps"][material][channel] = {
                "path": name, "width": SIZE, "height": SIZE, "fnv1a64": fnv64(data)}
    (root / "pbr_preview_manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")


def verify(root):
    manifest = json.loads((root / "pbr_preview_manifest.json").read_text())
    if (manifest.get("format") != "dm1-modern-pbr-preview-1" or
            manifest.get("provenance") != "authored_synthetic" or
            manifest.get("explicitOptIn") is not False):
        raise ValueError("unexpected preview manifest metadata")
    for material in MATERIALS:
        for channel in CHANNELS:
            spec = manifest["maps"][material][channel]
            if (spec["path"] != f"{material}_{channel}.png" or
                    spec["width"] != SIZE or spec["height"] != SIZE):
                raise ValueError("unexpected map descriptor")
            data = (root / spec["path"]).read_bytes()
            if (len(data) > 16 * 1024 * 1024 or fnv64(data) != spec["fnv1a64"] or
                    data[:8] != b"\x89PNG\r\n\x1a\n" or
                    struct.unpack_from(">II", data, 16) != (SIZE, SIZE)):
                raise ValueError(f"changed or invalid map: {spec['path']}")
    return manifest


def emit_c(root, manifest):
    print("/* Preview only. Set explicitOptIn to 1 after operator review. */")
    print("Dm1ModernPbrAdmission admission = {")
    print(" .explicitOptIn = 0,")
    print(" .provenance = DM1_MODERN_PBR_PROVENANCE_AUTHORED_SYNTHETIC,")
    print(" .maps = {")
    for material in MATERIALS:
        print("  {")
        for channel in CHANNELS:
            spec = manifest["maps"][material][channel]
            path = json.dumps(str((root / spec["path"]).resolve()))
            print(f"   {{{path}, UINT64_C(0x{spec['fnv1a64']}), {SIZE}, {SIZE}}},")
        print("  },")
    print(" }")
    print("};")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument("--verify", action="store_true")
    parser.add_argument("--emit-c", action="store_true",
                        help="print a disabled C admission descriptor after verification")
    args = parser.parse_args()
    if not args.verify:
        generate(args.root)
    manifest = verify(args.root)
    if args.emit_c:
        emit_c(args.root, manifest)
        raise SystemExit(0)
    print(f"Verified nine synthetic PBR maps in {args.root}")
