"""Compare Nexus camera return after release with retail Ymir captures."""
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

CAPTURES = {
    "up-40": "0038414a8e60bad2b58a83ebc7a937966a9d028b8af6cd0f8a34489e41339f1e",
    "up-50": "809d14b91d333993dfda2daad892e1d5ff26a55b3c13c4f6f746ea1c0ec16de0",
    "up-65": "1f51aeacea4c37a9b5eb3a90dc3d3e99dec961e0ed0b76055058d12ec1046191",
    "down-40": "5b69f4ad76f6fb7f2d19a67ee7b8cad08262ab96d52ced67b80ae2700e7d3040",
    "down-50": "1ae058ffc461e552291d177840584ebca6f2eba5bd4aab7b665b8b4d11cd3dfb",
    "down-65": "92bdc2d08e58b23bd19ab97c7dcdc9105d94fc3561ced673a24b3c0925a201de",
}
FRAMES = {
    "up-40": "de767d6f1f19faba40933072dd31d2a0cf4544e1dbed73fa44c1f026d1effdea",
    "down-40": "546f9f939d64251dab29807368a80c7017ee3bd72ff22c4ab06135be10e1a3f0",
    "up-50": "8ede95f1fd777eda69ebcfc91d0268194e501f145306eb1fc2971ed0113a2274",
    "down-50": "8ede95f1fd777eda69ebcfc91d0268194e501f145306eb1fc2971ed0113a2274",
}
def main():
    root = os.environ.get("FIRESTAFF_NEXUS_PITCH_RELEASE_CAPTURE_ROOT")
    if len(sys.argv) != 2 or not root or not all(os.environ.get(key) for key in (
            "FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR", "FIRESTAFF_NEXUS_COLD_GAME_RETAIL_DIR")):
        return 77
    try:
        from PIL import Image
    except ImportError:
        return 77
    with tempfile.TemporaryDirectory(prefix="nexus-pitch-release-") as temp:
        pose_path = Path(temp) / "pose.json"
        depth_path = Path(temp) / "depth.csv"
        rgb_path = Path(temp) / "frame.rgb"
        for name, digest in CAPTURES.items():
            path = Path(root) / name / "wram-hi.bin"
            if not path.is_file():
                return 77
            ram = path.read_bytes()
            if len(ram) != 0x100000 or hashlib.sha256(ram).hexdigest() != digest:
                print(f"FAIL: {name} capture identity")
                return 1
            side, frames = name.split("-")
            env = os.environ.copy()
            env.update(FIRESTAFF_NEXUS_GAMEPLAY_CAPTURE_DIR=env["FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR"],
                       FIRESTAFF_NEXUS_COLD_LAUNCH_COMMAND=f"view-{side}-release",
                       FIRESTAFF_NEXUS_COLD_LAUNCH_STEPS=str(int(frames) - 1),
                       FIRESTAFF_NEXUS_COLD_LAUNCH_POSE_OUT=str(pose_path),
                       FIRESTAFF_NEXUS_COLD_LAUNCH_DEPTH_OUT=str(depth_path))
            result = subprocess.run([sys.argv[1]], env=env, capture_output=True)
            if result.returncode:
                sys.stderr.buffer.write(result.stderr)
                return 1
            pose = json.loads(pose_path.read_text())
            expected_depths = (struct.unpack_from(">i", ram, 0x96880)[0],
                               struct.unpack_from(">i", ram, 0x970c0)[0])
            if tuple(map(int, depth_path.read_text().strip().split(","))) != expected_depths:
                print(f"FAIL: {name} depth history")
                return 1
            camera = ram[0x9707c:0x970a0]
            if (pose["origin"] != list(struct.unpack_from(">III", camera, 12)) or
                    pose["angles"] != list(struct.unpack_from(">HHH", camera, 24))):
                print(f"FAIL: {name} camera")
                return 1
            if name in FRAMES:
                frame_path = Path(root) / name / "frame.png"
                if not frame_path.is_file():
                    return 77
                if hashlib.sha256(frame_path.read_bytes()).hexdigest() != FRAMES[name]:
                    print(f"FAIL: {name} screenshot identity")
                    return 1
                # The displayed buffer trails the camera by two capture frames.
                env["FIRESTAFF_NEXUS_COLD_LAUNCH_STEPS"] = str(int(frames) - 3)
                env["FIRESTAFF_NEXUS_COLD_LAUNCH_MOVED_RGB_OUT"] = str(rgb_path)
                result = subprocess.run([sys.argv[1]], env=env, capture_output=True)
                if result.returncode:
                    sys.stderr.buffer.write(result.stderr)
                    return 1
                native = Image.frombytes("RGB", (320, 224), rgb_path.read_bytes())
                with Image.open(frame_path) as reference:
                    reference = reference.convert("RGB")
                    if reference.size != (640, 448):
                        print(f"FAIL: {name} screenshot dimensions")
                        return 1
                    reference = reference.resize(native.size, Image.Resampling.NEAREST)
                    for y in range(224):
                        for x in range(320):
                            if native.getpixel((x, y)) != reference.getpixel((x, y)):
                                print(f"FAIL: {name} pixel {(x, y)}")
                                return 1
    print("PASS: six camera states and four pixel-exact frames")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
