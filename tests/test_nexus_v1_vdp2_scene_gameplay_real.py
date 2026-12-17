"""Run the bounded gameplay compositor against the pinned Ymir frame 300."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile

FILES = (
    ("dumps/vdp1-fbs.bin", "82caef1162741e5baca99e3a8747abb62bd0568df84c75cc0a781176b6636f04"),
    ("dumps/vdp2-vram.bin", "6a5660371b4814156efdb6d62f80b884b2515b1014b075366666aa1d071dd711"),
    ("dumps/vdp2-cram.bin", "faf2c8f3adbd4d89a562e28b744f772683cbbc822e0413e2088298a51a35f85a"),
    ("dumps/vdp2-registers.bin", "e26d0632deaad24ae9672eff670536749cf86ae34fdf39b7ad8e06999ee9d607"),
    ("vdp2-rendered/vdp1-300-vdp2-301-320x224.rgbx8888le", "0428f9e456ea7b211657a5a6b012f08f72ded4c73a75327edc4dc90d3e607273"),
)

def main():
    root = os.environ.get("FIRESTAFF_NEXUS_FRAME300_EVIDENCE_DIR")
    if not root:
        print("SKIP: authentic frame-300 evidence directory is unavailable")
        return 77
    paths = [Path(root) / "capture-301" / name for name, _ in FILES]
    if not all(path.is_file() for path in paths):
        print("SKIP: authentic frame-300 evidence files are unavailable")
        return 77
    for path, (_, expected) in zip(paths, FILES):
        if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
            print(f"FAIL: evidence hash mismatch: {path}")
            return 1
    if len(sys.argv) > 2:
        if not os.environ.get("FIRESTAFF_NEXUS_DATA_DIR"):
            print("SKIP: authentic retail Nexus data is unavailable")
            return 77
        with tempfile.TemporaryDirectory(
            dir=os.environ.get("FIRESTAFF_TEST_BUILD_DIR")
        ) as temp:
            words = Path(temp) / "native-vdp1-words.bin"
            env = os.environ.copy()
            env["FIRESTAFF_NEXUS_YMIR_GAMEPLAY_FRAME300_CAPTURE_DIR"] = str(
                Path(root) / "capture-301"
            )
            env["FIRESTAFF_NEXUS_YMIR_STEPPER_WORDS_OUT"] = str(words)
            replay = subprocess.run([sys.argv[2]], env=env, check=False)
            if replay.returncode:
                return replay.returncode
            return subprocess.run(
                [sys.argv[1], *map(str, paths), str(words)], check=False
            ).returncode
    return subprocess.run([sys.argv[1], *map(str, paths)], check=False).returncode

if __name__ == "__main__":
    raise SystemExit(main())
