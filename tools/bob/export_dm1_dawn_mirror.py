#!/usr/bin/env python3
"""Export the PC34 G563 and icon 134 in Y-up native pixel units."""
import argparse
import pathlib

from export_dm1_magic_box import export


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--work-dir", required=True, type=pathlib.Path)
    parser.add_argument("--output", required=True, type=pathlib.Path)
    parser.add_argument("--bob", default="bob")
    args = parser.parse_args()
    args.work_dir.mkdir(parents=True, exist_ok=True)
    source = pathlib.Path(__file__).with_name("dm1_dawn_mirror.pipe")
    output = args.output
    parts = []
    for icon, name in enumerate(("dawn_mirror", "dawn_icon")):
        scene = args.work_dir / (name + ".pipe")
        scene.write_text(source.read_text().replace("_icon = 0", f"_icon = {icon}"))
        args.output = args.work_dir / (name + ".inc")
        export(args, args.work_dir / (name + ".obj"), scene, name,
               {"frame": 0, "pane": 1, "handle": 0, "inlay": 2},
               "BobItemPoint", __file__, flat_material=None)
        parts.append(args.output.read_text())
    output.write_text("\n".join(parts))


if __name__ == "__main__":
    main()
