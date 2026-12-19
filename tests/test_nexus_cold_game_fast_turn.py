"""Verify Nexus double-tap turns against authenticated Ymir captures."""
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

CAPTURES = {
    "left": ("dcf82f280db07035b576c6c46f1166cdb31c4e102712c6011fcae80b1cd423c5",
             "72aa81dba52967751989918294c5cad0bd3ff6838129ef81e2aa15ea7479e886",
             "f9ffe3eacc63bd2c5431006df9c849b2cdf0270226892507307e39803c9e6ff2"),
    "right": ("ca2539f0edfc2a91695535e95880adfbab69cfe69b6356ee5672a4bd452a5d5e",
              "785f0ec6662bdae64041d2b59f6df43b743fc0c84fe5be242b18d07479824f03",
              "6443fa38e9bf1b92e64d164a1dac919e10e11ab1440395d730be6b49ad086826"),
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
    with tempfile.TemporaryDirectory(prefix="nexus-fast-turn-") as temp:
        pose_path, pixels = Path(temp) / "pose.json", Path(temp) / "frame.rgb"
        shift_path = Path(temp) / "shift.csv"
        for side, (ram_hash, image_hash, tap_hash) in CAPTURES.items():
            base = Path(root) / f"ymir-cold-fast-{side}-20261219"
            tap = Path(root) / f"ymir-cold-fast-{side}-tap-20261219"
            ram_path, tap_path = base / "dumps/wram-hi.bin", tap / "dumps/wram-hi.bin"
            shots = list((base / "screenshots").glob("*.png"))
            if not ram_path.is_file() or not tap_path.is_file() or len(shots) != 1:
                return 77
            if (digest(ram_path), digest(shots[0]), digest(tap_path)) != (ram_hash, image_hash, tap_hash):
                print(f"FAIL: fast {side} capture identity")
                return 1
            env = os.environ.copy()
            env.update(FIRESTAFF_NEXUS_GAMEPLAY_CAPTURE_DIR=env["FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR"],
                       FIRESTAFF_NEXUS_COLD_LAUNCH_COMMAND=f"fast-{side}",
                       FIRESTAFF_NEXUS_COLD_LAUNCH_POSE_OUT=str(pose_path),
                       FIRESTAFF_NEXUS_COLD_LAUNCH_SHIFT_OUT=str(shift_path),
                       FIRESTAFF_NEXUS_COLD_LAUNCH_MOVED_RGB_OUT=str(pixels))
            for steps, path, compare_pixels in ((27, ram_path, False), (25, ram_path, True),
                                                (40, tap_path, False)):
                env["FIRESTAFF_NEXUS_COLD_LAUNCH_STEPS"] = str(steps)
                process = subprocess.run([sys.argv[1]], env=env, capture_output=True)
                if process.returncode:
                    sys.stderr.buffer.write(process.stderr)
                    return 1
                if compare_pixels:
                    native = Image.frombytes("RGB", (320, 224), pixels.read_bytes())
                    with Image.open(shots[0]) as reference:
                        if native.resize(reference.size, Image.Resampling.NEAREST).tobytes() != reference.convert("RGB").tobytes():
                            print(f"FAIL: fast {side} pixels")
                            return 1
                else:
                    ram = path.read_bytes()
                    shift, _, _, far_depth = map(int, shift_path.read_text().strip().split(","))
                    if (shift != struct.unpack_from(">i", ram, 0x96884)[0] or
                            far_depth != struct.unpack_from(">i", ram, 0x970c4)[0]):
                        print(f"FAIL: fast {side} depth bounds at {steps} steps")
                        return 1
                    camera = ram[0x9707c:0x970a0]
                    pose = json.loads(pose_path.read_text())
                    if (pose["placement"] != ram[0x746e8:0x746f8].hex() or
                            pose["origin"] != list(struct.unpack_from(">III", camera, 12)) or
                            pose["angles"] != list(struct.unpack_from(">HHH", camera, 24))):
                        print(f"FAIL: fast {side} pose at {steps} steps")
                        return 1
    print("PASS: retail fast-turn poses and pixels match Ymir")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
