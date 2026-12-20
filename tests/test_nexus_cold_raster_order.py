"""Verify the archived native/Ymir depth-order diagnosis using real captures."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_RASTER_ORDER_EVIDENCE")
    pitch = os.environ.get("FIRESTAFF_NEXUS_PITCH_RELEASE_CAPTURE_ROOT")
    if not root or not pitch:
        return 77
    root = Path(root)
    ram = Path(pitch) / "up-38" / "wram-hi.bin"
    files = {
        root / "row.csv": "d690d805ba14f7253277ffe2eb29e2e0b0874778f9ed675238cbe8831b9bc076",
        root / "row.csv.commands": "298cbc14da262040ffa04fdfb6899d093fa9402c572db0b969d219eaad6af024",
        root / "ymir-trace.csv": "ad2da302aba2151f635b0e6b97d60664495ebb5a086999c773ba9d017f12b5ec",
        ram: "52595f642c9ae4c8dd51d0b18fc51539474b02ec2b0381ff024b3dcb4a4c4cca",
    }
    if any(not path.is_file() for path in files):
        return 77
    for path, digest in files.items():
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            print(f"FAIL: capture identity {path.name}")
            return 1
    script = Path(__file__).resolve().parents[1] / "scripts/analyze_nexus_cold_raster_row.py"
    output = subprocess.check_output([sys.executable, str(script), str(root / "row.csv"),
        str(root / "ymir-trace.csv"), "--frame", "38", "--compare-order",
        "--ymir-wram", str(ram)], text=True)
    order = json.loads(output)["order"]
    actual = (order["matched"], order["ambiguous"], order["unmatched"],
              order["inversion_count"], order["alternate_near"],
              order["alternate_inversion_count"], len(order["resolved_pairs"]),
              len(order["introduced_pairs"]))
    if actual != (143, 0, 0, 18, -453259, 0, 18, 0):
        print(f"FAIL: archived order {actual}")
        return 1
    print("PASS: 143 matched faces and 18 depth-dependent order inversions")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
