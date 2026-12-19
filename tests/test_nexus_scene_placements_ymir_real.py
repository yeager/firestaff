#!/usr/bin/env python3
"""Check native placement ownership against the pinned Ymir scene snapshot."""
import json
import os
from pathlib import Path
import subprocess
import sys


def main():
    bundle = os.environ.get("FIRESTAFF_NEXUS_FACE_SELECTION_BUNDLE")
    if not bundle or len(sys.argv) != 2:
        print("Nexus face-selection evidence not configured")
        return 77
    bundle = Path(bundle)
    script = Path(__file__).resolve().parents[1] / "scripts/verify_nexus_ymir_scene_placements.py"
    output = subprocess.check_output([
        sys.executable, str(script), "--wram", str(bundle / "dumps/wram-hi.bin"),
        "--retail", str(bundle / "retail-source"), "--library", sys.argv[1],
        "--require-matches", "15", "--window-radius", "5",
    ], text=True)
    result = json.loads(output)
    expected_windows = [[x, z] for z in (46, 47) for x in range(25, 30)]
    if (result["placements"] != 311 or result["nodes"] != 17
            or result["unique_matches"] != 15 or result["matching_transforms"] != 15
            or result["ambiguous"] != 0
            or result["matching_window_centers"] != expected_windows):
        raise ValueError("Unexpected Nexus scene placement comparison")
    print("15 source placements and transforms match; ten radius-five windows remain possible")
    return 0


if __name__ == "__main__":
    sys.exit(main())
