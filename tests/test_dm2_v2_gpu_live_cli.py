#!/usr/bin/env python3
"""Exercise the experimental DM2 GPU preview through a DOS New Game launch."""

import os
import pathlib
import subprocess
import sys


def run(command: list[str], env: dict[str, str]) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        command, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
        text=True, timeout=90, check=False,
    )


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
        if probe.returncode == 77:
            print("SKIP: SDL GPU renderer or SPIR-V support is unavailable")
            return 77
        if probe.returncode:
            print("FAIL: same-device GPU renderer probe failed")
            return 1
        result = run([
            app, "--game", "dm2", "--platform", "pc", "--data-dir",
            str(archive), "--presentation-mode", "v21", "--width", "320",
            "--height", "200", "--boot-probe", "--boot-probe-frames", "100",
            "--script", "key:enter,key:enter,key:enter",
            "--boot-probe-expect-runtime", "--duration", "0",
        ], env)
    except subprocess.TimeoutExpired:
        print("FAIL: DM2 GPU preview boot probe timed out")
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
    software_env = env.copy()
    software_env["SDL_RENDER_DRIVER"] = "software"
    try:
        software = run([
            app, "--game", "dm2", "--platform", "pc", "--data-dir",
            str(archive), "--presentation-mode", "v21", "--width", "320",
            "--height", "200", "--boot-probe", "--boot-probe-frames", "100",
            "--script", "key:enter,key:enter,key:enter",
            "--boot-probe-expect-runtime", "--duration", "0",
        ], software_env)
    except subprocess.TimeoutExpired:
        print("FAIL: software fallback boot probe timed out")
        return 1
    if (software.returncode or
            "FIRESTAFF BOOT PROBE READY:" not in software.stdout or
            "phase=dm2-runtime" not in software.stdout or
            "dm2FrameAccepted=1" not in software.stdout or
            "firestaff: dm2-v2-gpu-preview active" in software.stdout):
        print("FAIL: software backend did not retain the V1 runtime route")
        return 1
    print("PASS: authentic DOS New Game reached the opt-in GPU preview")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
