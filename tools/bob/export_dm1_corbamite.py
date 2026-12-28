#!/usr/bin/env python3
"""Export the PC34 G573 Corbamite in Y-up native pixel units."""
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
    export(args, args.work_dir / "corbamite.obj",
           pathlib.Path(__file__).with_name("dm1_corbamite.pipe"),
           "corbamite", {"core": 0, "rays": 1}, "BobItemPoint", __file__, flat_material=0)


if __name__ == "__main__":
    main()
