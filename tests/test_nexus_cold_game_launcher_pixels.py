"""Compare the native Nexus launcher scene against the authenticated Ymir frame."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile

SCREENSHOT_SHA256 = "8ede95f1fd777eda69ebcfc91d0268194e501f145306eb1fc2971ed0113a2274"


def main():
    mode = sys.argv[2] if len(sys.argv) == 3 else ""
    if len(sys.argv) not in (2, 3) or mode not in ("", "--moved", "--left", "--right", "--backward", "--strafe-left", "--strafe-right"):
        return 2
    moved = bool(mode)
    direction = mode[2:] if mode in ("--left", "--right", "--backward", "--strafe-left", "--strafe-right") else "forward"
    variable = (f"FIRESTAFF_NEXUS_COLD_GAME_{direction.upper().replace('-', '_')}_LONG_SCREENSHOT"
                if direction != "forward" else "FIRESTAFF_NEXUS_COLD_GAME_UP_LONG_SCREENSHOT"
                if moved else "FIRESTAFF_NEXUS_COLD_GAME_SCREENSHOT")
    screenshot = os.environ.get(variable)
    if (not screenshot or not Path(screenshot).is_file()
            or not os.environ.get("FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR")
            or not os.environ.get("FIRESTAFF_NEXUS_COLD_GAME_RETAIL_DIR")):
        print("SKIP: authenticated cold-launch inputs unavailable")
        return 77
    try:
        from PIL import Image
    except ImportError:
        print("SKIP: Pillow unavailable")
        return 77
    digests = {
        "strafe-left": "44ddf12b9c3a8c2f8508e71735a13a9c68139abe18697145ffc60c9ffa5a6347",
        "strafe-right": "ed860e155ec425fac91c9348a8e31c0c308b86c4a59abb9e87d31add510acbc5",
        "backward": "f885a290cdf3bb144e901609ad61aa12dc15938e2ec114ce8e13f89ceee5f07b",
        "forward": "88623ce976a090ddcd948ba870b8acd53803ad0a49bcb452cee93cc5d5a34128",
        "left": "5036a065d8b2de7dcada0b9d0f5d1bd423c8df91c626b7ab0383e680a9f59873",
        "right": "d30f54d9fef72852ca13a8ed4c3aa15b154e68fdff24f6f5f122b2e4f3b136b8",
    }
    digest = digests[direction] if moved else SCREENSHOT_SHA256
    if hashlib.sha256(Path(screenshot).read_bytes()).hexdigest() != digest:
        print("FAIL: Ymir screenshot hash mismatch")
        return 1
    with Image.open(screenshot) as image:
        reference = image.convert("RGB")
    if reference.size != (640, 448):
        print("FAIL: unexpected screenshot dimensions")
        return 1
    with tempfile.TemporaryDirectory(prefix="nexus-cold-launch-") as directory:
        output = Path(directory) / "native.rgb"
        env = os.environ.copy()
        if moved:
            # This screenshot presents the earlier VDP1 buffer. The paired
            # 30-frame capture's displayed buffer matches 27 native steps.
            env["FIRESTAFF_NEXUS_COLD_LAUNCH_STEPS"] = "27"
            env["FIRESTAFF_NEXUS_COLD_LAUNCH_MOVED_RGB_OUT"] = str(output)
        else:
            env["FIRESTAFF_NEXUS_COLD_LAUNCH_STEPS"] = "1"
            env["FIRESTAFF_NEXUS_COLD_LAUNCH_RGB_OUT"] = str(output)
        env["FIRESTAFF_NEXUS_COLD_LAUNCH_COMMAND"] = direction
        env["FIRESTAFF_NEXUS_GAMEPLAY_CAPTURE_DIR"] = env["FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR"]
        process = subprocess.run([sys.argv[1]], env=env, capture_output=True)
        if process.returncode:
            sys.stderr.buffer.write(process.stderr)
            return 1
        pixels = output.read_bytes()
    if len(pixels) != 320 * 224 * 3:
        print("FAIL: unexpected native framebuffer size")
        return 1
    native = Image.frombytes("RGB", (320, 224), pixels)
    native = native.resize(reference.size, Image.Resampling.NEAREST)
    if native.tobytes() != reference.tobytes():
        print("FAIL: native cold-launch pixels differ from Ymir")
        return 1
    print("PASS: native Nexus scene matches all 286720 Ymir screenshot pixels")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
