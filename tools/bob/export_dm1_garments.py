#!/usr/bin/env python3
"""Build the two DM1 tunic profiles, preserving the shared cloth UV seams."""
import argparse
from pathlib import Path

from export_dm1_magic_box import export


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--work-dir", required=True, type=Path)
    parser.add_argument("--output-dir", required=True, type=Path)
    parser.add_argument("--bob", default="bob")
    args = parser.parse_args()
    args.work_dir.mkdir(parents=True, exist_ok=True)
    source = Path(__file__).with_name("dm1_garment.pipe").read_text()
    for mail, name in enumerate(("woven_robe", "mail_aketon")):
        scene = args.work_dir / f"{name}.pipe"
        scene.write_text(source.replace("_mail = 0", f"_mail = {mail}"))
        args.output = args.output_dir / f"dm1_modern_{name}_mesh.inc"
        export(args, args.work_dir / f"{name}.obj", scene, name,
               {"fabric": 0, "binding": 1, "collar": 2},
               "BobItemPoint", __file__, box_map=True)


if __name__ == "__main__":
    main()
