#!/usr/bin/env python3
"""Build a shared dungeon PBR study from original generated color artwork.

Requires Pillow, NumPy and SciPy. The inferred maps are artistic approximations.
"""
import argparse
import hashlib
import json
from pathlib import Path

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets-v2/environment/shared-dungeon-pbr-v1"
SIZE = 2048
MATERIALS = {"wall": True, "floor": True, "ceiling": True, "iron-door": False}


def wrap_edges(rgb):
    """Match opposite borders with a smooth, narrow correction."""
    out = rgb.copy()
    band = 64
    weight = (0.5 + 0.5 * np.cos(np.pi * np.arange(band) / (band - 1))).astype(np.float32)
    dx = (out[:, -1] - out[:, 0]) * 0.5
    for i, w in enumerate(weight):
        out[:, i] += dx * w
        out[:, -1 - i] -= dx * w
    dy = (out[-1] - out[0]) * 0.5
    for i, w in enumerate(weight):
        out[i] += dy * w
        out[-1 - i] -= dy * w
    return np.clip(out, 0, 1)


def blur(values, radius, tiled):
    return gaussian_filter(values, radius, mode="wrap" if tiled else "nearest")


def save_rgb(path, values):
    Image.fromarray(np.uint8(np.clip(values, 0, 1) * 255 + 0.5)).save(path, compress_level=6)


def digest(path):
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def build():
    materials = {}
    maps = PACK / "maps"
    maps.mkdir(exist_ok=True)
    for name, tiled in MATERIALS.items():
        source = PACK / "sources" / f"{name}.png"
        with Image.open(source) as image:
            image = image.convert("RGB").resize((SIZE, SIZE), Image.Resampling.LANCZOS)
            rgb = np.asarray(image, dtype=np.float32) / 255
        if tiled:
            rgb = wrap_edges(rgb)
        base = maps / f"{name}_basecolor.png"
        save_rgb(base, rgb)

        # The color artwork is not a measured height field. Use its broad
        # luminance structure as an editable approximation of surface relief.
        gray = rgb[..., 0] * 0.2126 + rgb[..., 1] * 0.7152 + rgb[..., 2] * 0.0722
        smooth = blur(gray, 1.2, tiled)
        lo, hi = np.percentile(smooth, [1, 99])
        height = np.clip((smooth - lo) / max(float(hi - lo), 0.01), 0, 1)
        if tiled:
            # Keep the exported height periodic even after quantized filtering.
            height[:, -1] = height[:, 0]
            height[-1, :] = height[0, :]
            dx = (np.roll(height, -1, axis=1) - np.roll(height, 1, axis=1)) * 0.5
            dy = (np.roll(height, -1, axis=0) - np.roll(height, 1, axis=0)) * 0.5
        else:
            dy, dx = np.gradient(height)
        normal = np.stack((-dx * 9, dy * 9, np.ones_like(height)), axis=-1)
        normal /= np.linalg.norm(normal, axis=-1, keepdims=True)
        normal_path = maps / f"{name}_normal_opengl.png"
        save_rgb(normal_path, normal * 0.5 + 0.5)

        cavity = np.clip((blur(gray, 9, tiled) - gray) * 2.4, 0, 0.35)
        ao = 1 - cavity
        if name == "iron-door":
            rust = np.clip((rgb[..., 0] - rgb[..., 2] - 0.035) * 4, 0, 1)
            rough = np.clip(0.55 + rust * 0.26 + (0.5 - height) * 0.09, 0.4, 0.95)
            metal = np.clip(0.90 - rust * 0.48, 0, 1)
        else:
            rough = np.clip(0.87 + (0.5 - height) * 0.13, 0.72, 0.97)
            metal = np.zeros_like(height)
        orm = maps / f"{name}_orm.png"
        save_rgb(orm, np.stack((ao, rough, metal), axis=-1))
        height_path = maps / f"{name}_height16.png"
        Image.fromarray(np.uint16(height * 65535 + 0.5)).save(height_path, compress_level=6)

        files = [source, base, normal_path, orm, height_path]
        materials[name] = {
            "tileable": tiled,
            "source_dimensions": list(Image.open(source).size),
            "dimensions": [SIZE, SIZE],
            "files": {str(p.relative_to(PACK)): digest(p) for p in files},
        }
        print(f"Built {name}", flush=True)
    manifest = {
        "format": "firestaff-shared-dungeon-pbr-v1",
        "games": ["DM1", "CSB"],
        "color_space": {"basecolor": "sRGB", "normal_opengl": "linear",
                        "orm": "linear", "height16": "linear"},
        "orm_channels": {"R": "ambient occlusion", "G": "roughness", "B": "metallic"},
        "materials": materials,
    }
    (PACK / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")


def verify():
    manifest = json.loads((PACK / "manifest.json").read_text())
    for name, material in manifest["materials"].items():
        for relative, expected in material["files"].items():
            path = PACK / relative
            if digest(path) != expected:
                raise SystemExit(f"Checksum mismatch: {relative}")
            with Image.open(path) as image:
                size = tuple(material["source_dimensions"] if relative.startswith("sources/")
                             else material["dimensions"])
                if image.size != size:
                    raise SystemExit(f"Dimension mismatch: {relative}")
        print(f"Verified {name}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--verify", action="store_true", help="Check files against the manifest")
    args = parser.parse_args()
    verify() if args.verify else build()
