#!/usr/bin/env python3
"""Authenticate the evidence before comparing title graph projections."""
import csv
import hashlib
import json
import struct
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
    # The complete retail directory and this capture also supply the title
    # resources. Exercise the published source composition when available.
    retail = os.environ.get("FIRESTAFF_NEXUS_RETAIL_DIRECTORY")
    if retail:
        title_bin = Path(retail) / "TITLE.BIN"
        title_cg = Path(retail) / "TITLE.CG"
        display_vram = Path(bundle) / "vdp1-vram.bin"
        if all(path.is_file() for path in (title_bin, title_cg, display_vram)):
            os.environ.setdefault("FIRESTAFF_NEXUS_JAPANESE_TITLE_BIN", str(title_bin))
            os.environ.setdefault("FIRESTAFF_NEXUS_JAPANESE_TITLE_CG", str(title_cg))
            os.environ.setdefault("FIRESTAFF_NEXUS_YMIR_TITLE_DISPLAY_VRAM", str(display_vram))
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
    low_ram = os.environ.get("FIRESTAFF_NEXUS_TITLE_LOW_RAM")
    display_capture = os.environ.get("FIRESTAFF_NEXUS_SCENE_DISPLAY_CAPTURE_DIR")
    if display_capture:
        display_hashes = {
            "wram-hi.bin": "8028c4bda7b150ee75212c7c11965029df1a89c411f498f7a354dfded748c44f",
            "vdp2-vram.bin": "b5f11a21e340e86bc62876994690c76b5c017ffe95e189b8a0cbebd3b5d334ea",
            "vdp2-cram.bin": "e7185cd727ece6c38ba3e711b76c180e45b52e1ab5cde2258ab95ce0bd9f42e8",
            "vdp2-registers.bin": "e853e43bfc7d73d3425c56bf9c5258217c6db63d12859d4cbf587662be0799cd",
        }
        for name, expected in display_hashes.items():
            path = Path(display_capture) / name
            if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
                raise ValueError(f"Unexpected scene display SHA-256: {path}")
    next_scene_ram = os.environ.get("FIRESTAFF_NEXUS_SCENE_NEXT_WORK_RAM")
    pitch_scene_ram = os.environ.get("FIRESTAFF_NEXUS_SCENE_PITCH_WORK_RAM")
    if pitch_scene_ram and hashlib.sha256(Path(pitch_scene_ram).read_bytes()).hexdigest() != (
        "52595f642c9ae4c8dd51d0b18fc51539474b02ec2b0381ff024b3dcb4a4c4cca"
    ):
        raise ValueError(f"Unexpected pitched scene RAM SHA-256: {pitch_scene_ram}")
    if next_scene_ram and hashlib.sha256(Path(next_scene_ram).read_bytes()).hexdigest() != (
        "56da81bd326ccf9483a71e8517b2d6ca76a3e7de0079f8a622f6b4893571d535"
    ):
        raise ValueError(f"Unexpected moved scene RAM SHA-256: {next_scene_ram}")
    if next_scene_ram:
        display_hashes = {
            "vdp2-vram.bin": "4f80838441586898fc109bcd997adf5202b597cf3542d358e075d40478c51ce7",
            "vdp2-cram.bin": "3af75bcaa5ef07abadb7f2365df929f71dcfe58cd43c66cb036ad84ef2b48517",
            "vdp2-registers.bin": "e853e43bfc7d73d3425c56bf9c5258217c6db63d12859d4cbf587662be0799cd",
        }
        for name, expected in display_hashes.items():
            path = Path(next_scene_ram).parent / name
            if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
                raise ValueError(f"Unexpected moved scene display SHA-256: {path}")
    next_ram = os.environ.get("FIRESTAFF_NEXUS_TITLE_NEXT_WORK_RAM")
    if next_ram and hashlib.sha256(Path(next_ram).read_bytes()).hexdigest() != (
        "16456fb8c017a6005dfd46eb7604983ddc08f9cf9d08218a5c761e8e09d7ae38"
    ):
        raise ValueError(f"Unexpected next title RAM SHA-256: {next_ram}")
    if low_ram and hashlib.sha256(Path(low_ram).read_bytes()).hexdigest() != (
        "61611ac742487770b045559425895b93b01f15632821c7d3cd448ac12bf14dad"
    ):
        raise ValueError(f"Unexpected low RAM SHA-256: {low_ram}")
    title = os.environ.get("FIRESTAFF_NEXUS_JAPANESE_TITLE_BIN")
    if title and hashlib.sha256(Path(title).read_bytes()).hexdigest() != (
        "51f1f18b68acf5993b00ffcb458ef2a7372b21595656f3ed5b95520c9a305fc3"
    ):
        raise ValueError(f"Unexpected TITLE.BIN SHA-256: {title}")
    title_cg = os.environ.get("FIRESTAFF_NEXUS_JAPANESE_TITLE_CG")
    if title_cg and hashlib.sha256(Path(title_cg).read_bytes()).hexdigest() != (
        "fda4da4ca1f344c93a4ae8455dcd7d92bcae0510784e5e4fa40e2ffc9e4fb580"
    ):
        raise ValueError(f"Unexpected TITLE.CG SHA-256: {title_cg}")
    display_vram = os.environ.get("FIRESTAFF_NEXUS_YMIR_TITLE_DISPLAY_VRAM")
    if display_vram and hashlib.sha256(Path(display_vram).read_bytes()).hexdigest() != (
        "ab689a754073922e123ad1ae49e128423be6cfe9d55c4278d97c07df9620c61c"
    ):
        raise ValueError(f"Unexpected title display VRAM SHA-256: {display_vram}")
    if display_vram and not title:
        raise ValueError("Title display VRAM requires the Japanese TITLE.BIN")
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
        display_hashes = {
            "vdp1-fbs.bin": "d38b9b7128ef22e78346696f83fd1a7ae4c92ecfcba73aed95786d5125af9e90",
            "vdp1-command-trace.csv": "6108792b8ab554a6e1e0ee6a62ccfbc665e917be22c68cb4c1f5b4b0263b99e9",
            "vdp2-vram.bin": "4f80838441586898fc109bcd997adf5202b597cf3542d358e075d40478c51ce7",
            "vdp2-cram.bin": "3af75bcaa5ef07abadb7f2365df929f71dcfe58cd43c66cb036ad84ef2b48517",
            "vdp2-registers.bin": "e853e43bfc7d73d3425c56bf9c5258217c6db63d12859d4cbf587662be0799cd",
        }
        for name, expected in display_hashes.items():
            path = Path(new_game) / name
            if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
                raise ValueError(f"Unexpected SHA-256: {path}")
    moved_capture = os.environ.get("FIRESTAFF_NEXUS_MOVED_CAPTURE_DIR")
    procedural_capture = os.environ.get("FIRESTAFF_NEXUS_PROCEDURAL_CAPTURE_DIR")
    if procedural_capture:
        if not new_game or not os.environ.get("FIRESTAFF_NEXUS_FRAME300_EVIDENCE_DIR"):
            raise ValueError("Procedural capture requires New Game and frame 300 evidence")
        hashes = {
            "wram-hi.bin": "06ccf86adc2cbf1ac89d70f20a61c030fef51e90b97fe100bca63179aa81edf8",
            "vdp1-vram.bin": "e5ecc531e4b5abf0747db3539ef91d930e9433dfdbd01e546c9b1def8f17322d",
            "vdp1-command-trace.csv": "75f803d2d74b1955a20e540228fa3c221749907147d6aaabaf0b36f461b4f20f",
            "vdp2-vram.bin": "4f80838441586898fc109bcd997adf5202b597cf3542d358e075d40478c51ce7",
            "vdp2-cram.bin": "519311c6165a6661a552aa0d53625c3e98786862867aac984463477352258a1c",
            "vdp2-registers.bin": "e853e43bfc7d73d3425c56bf9c5258217c6db63d12859d4cbf587662be0799cd",
        }
        for name, expected in hashes.items():
            path = Path(procedural_capture) / name
            if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
                raise ValueError(f"Unexpected procedural capture SHA-256: {path}")
        finder = Path(__file__).resolve().parents[1] / "scripts" / "find_nexus_floor_texture_frames.py"
        report = subprocess.run([sys.executable, "-B", str(finder), "--dgn", level01,
                                 str(Path(procedural_capture) / "wram-hi.bin")],
                                check=True, capture_output=True, text=True)
        placement = json.loads(report.stdout)
        inside = [slot for slot in placement["procedural"] if slot["in_window"]]
        if inside != [{"record": 1, "x": 24, "z": 40, "kind": 0,
                       "selector": 255, "in_window": True}]:
            raise ValueError("Unexpected procedural placement in the retail capture")
    if moved_capture:
        if not new_game:
            raise ValueError("Moved capture requires the New Game capture")
        hashes = {
            "wram-hi.bin": "af31918698f87f413f8962b389c640137b86dabdb24e9618cd6275419914e920",
            "vdp1-fbs.bin": "476f02c719d49f7f7bd22e43d477345b77dc1929534932ec19ba176e97476fcc",
            "vdp1-vram.bin": "31937ac327ef21b819f9dd1aec873d80efa0e5e75d78ccc88acec091a3e53bae",
            "vdp2-vram.bin": "4f80838441586898fc109bcd997adf5202b597cf3542d358e075d40478c51ce7",
            "vdp2-cram.bin": "3af75bcaa5ef07abadb7f2365df929f71dcfe58cd43c66cb036ad84ef2b48517",
            "vdp2-registers.bin": "e853e43bfc7d73d3425c56bf9c5258217c6db63d12859d4cbf587662be0799cd",
        }
        for name, expected in hashes.items():
            path = Path(moved_capture) / name
            if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
                raise ValueError(f"Unexpected SHA-256: {path}")
    turn_capture = os.environ.get("FIRESTAFF_NEXUS_TURN_CAPTURE_DIR")
    if turn_capture:
        if not new_game or os.environ.get("FIRESTAFF_NEXUS_MOVED_CAPTURE_DIR"):
            raise ValueError("Turn capture requires New Game and a free moved-capture route")
        hashes = {
            "wram-hi.bin": "7dee47cc9bb39267cea7f2e0f6f6a675a3d8120a629c7a0d35f52a5f14b987d6",
            "vdp1-fbs.bin": "7321562b9d4c388a0f3a7129902b032ba67d86f525d52814410b7f85bd7d1a1e",
            "vdp1-vram.bin": "8515f71b76037969f79c4bb73ad5a5da7c1d76a955146567072f444181f2b306",
            "vdp2-vram.bin": "4f80838441586898fc109bcd997adf5202b597cf3542d358e075d40478c51ce7",
            "vdp2-cram.bin": "60702c624f13e1991afcab98893b47c9b7677a1f89e4e4f6171b019f37e07cfb",
            "vdp2-registers.bin": "e853e43bfc7d73d3425c56bf9c5258217c6db63d12859d4cbf587662be0799cd",
        }
        for name, expected in hashes.items():
            path = Path(turn_capture) / name
            if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
                raise ValueError(f"Unexpected SHA-256: {path}")
        ram = (Path(turn_capture) / "wram-hi.bin").read_bytes()
        # The paired eight-frame left hold ends at the recorded angle.
        if ram[0x746d0:0x746d2] != bytes.fromhex("8389") or ram[0x97096:0x97098] != bytes.fromhex("8389"):
            raise ValueError("Turn capture entity and camera angles differ")
    gameplay_root = os.environ.get("FIRESTAFF_NEXUS_FRAME300_EVIDENCE_DIR")
    if new_game and not gameplay_root:
        raise ValueError("New Game scene test requires the frame-300 pipeline fixture")
    if gameplay_root:
        from test_nexus_v1_vdp2_scene_gameplay_real import FILES
        for name, expected in FILES[:4]:
            path = Path(gameplay_root) / "capture-301" / name
            if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
                raise ValueError(f"Unexpected SHA-256: {path}")
    trace = os.environ.get("FIRESTAFF_NEXUS_TITLE_CAMERA_COMMAND_TRACE")
    if not trace and not new_game:
        return subprocess.run([sys.argv[1], *map(str, paths)], check=False).returncode
    if trace and hashlib.sha256(Path(trace).read_bytes()).hexdigest() != (
            "f43664064a4f7aeea7aee9f1d1b3752e1636760f1d92a1b8f12107c995742362"):
        raise ValueError(f"Unexpected SHA-256: {trace}")
    # Keep temporary evidence inside the build directory.
    with tempfile.TemporaryDirectory(dir=Path.cwd()) as directory:
        queue = str(Path(directory) / "queue.csv")
        env = dict(os.environ, FIRESTAFF_NEXUS_RETAINED_QUEUE_CSV=queue)
        if turn_capture:
            env["FIRESTAFF_NEXUS_MOVED_CAPTURE_DIR"] = turn_capture
        if trace and bundle:
            from test_nexus_vdp1_raster_state import read_prefix
            prefix = Path(directory) / "title-raster-prefix.bin"
            prefix.write_bytes(read_prefix(bundle, trace))
            env["FIRESTAFF_NEXUS_TITLE_RASTER_PREFIX"] = str(prefix)
        game_queue = str(Path(directory) / "new-game-queue.csv")
        procedural_queue = str(Path(directory) / "procedural-queue.csv")
        if procedural_capture:
            env["FIRESTAFF_NEXUS_PROCEDURAL_QUEUE_CSV"] = procedural_queue
        if new_game:
            packets = []
            with (Path(new_game) / "vdp1-command-trace.csv").open(newline="") as trace_file:
                for row in csv.DictReader(trace_file):
                    if int(row["frame"]) != 1605 or int(row["word0"], 0) & 15 != 2:
                        continue
                    words = [int(row[f"word{i}"], 0) for i in range(16)]
                    if (words[2] >> 3) & 7 not in (1, 5):
                        raise ValueError("Unsupported captured texture mode")
                    if (int(row["local_x"], 0), int(row["local_y"], 0)) != (160, 112):
                        raise ValueError("Unexpected captured local coordinates")
                    packets.append(struct.pack("<16H", *words))
            if len(packets) != 138:
                raise ValueError("Unexpected captured draw count")
            packet_path = Path(directory) / "captured-packets.bin"
            packet_path.write_bytes(b"".join(packets))
            env["FIRESTAFF_NEXUS_NEW_GAME_PACKETS"] = str(packet_path)
            env["FIRESTAFF_NEXUS_NEW_GAME_QUEUE_CSV"] = game_queue
        result = subprocess.run([sys.argv[1], *map(str, paths)], env=env, check=False)
        if result.returncode:
            return result.returncode
        comparison = Path(__file__).resolve().parents[1] / "scripts" / "compare_nexus_scene_queue_trace.py"
        if procedural_capture:
            result = subprocess.run([
                sys.executable, "-B", str(comparison), procedural_queue,
                str(Path(procedural_capture) / "vdp1-command-trace.csv"),
                "--frame", "208", "--vdp1-vram", str(Path(procedural_capture) / "vdp1-vram.bin"),
                "--require-matches", "77", "--require-ordered", "77",
                "--require-shading", "77", "--require-packet", "77", "--require-bucket-order"
            ], check=False)
            if result.returncode:
                return result.returncode
        if trace:
            result = subprocess.run([sys.executable, "-B", str(comparison), queue, trace,
                                     "--frame", "8037", "--require-matches", "132",
                                     "--require-ordered", "132", "--require-bucket-order",
                                     "--require-shading", "132", "--require-packet", "132"],
                                    check=False)
            if result.returncode:
                return result.returncode
        if new_game:
            return subprocess.run([sys.executable, "-B", str(comparison), game_queue,
                                   str(Path(new_game) / "vdp1-command-trace.csv"),
                                   "--frame", "1605", "--require-matches", "138",
                                   "--require-ordered", "135", "--require-shading", "138",
                                   "--require-packet", "138"], check=False).returncode
        return 0


if __name__ == "__main__":
    sys.exit(main())
