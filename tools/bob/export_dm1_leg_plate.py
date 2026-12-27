#!/usr/bin/env python3
"""Export the PC34 G521 leg plates in Y-up native pixel units."""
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
    export(args, args.work_dir / "leg_plate.obj",
           pathlib.Path(__file__).with_name("dm1_leg_plate.pipe"),
           "leg_plate", {"steel": 0, "leather": 1}, "BobItemPoint", __file__)


if __name__ == "__main__":
    main()
