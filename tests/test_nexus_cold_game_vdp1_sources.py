"""Check the cold-boot New Game command chain against retail DGN sources."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys

FILES = {
    "vdp1-vram.bin": "24d3a7c6a21e51646eb9bff023f658562f2ecffcbe66c1793c6a3520956e3611",
    "vdp1-command-trace.csv": "5256b07e3f0410d5fcfffd96f9f857decfd99a10c9544e56ee73cf1c65321ce0",
    "vdp1-capture-bundle.txt": "be39eed901a2a97d953fc5e76b615632a5b7739a63a940938f4c76218c22f4cc",
    "vdp-register-snapshot.txt": "f550c59149f30b3a3489ed059761d8374f9a9d0b8691340e0c5a913f54145a65",
}
LEVEL_HASH = "b359a89ffa344439b6d0d15de223f3211caa7725b13dfdb4461b579c48f06723"


def main():
    capture = os.environ.get("FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR")
    data = os.environ.get("FIRESTAFF_NEXUS_DATA_DIR")
    if not capture or not data:
        return 77
    paths = [(Path(capture) / name, digest) for name, digest in FILES.items()]
    paths.append((Path(data) / "LEV01.DGN", LEVEL_HASH))
    if not all(path.is_file() for path, _ in paths):
        return 77
    for path, digest in paths:
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            print(f"FAIL: capture or retail source hash mismatch for {path.name}")
            return 1
    analyzer = Path(__file__).resolve().parents[1] / "scripts/analyze_nexus_vdp1_dgn_command_sequence_join.py"
    result = subprocess.run([sys.executable, str(analyzer), capture, "--data-dir", data,
                             "--frame", "59", "--ymir-bundle"],
                            capture_output=True, text=True, check=False)
    expected = ("frame=59 chain_records=151", "textured_draws=138 source_matches=138 "
                "palette_matches=131 direct_color_matches=7 face_owner_matches=115",
                "bounded_failures=0 unmatched_offsets=none", "semantic_admission=blocked")
    if result.returncode or not all(item in result.stdout for item in expected):
        print("FAIL: cold-boot VDP1 source join changed", result.stderr)
        return 1
    print("PASS: 138 retail VDP1 sources and 115 face owners verified")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
