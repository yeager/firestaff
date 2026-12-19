"""Check Nexus camera pitch and clipping against retail Ymir captures."""
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

CAPTURES = {
    "up": ("9f8fde582bb4827cc669c9ce72629ed6e2ed43de415c51083f4d4ab4cc76d6eb",
           "e75f7fa1a222582bb536ffd6b328d8a5fed623f6f6221809d0fda6f65b934815"),
    "down": ("7fd01938ccc0ecd3f7107b8c686b017154c76595ac0e6f93f2319c3998fabcde",
             "11e5ef0d9863e593407b94106064d42c37a4499a0ecfb8662750b84fb61a93f8"),
    "up90": ("982164a1b1ff047667941ca34d653b5561642e34d31d57a3d00abf6cc161d849", None),
    "down90": ("02b174d09879f1fbf084490b7306764b65cb94ff0230026613e8e16f358fb5d4", None),
}


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_COLD_GAME_VIEW_CAPTURE_ROOT")
    if len(sys.argv) != 2 or not root or not os.environ.get("FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR"):
        return 77
    if not os.environ.get("FIRESTAFF_NEXUS_COLD_GAME_RETAIL_DIR"):
        return 77
    try:
        from PIL import Image
    except ImportError:
        return 77
    with tempfile.TemporaryDirectory(prefix="nexus-view-") as temp:
        for name, (ram_hash, image_hash) in CAPTURES.items():
            capture = Path(root) / f"ymir-cold-pitch-{name}-20261219"
            ram_path = capture / "dumps/wram-hi.bin"
            if not ram_path.is_file():
                return 77
            if digest(ram_path) != ram_hash:
                print(f"FAIL: {name} RAM hash")
                return 1
            shot = None
            if image_hash:
                shots = list((capture / "screenshots").glob("*.png"))
                if len(shots) != 1:
                    return 77
                shot = shots[0]
                if digest(shot) != image_hash:
                    print(f"FAIL: {name} screenshot hash")
                    return 1
            pose_path = Path(temp) / "pose.json"
            pixels = Path(temp) / "frame.rgb"
            env = os.environ.copy()
            env["FIRESTAFF_NEXUS_GAMEPLAY_CAPTURE_DIR"] = env["FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR"]
            env["FIRESTAFF_NEXUS_COLD_LAUNCH_COMMAND"] = "view-" + name.removesuffix("90")
            env["FIRESTAFF_NEXUS_COLD_LAUNCH_POSE_OUT"] = str(pose_path)
            env["FIRESTAFF_NEXUS_COLD_LAUNCH_STEPS"] = "89" if name.endswith("90") else "29"
            if shot:
                env["FIRESTAFF_NEXUS_COLD_LAUNCH_MOVED_RGB_OUT"] = str(pixels)
            process = subprocess.run([sys.argv[1]], env=env, capture_output=True)
            if process.returncode:
                sys.stderr.buffer.write(process.stderr)
                return 1
            camera = ram_path.read_bytes()[0x9707c:0x970a0]
            pose = json.loads(pose_path.read_text())
            if (pose["origin"] != list(struct.unpack_from(">III", camera, 12)) or
                    pose["angles"] != list(struct.unpack_from(">HHH", camera, 24))):
                print(f"FAIL: {name} camera")
                return 1
            if shot:
                # The displayed VDP1 buffer trails the final camera state.
                env["FIRESTAFF_NEXUS_COLD_LAUNCH_STEPS"] = "27"
                process = subprocess.run([sys.argv[1]], env=env, capture_output=True)
                if process.returncode:
                    return 1
                native = Image.frombytes("RGB", (320, 224), pixels.read_bytes())
                with Image.open(shot) as reference:
                    if native.resize(reference.size, Image.Resampling.NEAREST).tobytes() != reference.convert("RGB").tobytes():
                        print(f"FAIL: {name} pixels")
                        return 1
    print("PASS: Nexus pitch, limits and displayed pixels match Ymir")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
