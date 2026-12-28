#!/usr/bin/env python3
"""Export the PC34 G558 and icons 123/124 in Y-up native pixel units."""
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
    source = pathlib.Path(__file__).with_name("dm1_pendant.pipe")
    export_poses(args, source, ("pendant", "hellion", "feral"),
                 {"cord": 0, "mount": 1, "stone": 2}, __file__)


if __name__ == "__main__":
    main()
