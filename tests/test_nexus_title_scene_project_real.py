#!/usr/bin/env python3
"""Authenticate the evidence before comparing title graph projections."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    bundle = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_BUNDLE")
    lev00 = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_LEV00")
    dm = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_DM_BIN")
    vram = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_VDP1_VRAM")
    if not all((bundle, lev00, dm, vram)) or len(sys.argv) != 2:
        print("Nexus title scene evidence not configured")
        return 77
    paths = (Path(bundle) / "wram-hi.bin", Path(lev00), Path(dm), Path(vram))
    hashes = (
        "f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39",
        "24e3b3cdf2496b53f489df456d822ba85593a67325f90dd414c6af26bf683d9a",
        "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124",
        "807d5f5eb7314e58c4c1207695e0bb5752aedeac6f58999aeb21848600cda84a",
    )
    display_paths = tuple(Path(bundle) / f"vdp2-{part}.bin"
                          for part in ("vram", "cram", "registers"))
    display_paths += (Path(bundle) / "vdp1-fbs.bin",)
    display_hashes = (
        "de1a77427dc62457eb4b59fa0424fd25e9768ce229505445311929d3bdae405c",
        "db282593790dec4a2bf8f76293c0458a1a140adc3351650bd56a417f0359e0de",
        "e69d03094ef856922413e073cb9078015e52849786268d6421c7df00a655965e",
        "36aa629d944a26934138377b92ecd33607b42e89152e81e6c57563a842f7f8b4",
    )
    paths += display_paths
    hashes += display_hashes
    for path, expected in zip(paths, hashes):
        if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
            raise ValueError(f"Unexpected SHA-256: {path}")
    # Optional independent gameplay display fixture for the composition
    # dispatch test. The title geometry and gameplay display are deliberately
    # combined only to exercise the two stages, without a parity claim.
    level11 = os.environ.get("FIRESTAFF_NEXUS_GRID_LEVEL11")
    if level11 and hashlib.sha256(Path(level11).read_bytes()).hexdigest() != (
        "59e8145166cfa3350f09c23141aad7ff5641c4d49b96eff1d898193646aa589e"
    ):
        raise ValueError(f"Unexpected LEV11 SHA-256: {level11}")
    level01 = os.environ.get("FIRESTAFF_NEXUS_GRID_LEVEL01")
    if level01 and hashlib.sha256(Path(level01).read_bytes()).hexdigest() != (
        "b359a89ffa344439b6d0d15de223f3211caa7725b13dfdb4461b579c48f06723"
    ):
        raise ValueError(f"Unexpected LEV01 SHA-256: {level01}")
    new_game = os.environ.get("FIRESTAFF_NEXUS_NEW_GAME_CAPTURE_DIR")
    if new_game:
        if not level01:
            raise ValueError("New Game capture requires FIRESTAFF_NEXUS_GRID_LEVEL01")
        verifier = Path(__file__).resolve().parents[1] / "scripts" / "verify_nexus_new_game_texture_bank.py"
        subprocess.run([sys.executable, "-B", str(verifier), new_game, level01], check=True)
    gameplay_root = os.environ.get("FIRESTAFF_NEXUS_FRAME300_EVIDENCE_DIR")
    if gameplay_root:
        from test_nexus_v1_vdp2_scene_gameplay_real import FILES
        for name, expected in FILES[:4]:
            path = Path(gameplay_root) / "capture-301" / name
            if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
                raise ValueError(f"Unexpected SHA-256: {path}")
    trace = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_COMMAND_TRACE")
    if not trace:
        return subprocess.run([sys.argv[1], *map(str, paths)], check=False).returncode
    if hashlib.sha256(Path(trace).read_bytes()).hexdigest() != (
            "f43664064a4f7aeea7aee9f1d1b3752e1636760f1d92a1b8f12107c995742362"):
        raise ValueError(f"Unexpected SHA-256: {trace}")
    # Keep temporary evidence inside the build directory.
    with tempfile.TemporaryDirectory(dir=Path.cwd()) as directory:
        queue = str(Path(directory) / "queue.csv")
        env = dict(os.environ, FIRESTAFF_NEXUS_RETAINED_QUEUE_CSV=queue)
        result = subprocess.run([sys.argv[1], *map(str, paths)], env=env, check=False)
        if result.returncode:
            return result.returncode
        comparison = Path(__file__).resolve().parents[1] / "scripts" / "compare_nexus_scene_queue_trace.py"
        return subprocess.run([sys.executable, "-B", str(comparison), queue, trace,
                               "--frame", "8037", "--require-matches", "132",
                               "--require-shading", "132", "--require-packet", "132"],
                              check=False).returncode


if __name__ == "__main__":
    sys.exit(main())
