"""Compare native VDP2 composition with the pinned cold-boot New Game view."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys

FILES = {
    "vdp1-fbs.bin": "d2805b04ea94ecbdccc834f749994b50beb4642455af8791e66aafd88e8a3dd6",
    "vdp2-vram.bin": "4f80838441586898fc109bcd997adf5202b597cf3542d358e075d40478c51ce7",
    "vdp2-cram.bin": "d3640f2ad55c9d1e871270ab277e57dbfecdbeb2b182a97a9b1986fcab44dd1b",
    "vdp2-registers.bin": "e853e43bfc7d73d3425c56bf9c5258217c6db63d12859d4cbf587662be0799cd",
    "screenshot.png": "8ede95f1fd777eda69ebcfc91d0268194e501f145306eb1fc2971ed0113a2274",
}


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_COLD_GAME_DISPLAY_DIR")
    if not root or not all((Path(root) / name).is_file() for name in FILES):
        print("SKIP: cold-boot display capture unavailable")
        return 77
    try:
        from PIL import Image
    except ImportError:
        print("SKIP: Pillow unavailable")
        return 77
    for name, digest in FILES.items():
        if hashlib.sha256((Path(root) / name).read_bytes()).hexdigest() != digest:
            print(f"FAIL: capture hash mismatch for {name}")
            return 1
    with Image.open(Path(root) / "screenshot.png") as image:
        reference = image.convert("RGB")
    if reference.size != (640, 448):
        return 1
    if len(sys.argv) > 2:
        # The replay uses the captured command chain and retail textures.
        # Its output replaces the captured VDP1 framebuffer.
        data = os.environ.get("FIRESTAFF_NEXUS_DATA_DIR")
        if not data or not (Path(data) / "LEV01.DGN").is_file():
            print("SKIP: authentic retail data unavailable")
            return 77
        result = subprocess.run([sys.argv[2], "--compose"], capture_output=True, check=False)
        if result.returncode == 77:
            print("SKIP: authentic VDP1 replay inputs unavailable")
            return 77
    else:
        result = subprocess.run([sys.argv[1], root], capture_output=True, check=False)
    if result.returncode or len(result.stdout) != 320 * 224 * 3:
        print("FAIL: native composition rejected the capture")
        return 1
    composed = Image.frombytes("RGB", (320, 224), result.stdout)
    composed = composed.resize(reference.size, Image.Resampling.NEAREST)
    if composed.tobytes() != reference.tobytes():
        print("FAIL: composed pixels differ from the cold-boot screenshot")
        return 1
    print("PASS: all 286720 cold-boot screenshot pixels match")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
