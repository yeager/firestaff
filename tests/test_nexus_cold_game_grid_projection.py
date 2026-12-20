"""Join native terrain projection to the authenticated cold-boot VDP1 chain."""
import csv
import hashlib
import io
import os
from pathlib import Path
import subprocess
import sys

HASHES = {
    "wram-hi.bin": "7ee271fd866611263f92e972d0e7e37ff08aebbf0f5e1b4eda451d48d3c89114",
    "vdp1-command-trace.csv": "5256b07e3f0410d5fcfffd96f9f857decfd99a10c9544e56ee73cf1c65321ce0",
    "LEV01.DGN": "b359a89ffa344439b6d0d15de223f3211caa7725b13dfdb4461b579c48f06723",
    "DM.BIN": "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124",
}


def signed_coordinate(n):
    n &= 0x1fff
    return n - 0x2000 if n & 0x1000 else n


def same_quad(a, b):
    return any(a == q[i:] + q[:i] for q in (b, b[::-1]) for i in range(4))


def main():
    capture = os.environ.get("FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR")
    data = os.environ.get("FIRESTAFF_NEXUS_DATA_DIR")
    if not capture or not data or len(sys.argv) != 2:
        print("SKIP: cold-boot capture and retail corpus are required")
        return 77
    paths = {name: Path(capture if name.endswith((".bin", ".csv")) else data) / name
             for name in HASHES}
    if not all(path.is_file() for path in paths.values()):
        print("SKIP: cold-boot projection inputs unavailable")
        return 77
    for name, path in paths.items():
        if hashlib.sha256(path.read_bytes()).hexdigest() != HASHES[name]:
            raise ValueError(f"Unexpected evidence hash: {name}")
    ram = paths["wram-hi.bin"].read_bytes()
    trace = paths["vdp1-command-trace.csv"].read_text()
    commands = []
    for row in csv.DictReader(io.StringIO(trace)):
        words = [int(row[f"word{i}"], 0) for i in range(16)]
        if row["frame"] != "59" or words[0] & 15 != 2:
            continue
        corners = tuple((signed_coordinate(words[i]), signed_coordinate(words[i + 1]))
                        for i in (6, 8, 10, 12))
        commands.append((int(row["index"]), words, corners))
    result = subprocess.run([sys.argv[1], str(paths["wram-hi.bin"]),
                             str(paths["LEV01.DGN"]), str(paths["DM.BIN"])],
                            capture_output=True, text=True, check=True)
    u16 = lambda offset: int.from_bytes(ram[offset:offset + 2], "big")
    u32 = lambda offset: int.from_bytes(ram[offset:offset + 4], "big")
    palette_base = (u32(0x95218) - 0x25c00000) // 8
    matches = []
    for row in csv.reader(io.StringIO(result.stdout)):
        values = list(map(int, row))
        face = values[0]
        corners = tuple(zip(values[1::2], values[2::2]))
        selector = u16(0x6ee48 + 12 * face + 10) & 0x7ff
        descriptor = 0x4be44 + selector * 10
        source, size, encoding, palette = (u16(descriptor + i) for i in (0, 2, 4, 6))
        for index, words, command_corners in commands:
            if not same_quad(corners, command_corners):
                continue
            mode = (words[2] >> 3) & 7
            if (source, size) != (words[4], words[5]) or encoding != {1: 8, 5: 40}.get(mode):
                raise ValueError(f"Texture descriptor mismatch for face {face}, command {index}")
            if mode == 1 and words[3] != (palette_base + 4 * palette) & 0xffff:
                raise ValueError(f"Palette mismatch for face {face}, command {index}")
            matches.append((face, index))
    if len(matches) != 24 or len({face for face, _ in matches}) != 24 or len(
            {index for _, index in matches}) != 24:
        raise ValueError(f"Unexpected terrain projection matches: {matches}")
    print("PASS: 24 terrain quads match captured VDP1 geometry and texture descriptors")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
