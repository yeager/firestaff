#!/usr/bin/env python3
"""Build and verify an offline DM2 cavern PBR study outside Git."""

import argparse
import hashlib
import importlib.util
import json
import shutil
import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
SOURCE_PACK = ROOT / "assets-v2/environment/dm2-cavern-pbr-v1"
DEFAULT_OUTPUT = ROOT / ".codex-scratch/generated-3d-materials/dm2-cavern-pbr-v1"
SHARED_GENERATOR = ROOT / "tools/generate_shared_dungeon_pbr.py"


def sha256(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def verify_sources():
    manifest = json.loads((SOURCE_PACK / "source_manifest.json").read_text())
    for name, expected in manifest["sources"].items():
        path = SOURCE_PACK / "sources" / name
        if sha256(path) != expected:
            raise SystemExit(f"Source checksum mismatch: {name}")
        with Image.open(path) as image:
            if image.size != tuple(manifest["source_dimensions"]) or image.mode != "RGB":
                raise SystemExit(f"Source format mismatch: {name}")
    print("Verified DM2 cavern source images")


def shared_module():
    sys.dont_write_bytecode = True
    spec = importlib.util.spec_from_file_location("shared_dungeon_pbr", SHARED_GENERATOR)
    if spec is None or spec.loader is None:
        raise SystemExit("Shared dungeon PBR generator is unavailable")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def configure_shared(output):
    module = shared_module()
    module.PACK = output
    module.MATERIALS = {"wall": True, "floor": True, "bluegray-metal": False}
    return module


def finish_tiled_edges(module, output):
    """Keep generated color, normal and ORM samples continuous at UV wrap."""
    for name in ("wall", "floor"):
        for suffix in ("basecolor", "normal_opengl", "orm"):
            path = output / "maps" / f"{name}_{suffix}.png"
            values = module.np.asarray(Image.open(path).convert("RGB"),
                                          dtype=module.np.float32) / 255.0
            values = module.wrap_edges(values)
            if suffix == "normal_opengl":
                vectors = values * 2.0 - 1.0
                vectors /= module.np.linalg.norm(vectors, axis=-1,
                                                   keepdims=True)
                values = vectors * 0.5 + 0.5
            pixels = module.np.uint8(module.np.clip(values, 0, 1) * 255 + 0.5)
            pixels[:, -1] = pixels[:, 0]
            pixels[-1, :] = pixels[0, :]
            Image.fromarray(pixels).save(path, compress_level=6)


def finish_metal_response(module, output):
    """Apply a steel response to the non-repeating blue-gray panel."""
    np = module.np
    path = output / "maps/bluegray-metal_orm.png"
    with Image.open(path) as image:
        orm = np.array(image.convert("RGB"))
    with Image.open(output / "maps/bluegray-metal_basecolor.png") as image:
        rgb = np.asarray(image.convert("RGB"), dtype=np.float32) / 255.0
    rust = np.clip((rgb[..., 0] - rgb[..., 2] + 0.02) * 5.0, 0, 1)
    orm[..., 1] = np.uint8(np.clip(0.52 + rust * 0.3, 0, 1) * 255 + 0.5)
    orm[..., 2] = np.uint8(np.clip(0.9 - rust * 0.6, 0, 1) * 255 + 0.5)
    Image.fromarray(orm).save(path, compress_level=6)


def verify_tiled_edges(module, output):
    for name in ("wall", "floor"):
        for suffix in ("basecolor", "normal_opengl", "orm", "height16"):
            path = output / "maps" / f"{name}_{suffix}.png"
            with Image.open(path) as image:
                pixels = module.np.asarray(image)
            if not (pixels[:, 0] == pixels[:, -1]).all() or \
                    not (pixels[0] == pixels[-1]).all():
                raise SystemExit(f"Tiled edge mismatch: {path.name}")
    print("Verified tiled DM2 map edges")


def verify_material_response(module, output):
    np = module.np
    for name in ("wall", "floor", "bluegray-metal"):
        with Image.open(output / "maps" / f"{name}_orm.png") as image:
            orm = np.asarray(image.convert("RGB"))
        metallic = orm[..., 2]
        if name == "bluegray-metal":
            if float(np.mean(metallic)) < 128 or np.ptp(orm[..., 1]) == 0:
                raise SystemExit("Metal response is missing")
        elif np.any(metallic):
            raise SystemExit(f"Unexpected metallic response: {name}")
    print("Verified DM2 material responses")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--verify", action="store_true", help="verify generated maps")
    parser.add_argument("--out", type=Path, default=DEFAULT_OUTPUT,
                        help="directory for generated maps and manifest")
    args = parser.parse_args()
    verify_sources()
    output = args.out.resolve()
    module = configure_shared(output)
    if args.verify:
        manifest = json.loads((output / "manifest.json").read_text())
        if manifest.get("format") != "firestaff-dm2-cavern-pbr-v1" or \
                manifest.get("games") != ["DM2"]:
            raise SystemExit("DM2 generated manifest identity mismatch")
        module.verify()
        verify_tiled_edges(module, output)
        verify_material_response(module, output)
        return
    sources = output / "sources"
    sources.mkdir(parents=True, exist_ok=True)
    for name in ("wall", "floor", "bluegray-metal"):
        shutil.copyfile(SOURCE_PACK / "sources" / f"{name}.png",
                        sources / f"{name}.png")
    module.build()
    finish_tiled_edges(module, output)
    finish_metal_response(module, output)
    manifest_path = output / "manifest.json"
    manifest = json.loads(manifest_path.read_text())
    metal_orm = output / "maps/bluegray-metal_orm.png"
    manifest["materials"]["bluegray-metal"]["files"][f"maps/{metal_orm.name}"] = sha256(metal_orm)
    for name in ("wall", "floor"):
        for suffix in ("basecolor", "normal_opengl", "orm"):
            path = output / "maps" / f"{name}_{suffix}.png"
            manifest["materials"][name]["files"][f"maps/{path.name}"] = sha256(path)
    manifest["format"] = "firestaff-dm2-cavern-pbr-v1"
    manifest["games"] = ["DM2"]
    manifest["scope"] = "V2.2 offline art study; not bound to runtime"
    manifest_path.write_text(json.dumps(manifest, indent=2) + "\n")
    module.verify()
    verify_tiled_edges(module, output)
    verify_material_response(module, output)


if __name__ == "__main__":
    main()
