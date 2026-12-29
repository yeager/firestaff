#!/usr/bin/env python3
"""Bake the icon cut with independent normals on each crown and pavilion facet."""
import argparse
from pathlib import Path

from export_dm1_magic_box import export


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--work-dir", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--bob", default="bob")
    args = parser.parse_args()
    args.work_dir.mkdir(parents=True, exist_ok=True)
    export(args, args.work_dir / "gem_icon.obj", Path(__file__).with_name("dm1_gem_icon.pipe"),
           "gem_icon", {"gem": 0}, "BobItemPoint", __file__, flat_material=0)


if __name__ == "__main__":
    main()
