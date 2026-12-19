#!/usr/bin/env python3
"""Verify the Nexus owner/material target writer using authenticated retail data."""
import argparse
import subprocess
import tempfile
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--writer", type=Path, required=True)
    parser.add_argument("--data", type=Path, required=True)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as directory:
        target = Path(directory) / "target.txt"
        command = [str(args.writer.resolve()), str(args.data.resolve()),
                   "1", "15", "6", "2", "78", "0", "0", str(target), "--material"]
        result = subprocess.run(command, capture_output=True, text=True, check=True)
        fields = dict(line.split("=", 1) for line in target.read_text().splitlines()
                      if "=" in line)
        expected = {"level": "1", "owner_x": "16", "owner_y": "8",
                    "structure1f_entry_index": "78", "structure3_entry_index": "0",
                    "face_ordinal": "0", "descriptor_index": "24",
                    "original_saturn_capture_required": "1", "no_draw_only": "1"}
        for key, value in expected.items():
            if fields.get(key) != value:
                raise ValueError(f"{key}: expected {value}, got {fields.get(key)}")
        if "structure3_entry_mapping_proven=0" not in result.stdout:
            raise ValueError("Unexpected mapping admission")
        target.unlink()
        command[8] = "999999"
        result = subprocess.run(command, capture_output=True, text=True)
        if result.returncode == 0 or target.exists():
            raise ValueError("Out-of-range face unexpectedly produced a target")
    print("Nexus retail owner/material target verified")


if __name__ == "__main__":
    main()
