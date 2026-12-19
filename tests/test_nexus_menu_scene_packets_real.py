#!/usr/bin/env python3
"""Compare the source-projected menu scene with the retained Ymir packets."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile


CAPTURE = {
    "wram-hi.bin": "0ebd4f2cc43c4ff9af8d4790a267180e37d6e85e1f98fb599262fcd56171eaf7",
    "vdp1-vram.bin": "49bf5ba69310125baad9b2f002fc1de1dafd9c9ec2bab5308a899a9737901eeb",
    "vdp1-fbs.bin": "2dc15ef07aaacd89a00af18fe3e0bf3677bdb626f3a852f37820eb29bc9ce1ce",
    "vdp2-vram.bin": "de1a77427dc62457eb4b59fa0424fd25e9768ce229505445311929d3bdae405c",
    "vdp2-cram.bin": "db282593790dec4a2bf8f76293c0458a1a140adc3351650bd56a417f0359e0de",
    "vdp2-registers.bin": "e69d03094ef856922413e073cb9078015e52849786268d6421c7df00a655965e",
    "vdp1-command-trace.csv": "f7afffcaa726059f71c543867f6e693d15f8bdc141500640db6beb57813875a9",
    "vdp1-capture-bundle.txt": "4f9b017e8ef9002b6696b324d65e0326f140577d37f96051dd2c2e09e5582482",
}
RETAIL = {
    "LEV00.DGN": "24e3b3cdf2496b53f489df456d822ba85593a67325f90dd414c6af26bf683d9a",
    "DM.BIN": "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124",
}


def main():
    capture = os.environ.get("FIRESTAFF_NEXUS_MENU_CAPTURE_DIR")
    retail = os.environ.get("FIRESTAFF_NEXUS_MENU_RETAIL_DIR")
    if not capture or not retail or len(sys.argv) != 2:
        print("Nexus menu packet evidence not configured")
        return 77
    capture, retail = Path(capture).resolve(), Path(retail).resolve()
    for root, files in ((capture, CAPTURE), (retail, RETAIL)):
        for name, digest in files.items():
            path = root / name
            if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
                raise ValueError(f"Unexpected SHA-256: {path}")
    comparator = Path(__file__).resolve().parents[1] / "scripts/compare_nexus_scene_queue_trace.py"
    with tempfile.TemporaryDirectory(dir=Path.cwd()) as directory:
        queue = str(Path(directory) / "queue.csv")
        env = {k: v for k, v in os.environ.items() if not k.startswith("FIRESTAFF_NEXUS_")}
        env.update(FIRESTAFF_NEXUS_RETAINED_QUEUE_CSV=queue,
                   FIRESTAFF_NEXUS_RETAINED_QUEUE_ONLY="1")
        paths = (capture / "wram-hi.bin", retail / "LEV00.DGN", retail / "DM.BIN",
                 *(capture / name for name in ("vdp1-vram.bin", "vdp2-vram.bin",
                    "vdp2-cram.bin", "vdp2-registers.bin", "vdp1-fbs.bin")))
        subprocess.run([sys.argv[1], *map(str, paths)], env=env, check=True)
        return subprocess.run([
            sys.executable, "-B", str(comparator), queue, str(capture / "vdp1-command-trace.csv"),
            "--frame", "8050", "--vdp1-vram", str(capture / "vdp1-vram.bin"),
            "--require-matches", "132", "--require-ordered", "124",
            "--require-shading", "132", "--require-packet", "132",
            "--require-bucket-order",
        ], check=False).returncode


if __name__ == "__main__":
    sys.exit(main())
