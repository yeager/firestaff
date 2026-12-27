#!/usr/bin/env python3
"""Exercise the experimental DM2 GPU preview through a DOS New Game launch."""

import os
import pathlib
import struct
import subprocess
import sys
import tempfile


def run(command: list[str], env: dict[str, str]) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        command, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
        text=True, timeout=90, check=False,
    )


def capture_rows(folder: pathlib.Path) -> list[bytes]:
    files = list(folder.glob("*.bmp"))
    if len(files) != 1:
        raise ValueError("expected one presented BMP")
    data = files[0].read_bytes()
    if len(data) < 54 or data[:2] != b"BM":
        raise ValueError("invalid presented BMP")
    offset = struct.unpack_from("<I", data, 10)[0]
    width, signed_height = struct.unpack_from("<ii", data, 18)
    bits = struct.unpack_from("<H", data, 28)[0]
    if (width, abs(signed_height), bits) != (320, 200, 24):
        raise ValueError("unexpected presented BMP geometry")
    stride = ((width * bits + 31) // 32) * 4
    if offset + stride * abs(signed_height) != len(data):
        raise ValueError("truncated presented BMP")
    rows = [data[offset + y * stride : offset + y * stride + width * 3]
            for y in range(abs(signed_height))]
    return rows if signed_height < 0 else rows[::-1]


def main() -> int:
    if len(sys.argv) != 3:
        return 2
    app, gpu_probe = sys.argv[1:]
    archive = pathlib.Path(os.environ.get("FIRESTAFF_DM2_DOS_ARCHIVE", ""))
    if not archive.is_file():
        print("SKIP: authentic DM2 DOS archive is unavailable")
        return 77
    env = os.environ.copy()
    env.update(
        SDL_VIDEODRIVER="offscreen", SDL_RENDER_DRIVER="gpu",
        SDL_AUDIODRIVER="dummy", FIRESTAFF_DM2_V2_GPU_PREVIEW="1",
    )
    try:
        probe = run([gpu_probe], env)
    except subprocess.TimeoutExpired:
        print("FAIL: same-device GPU renderer probe timed out")
        return 1
    if probe.returncode == 77:
        print("SKIP: SDL GPU renderer or SPIR-V support is unavailable")
        return 77
    if probe.returncode:
        print("FAIL: same-device GPU renderer probe failed")
        return 1
    command = [
            app, "--game", "dm2", "--platform", "pc", "--data-dir",
            str(archive), "--presentation-mode", "v21", "--width", "320",
            "--height", "200", "--boot-probe", "--boot-probe-frames", "100",
            "--script", "key:enter,key:enter,key:enter",
            "--boot-probe-expect-runtime", "--duration", "0",
    ]
    with tempfile.TemporaryDirectory(
            prefix="dm2-v2-gpu-capture-", dir=os.getcwd()) as scratch:
        gpu_dir = pathlib.Path(scratch) / "gpu"
        software_dir = pathlib.Path(scratch) / "software"
        gpu_dir.mkdir()
        software_dir.mkdir()
        env["FIRESTAFF_AUTOTEST_PRESENTED_SCREENSHOT_DIR"] = str(gpu_dir)
        software_env = env.copy()
        software_env["SDL_RENDER_DRIVER"] = "software"
        software_env["FIRESTAFF_AUTOTEST_PRESENTED_SCREENSHOT_DIR"] = str(software_dir)
        try:
            result = run(command, env)
            software = run(command, software_env)
        except subprocess.TimeoutExpired:
            print("FAIL: DM2 New Game boot probe timed out")
            return 1
        required = (
            "firestaff: dm2-v2-gpu-preview active",
            "FIRESTAFF BOOT PROBE READY:",
            "phase=dm2-runtime",
            "levelLoaded=1",
            "dm2FrameAccepted=1",
            "dm2RealAssets=1",
            "dm2NoCoreFallbacks=1",
            "dm2FallbackDraws=0",
        )
        if result.returncode or not all(text in result.stdout for text in required):
            print("FAIL: DOS New Game did not reach an accepted GPU preview frame")
            return 1
        if (software.returncode or
                "FIRESTAFF BOOT PROBE READY:" not in software.stdout or
                "phase=dm2-runtime" not in software.stdout or
                "dm2FrameAccepted=1" not in software.stdout or
                "firestaff: dm2-v2-gpu-preview active" in software.stdout):
            print("FAIL: software backend did not retain the V1 runtime route")
            return 1
        try:
            gpu_rows = capture_rows(gpu_dir)
            software_rows = capture_rows(software_dir)
        except ValueError as error:
            print(f"FAIL: {error}")
            return 1
        viewport_differences = sum(
            gpu_rows[y][x * 3 : x * 3 + 3] !=
            software_rows[y][x * 3 : x * 3 + 3]
            for y in range(40, 176) for x in range(224)
        )
        if viewport_differences < 1000:
            print("FAIL: presented screenshot omitted the GPU viewport")
            return 1
        viewport_matches = 224 * 136 - viewport_differences
        if viewport_matches < 1000:
            print("FAIL: uncovered GPU pixels did not preserve the V1 viewport")
            return 1
        print(f"GPU viewport: {viewport_differences} changed, "
              f"{viewport_matches} preserved pixels")
    print("PASS: authentic DOS New Game reached the opt-in GPU preview")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
