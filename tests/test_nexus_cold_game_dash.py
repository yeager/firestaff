"""Compare retail Nexus dash state and HUD with pinned Ymir captures."""
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

CAPTURES = {
    30: ("c6ed20815a056687eb6e809f7fb42141bf755494451b793eaa7697c1fbe6d121",
         "e90e4f9d72d67d846d38bcb2ff7d04ca0aec5dcf455f480483f59af1a497fa30", 25, 22),
    60: ("984f3c42905273fbcb2eb6136b7957b2f6835924fb40ad2b794722b77d284f66",
         "f086b13637f0bfd277eb2b78935fd049b9ea53f53b1a86d99f5c87d7ad734ee8", 55, 53),
}


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_COLD_GAME_VIEW_CAPTURE_ROOT")
    if len(sys.argv) != 2 or not root or not all(os.environ.get(k) for k in (
            "FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR", "FIRESTAFF_NEXUS_COLD_GAME_RETAIL_DIR")):
        return 77
    try:
        from PIL import Image
    except ImportError:
        return 77
    with tempfile.TemporaryDirectory(prefix="nexus-dash-") as temp:
        pose_path, pixels = Path(temp) / "pose.json", Path(temp) / "frame.rgb"
        for frames, (ram_hash, image_hash, steps, display_steps) in CAPTURES.items():
            capture = Path(root) / f"ymir-cold-dash{frames}-20261219"
            ram_path = capture / "dumps/wram-hi.bin"
            shots = list((capture / "screenshots").glob("*.png"))
            if not ram_path.is_file() or len(shots) != 1:
                return 77
            if digest(ram_path) != ram_hash or digest(shots[0]) != image_hash:
                print(f"FAIL: dash {frames} capture identity")
                return 1
            ram = ram_path.read_bytes()
            if struct.unpack_from(">I", ram, 0x746dc)[0] != 0x800:
                return 1
            env = os.environ.copy()
            env.update(FIRESTAFF_NEXUS_GAMEPLAY_CAPTURE_DIR=env["FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR"],
                       FIRESTAFF_NEXUS_COLD_LAUNCH_COMMAND="dash",
                       FIRESTAFF_NEXUS_COLD_LAUNCH_POSE_OUT=str(pose_path),
                       FIRESTAFF_NEXUS_COLD_LAUNCH_MOVED_RGB_OUT=str(pixels))
            for count, check_pose in ((steps, True), (display_steps, False)):
                env["FIRESTAFF_NEXUS_COLD_LAUNCH_STEPS"] = str(count)
                process = subprocess.run([sys.argv[1]], env=env, capture_output=True)
                if process.returncode:
                    sys.stderr.buffer.write(process.stderr)
                    return 1
                if check_pose:
                    pose = json.loads(pose_path.read_text())
                    camera = ram[0x9707c:0x970a0]
                    if (pose["placement"] != ram[0x746e8:0x746f8].hex() or
                            pose["origin"] != list(struct.unpack_from(">III", camera, 12)) or
                            pose["angles"] != list(struct.unpack_from(">HHH", camera, 24))):
                        print(f"FAIL: dash {frames} pose")
                        return 1
                else:
                    native = Image.frombytes("RGB", (320, 224), pixels.read_bytes())
                    with Image.open(shots[0]) as reference:
                        if native.resize(reference.size, Image.Resampling.NEAREST).tobytes() != reference.convert("RGB").tobytes():
                            print(f"FAIL: dash {frames} pixels")
                            return 1
    print("PASS: retail dash poses and HUD match Ymir")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
