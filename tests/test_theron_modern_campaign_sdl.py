"""Opt-in production SDL presentation check.

Usage: python3 test_theron_modern_campaign_sdl.py /path/to/firestaff /path/to/TQUS.ccd
Requires the THERON SDL test hook and authentic US CloneCD sidecars.
"""
import mmap
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile


def check_bmp(path, expected_size, rect):
    with open(path, "rb") as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as data:
        assert data[:2] == b"BM"
        offset = struct.unpack_from("<I", data, 10)[0]
        width, signed_height = struct.unpack_from("<ii", data, 18)
        bits = struct.unpack_from("<H", data, 28)[0]
        compression = struct.unpack_from("<I", data, 30)[0]
        assert (width, abs(signed_height)) == expected_size
        assert bits == 24 and compression == 0
        height = abs(signed_height)
        stride = (width * 3 + 3) & ~3

        def pixel(x, y):
            row = y if signed_height < 0 else height - 1 - y
            pos = offset + row * stride + x * 3
            return data[pos:pos + 3]

        x, y, w, h = rect
        if x > 2:
            assert pixel(0, height // 2) == b"\0\0\0", "left gutter"
        if y > 2:
            assert pixel(width // 2, 0) == b"\0\0\0", "top gutter"
        colors = {pixel(px, py)
                  for py in range(y + 8, y + h - 8, 29)
                  for px in range(x + 8, x + w - 8, 31)}
        assert len(colors) > 4, "blank or missing SDL content"


def run_case(binary, media, root, size, aspect, resolution, phase):
    case = root / f"{size[0]}x{size[1]}-{phase}"
    case.mkdir()
    config = case / "config.ini"
    config.write_text(f"graphics_index = 3\ngame_4_aspect_ratio = {aspect}\ngame_4_resolution = {resolution}\n")
    env = dict(os.environ, HOME=str(case), XDG_CONFIG_HOME=str(case / "config"),
               XDG_DATA_HOME=str(case / "data"), XDG_CACHE_HOME=str(case / "cache"),
               FIRESTAFF_CONFIG_PATH=str(config), FIRESTAFF_THERON_SDL_TEST_DIR=str(case), FIRESTAFF_THERON_SDL_TEST_PHASE=phase,
               SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy",
               SDL_RENDER_DRIVER="software")
    for key in ("FIRESTAFF_THERON_MACHINE", "FIRESTAFF_DATA",
                "FIRESTAFF_AUTOTEST_PRESENTED_SCREENSHOT_DIR"):
        env.pop(key, None)
    cmd = [binary, "--game", "theron", "--data-dir", media,
           "--width", str(size[0]), "--height", str(size[1]),
           "--presentation-mode", "v22", "--no-music", "--duration", "0",
           "--boot-probe", "--boot-probe-frames", "1200" if phase == "shell" else "0"]
    if phase == "dungeon":
        cmd += ["--script", ",".join(["action,wait:12"] * 1240)]
    run = subprocess.run(cmd, env=env, text=True, stdout=subprocess.PIPE,
                         stderr=subprocess.STDOUT, timeout=180, check=False)
    matches = re.findall(
        r"THERON SDL CHECK phase=(\w+) window=(\d+)x(\d+) drawable=(\d+)x(\d+) "
        r"rect=(\d+),(\d+),(\d+),(\d+) content=(\d+)x(\d+) "
        r"selected=(\d+)x(\d+) pointer=(\d+) capture=(\S+)", run.stdout)
    assert run.returncode == 0 and matches, run.stdout[-8000:]
    match = matches[-1]
    actual_phase = match[0]
    ww, wh, dw, dh, x, y, w, h, cw, ch, sw, sh, pointer = map(int, match[1:-1])
    assert actual_phase == phase, (actual_phase, run.stdout[-3000:])
    assert (ww, wh) == size and (dw, dh) == size
    assert (sw, sh) == size, (sw, sh, size)
    assert pointer == 1, match
    assert 0 < w <= dw and 0 < h <= dh and x + w <= dw and y + h <= dh
    assert abs(w * ch - h * cw) <= cw + ch, (w, h, cw, ch)
    assert abs(2*x+w-dw) <= 2 and abs(2*y+h-dh) <= 2
    capture = Path(match[-1])
    try:
        check_bmp(capture, size, (x, y, w, h))
    finally:
        capture.unlink(missing_ok=True)
    print(f"PASS {phase} {ww}x{wh} SDL rect={x},{y},{w},{h} pointer mapped")


def main():
    if len(sys.argv) == 2:
        media = os.environ.get("FIRESTAFF_THERON_TEST_CCD")
        if not media:
            return 77
        binary = sys.argv[1]
    elif len(sys.argv) == 3:
        binary, media = sys.argv[1:]
    else:
        print(__doc__, file=sys.stderr)
        return 2
    binary, media = map(lambda p: str(Path(p).absolute()), (binary, media))
    with tempfile.TemporaryDirectory(prefix="theron-sdl-") as tmp:
        for size, aspect, resolution in (((3840, 2160), 2, 9), ((4096, 2160), 2, 15),
                                      ((3440, 1440), 5, 14),
                                      ((2560, 1080), 5, 13), ((3840, 1080), 4, 10)):
            for phase in ("shell", "dungeon"):
                run_case(binary, media, Path(tmp), size, aspect, resolution, phase)
    return 0


if __name__ == "__main__":
    sys.exit(main())
