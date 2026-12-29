#!/usr/bin/env python3
"""Export the PC34 G554 and icon 112 leather sandals in Y-up native pixel units."""
import argparse
import pathlib

from export_dm1_magic_box import export_poses


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--work-dir", required=True, type=pathlib.Path)
    parser.add_argument("--output", required=True, type=pathlib.Path)
    parser.add_argument("--bob", default="bob")
    args = parser.parse_args()
    args.work_dir.mkdir(parents=True, exist_ok=True)
    export_poses(args, pathlib.Path(__file__).with_name("dm1_floor_sandals.pipe"),
                 ("floor_sandals", "display_sandals"),
                 {"sole": 0, "hide": 1, "leather": 2}, __file__)


if __name__ == "__main__":
    main()
