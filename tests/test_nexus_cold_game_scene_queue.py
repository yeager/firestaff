"""Compare the native Nexus scene queue with the cold-boot Ymir command chain."""
import csv
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

from test_nexus_v1_vdp2_scene_gameplay_real import FILES as FRAME300_FILES

TITLE = {
    "title-hud-evidence/wram-hi.bin": "f61d104f5aff5715ef61fce7fe69d3759ae09be7a8e1a251672c3e0ced1bde39",
    "title-texture-evidence/vdp1-vram.bin": "807d5f5eb7314e58c4c1207695e0bb5752aedeac6f58999aeb21848600cda84a",
    "title-hud-evidence/vdp2-vram.bin": "de1a77427dc62457eb4b59fa0424fd25e9768ce229505445311929d3bdae405c",
    "title-hud-evidence/vdp2-cram.bin": "db282593790dec4a2bf8f76293c0458a1a140adc3351650bd56a417f0359e0de",
    "title-hud-evidence/vdp2-registers.bin": "e69d03094ef856922413e073cb9078015e52849786268d6421c7df00a655965e",
    "title-hud-evidence/vdp1-fbs.bin": "36aa629d944a26934138377b92ecd33607b42e89152e81e6c57563a842f7f8b4",
    "japanese-retail/MENU.BPK": "740ab2a864f04b89cddb172ce2560044fcc8c6a7f98ae2fe50461aa8da886636",
}
RETAIL = {
    "LEV00.DGN": "24e3b3cdf2496b53f489df456d822ba85593a67325f90dd414c6af26bf683d9a",
    "LEV01.DGN": "b359a89ffa344439b6d0d15de223f3211caa7725b13dfdb4461b579c48f06723",
    "DM.BIN": "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124",
    "STABG.BIN": "7b8e44ffd1249175da1c407993b983a26bc180204e63f9b69274014b336c6913",
}
COLD = {
    "wram-hi.bin": "7ee271fd866611263f92e972d0e7e37ff08aebbf0f5e1b4eda451d48d3c89114",
    "vdp1-vram.bin": "24d3a7c6a21e51646eb9bff023f658562f2ecffcbe66c1793c6a3520956e3611",
    "vdp1-fbs.bin": "d2805b04ea94ecbdccc834f749994b50beb4642455af8791e66aafd88e8a3dd6",
    "vdp1-command-trace.csv": "5256b07e3f0410d5fcfffd96f9f857decfd99a10c9544e56ee73cf1c65321ce0",
    "vdp2-vram.bin": "4f80838441586898fc109bcd997adf5202b597cf3542d358e075d40478c51ce7",
    "vdp2-cram.bin": "d3640f2ad55c9d1e871270ab277e57dbfecdbeb2b182a97a9b1986fcab44dd1b",
    "vdp2-registers.bin": "e853e43bfc7d73d3425c56bf9c5258217c6db63d12859d4cbf587662be0799cd",
}


def main():
    reference = os.environ.get("FIRESTAFF_NEXUS_COLD_GAME_REFERENCE_DIR")
    data = os.environ.get("FIRESTAFF_NEXUS_DATA_DIR")
    cold = os.environ.get("FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR")
    if not all((reference, data, cold)) or len(sys.argv) != 3:
        print("SKIP: cold-boot scene and reference evidence are required")
        return 77
    reference, data, cold = map(Path, (reference, data, cold))
    files = [(reference / n, h) for n, h in TITLE.items()]
    files += [(data / n, h) for n, h in RETAIL.items()]
    files += [(cold / n, h) for n, h in COLD.items()]
    files += [(reference / "frame300-scene/capture-301" / n, h)
              for n, h in FRAME300_FILES[:4]]
    if not all(p.is_file() for p, _ in files):
        print("SKIP: authentic scene reference files unavailable")
        return 77
    for path, digest in files:
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise ValueError(f"Unexpected evidence hash: {path}")
    verifier = Path(__file__).resolve().parents[1] / "scripts/verify_nexus_new_game_texture_bank.py"
    subprocess.run([sys.executable, "-B", str(verifier), str(cold), str(data / "LEV01.DGN"),
                    "--cold-boot", "--replay", sys.argv[2]], check=True)
    with tempfile.TemporaryDirectory(dir=Path.cwd()) as temp:
        temp = Path(temp)
        packets = []
        with (cold / "vdp1-command-trace.csv").open(newline="") as stream:
            for row in csv.DictReader(stream):
                if row["frame"] != "59" or int(row["word0"], 0) & 15 != 2:
                    continue
                if (int(row["local_x"], 0), int(row["local_y"], 0)) != (160, 112):
                    raise ValueError("Unexpected local origin")
                packets.append(struct.pack("<16H", *(int(row[f"word{i}"], 0) for i in range(16))))
        if len(packets) != 138:
            raise ValueError("Unexpected cold-boot draw count")
        (temp / "captured-packets.bin").write_bytes(b"".join(packets))
        env = {k: v for k, v in os.environ.items() if not k.startswith("FIRESTAFF_NEXUS_")}
        env.update({
            "FIRESTAFF_NEXUS_FRAME300_EVIDENCE_DIR": str(reference / "frame300-scene"),
            "FIRESTAFF_NEXUS_JAPANESE_MENU_BPK_FILE": str(reference / "japanese-retail/MENU.BPK"),
            "FIRESTAFF_NEXUS_STABG_FILE": str(data / "STABG.BIN"),
            "FIRESTAFF_NEXUS_NEW_GAME_CAPTURE_DIR": str(cold),
            "FIRESTAFF_NEXUS_GRID_LEVEL01": str(data / "LEV01.DGN"),
            "FIRESTAFF_NEXUS_NEW_GAME_QUEUE_CSV": str(temp / "queue.csv"),
            "FIRESTAFF_NEXUS_NEW_GAME_PACKETS": str(temp / "captured-packets.bin"),
        })
        title = reference / "title-hud-evidence"
        args = [sys.argv[1], str(title / "wram-hi.bin"), str(data / "LEV00.DGN"),
                str(data / "DM.BIN"), str(reference / "title-texture-evidence/vdp1-vram.bin"),
                *(str(title / n) for n in ("vdp2-vram.bin", "vdp2-cram.bin",
                                           "vdp2-registers.bin", "vdp1-fbs.bin"))]
        result = subprocess.run(args, env=env, capture_output=True, text=True, check=False)
        if result.returncode:
            print(result.stdout[-4000:], result.stderr[-4000:])
            return 1
        comparison = Path(__file__).resolve().parents[1] / "scripts/compare_nexus_scene_queue_trace.py"
        return subprocess.run([sys.executable, "-B", str(comparison), str(temp / "queue.csv"),
                               str(cold / "vdp1-command-trace.csv"), "--frame", "59",
                               "--require-matches", "138", "--require-ordered", "138",
                               "--require-shading", "138", "--require-packet", "138"],
                              check=False).returncode


if __name__ == "__main__":
    raise SystemExit(main())
