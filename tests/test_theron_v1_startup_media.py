#!/usr/bin/env python3
"""Pass authenticated regional media to the cold startup tests."""
import os
import subprocess
import sys

VARIANTS = (
    ("JP_RAW", "b7afb338ad31be1025b53f9aff12d73a"),
    ("JP_ISO", "62a39bbf43415c9739c41c2481080a49"),
    ("US_RAW", "f23601102138f87c33025877767ebf76"),
    ("US_ISO", "ceb02343868f80cec899e9b239aff2da"),
)


def main():
    if len(sys.argv) != 3 or sys.argv[2] not in ("scene_startup_wait", "scene_cold_schedule_jp", "scene_cold_schedule_us", "scene_draw_us", "scene_draw_jp", "boot_scene_draw_jp", "scene_cold_scan_jp", "boot_scene_initializing_jp", "boot_scene_initializing_us", "jp_bios_glyph_vdc"):
        return 2
    variants = (VARIANTS[2:] if sys.argv[2] == "boot_scene_initializing_us" else
                VARIANTS if sys.argv[2] in ("scene_startup_wait", "scene_cold_schedule_jp", "scene_cold_schedule_us", "scene_draw_us") else VARIANTS[:2])
    args = [sys.argv[1]]
    for suffix, md5 in variants:
        path = os.environ.get("FIRESTAFF_THERON_TRACK02_" + suffix)
        if not path:
            return 77
        if sys.argv[2] in ("jp_bios_glyph_vdc", "scene_draw_jp", "boot_scene_draw_jp"):
            args.append(path)
        else:
            args.extend((path, md5))
    if sys.argv[2] in ("jp_bios_glyph_vdc", "scene_draw_jp", "boot_scene_draw_jp"):
        card = os.environ.get("THERON_SYSTEM_CARD")
        if not card:
            return 77
        args.append(card)
        if sys.argv[2] == "boot_scene_draw_jp":
            os.environ["FIRESTAFF_THERON_SYSTEM_CARD"] = card
    return subprocess.run(args, check=False).returncode


if __name__ == "__main__":
    sys.exit(main())
