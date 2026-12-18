"""Replay a complete hash-pinned Ymir gameplay scanline capture."""
import csv
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

FILES = (
    ("composition-state-snapshots/vdp1-0-vdp2-1-vdp1-fbs.bin", "e8757bb073a981ad3aaa95c32a0c657818c1264334e7c5fdea523b3f3085b2c0"),
    ("composition-state-snapshots/vdp1-0-vdp2-1-vdp2-vram.bin", "13abf6999d4b2a06b8286954bd603bbc47181d0456c396c337cc45a92bd1c3d8"),
    ("composition-state-snapshots/vdp1-0-vdp2-1-vdp2-cram.bin", "a6391dc71fd9e5d757b6648d17d4d8da8dc83755ba7eb48749cdfdd5b2a8c382"),
    ("composition-state-snapshots/vdp1-0-vdp2-1-vdp2-registers.bin", "38991f55938600816730aa8c634771347790a13349236a5933e336e6861e08c4"),
    ("composition-rendered-frames/vdp1-0-vdp2-1-320x224.rgbx8888le", "9dcb81a08e186aedf674ac72a89669715926f205e072322114c9ac5edc528ebb"),
    ("composition-render-state.csv", "609c62b5248611dcfb2948b8b4235e4c956a9ada4a6abfd732911b1f8ee66011"),
)
FIELDS = ("scroll_h_11_8", "scroll_v_11_8", "scroll_inc_h_11_8",
          "scroll_inc_v_11_8", "fractional_scroll_x_11_8", "fractional_scroll_y_11_8")


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_GAMEPLAY_ROWS_DIR")
    if not root:
        print("SKIP: gameplay row capture unavailable")
        return 77
    paths = [Path(root) / name for name, _ in FILES]
    for path, (_, expected) in zip(paths, FILES):
        if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
            raise ValueError(f"Unexpected SHA-256: {path}")
    with paths[-1].open(newline="", encoding="ascii") as stream:
        rows = list(csv.DictReader(stream))
    if len(rows) != 224:
        raise ValueError("Incomplete gameplay rows")
    packed = bytearray()
    for y, row in enumerate(rows):
        if (int(row["frame_index"]), int(row["vdp2_frame_serial"]),
            int(row["line_call_ordinal"]), int(row["row_vcnt"]), int(row["alternate_field"]),
            int(row["nbg0_enabled"]), int(row["layer_enabled"]),
            int(row["rbg1_enabled"]), int(row["mosaic_reuse"]),
            int(row["bitmap"]), int(row["color_format"]), int(row["priority"]),
            int(row["color_calculation"]), int(row["color_calculation_ratio"])) != (
                0, 1, y, y, 0, 1, 1, 0, 0, 1, 1, 4, 0, 31):
            raise ValueError(f"Unsupported row state: {y}")
        packed.extend(struct.pack("<6I", *(int(row[field]) for field in FIELDS)))
    with tempfile.TemporaryDirectory(dir=Path.cwd()) as temp:
        row_file = Path(temp) / "rows.bin"
        row_file.write_bytes(packed)
        return subprocess.run([sys.argv[1], *map(str, paths[:5]), str(row_file)], check=False).returncode


if __name__ == "__main__":
    raise SystemExit(main())
