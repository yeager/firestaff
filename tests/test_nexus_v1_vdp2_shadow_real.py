#!/usr/bin/env python3
"""Check VDP2 shadows against authenticated paired Ymir captures."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys

FIXTURES = {
    "title-hud-evidence": (
        "f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39",
        "e69d03094ef856922413e073cb9078015e52849786268d6421c7df00a655965e",
    ),
    "new-game-control": (
        "06fac81b301048a6ff958a983c463eca2222791870861653b538542ec9a0ea11",
        "e853e43bfc7d73d3425c56bf9c5258217c6db63d12859d4cbf587662be0799cd",
    ),
    "moved-up": (
        "56da81bd326ccf9483a71e8517b2d6ca76a3e7de0079f8a622f6b4893571d535",
        "e853e43bfc7d73d3425c56bf9c5258217c6db63d12859d4cbf587662be0799cd",
    ),
    "turn-viewport-evidence": (
        "7dee47cc9bb39267cea7f2e0f6f6a675a3d8120a629c7a0d35f52a5f14b987d6",
        "e853e43bfc7d73d3425c56bf9c5258217c6db63d12859d4cbf587662be0799cd",
    ),
}


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_VDP2_SHADOW_FIXTURES")
    if not root or len(sys.argv) != 2:
        print("Nexus VDP2 shadow captures not configured")
        return 77
    for name, hashes in FIXTURES.items():
        paths = [Path(root) / name / file for file in ("wram-hi.bin", "vdp2-registers.bin")]
        for path, digest in zip(paths, hashes):
            if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
                raise ValueError(f"Unexpected SHA-256: {path}")
        subprocess.run([sys.argv[1], *map(str, paths)], check=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
