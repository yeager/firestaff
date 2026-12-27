#!/usr/bin/env python3
"""Export the PC34 G518 mail leggings and stockings in Y-up native pixel units."""
import argparse
import pathlib

from export_dm1_magic_box import export


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--work-dir", required=True, type=pathlib.Path)
    parser.add_argument("--output-dir", required=True, type=pathlib.Path)
    parser.add_argument("--bob", default="bob")
    args = parser.parse_args()
    args.work_dir.mkdir(parents=True, exist_ok=True)
    for name in ("leg_mail", "hosen"):
        args.output = args.output_dir / f"dm1_modern_{name}_mesh.inc"
        export(args, args.work_dir / f"{name}.obj",
               pathlib.Path(__file__).with_name(f"dm1_{name}.pipe"),
               name, {"mail": 0, "binding": 1}, "BobItemPoint", __file__, box_map=True)


if __name__ == "__main__":
    main()
