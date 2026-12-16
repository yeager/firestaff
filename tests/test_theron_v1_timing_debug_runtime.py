#!/usr/bin/env python3
"""Check timing diagnostics through the native debug boot probe."""
import os
import subprocess
import sys


def main():
    if len(sys.argv) != 2:
        return 2
    media = [(region, os.environ.get("FIRESTAFF_THERON_TRACK02_" + region.upper() + "_RAW"))
             for region in ("jp", "us")]
    if not any(path for _, path in media):
        print("SKIP: authenticated JP or US Track 02 required")
        return 77
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
    expected = "THERON timing host_idle_tick=1 source_clock=unbound vdc_clock=unbound"
    for region, path in media:
        if not path:
            continue
        base = [sys.argv[1], "--game", "theron", "--theron-native", region,
                "--data-dir", path, "--boot-probe", "--boot-probe-frames", "0",
                "--script", "enter,enter,action,wait:2", "--boot-probe-expect-phase",
                "theron-runtime", "--boot-probe-expect-runtime", "--duration", "0"]
        for debug in (False, True):
            command = base + (["--debug"] if debug else [])
            run = subprocess.run(command, env=env, text=True, stdout=subprocess.PIPE,
                                 stderr=subprocess.STDOUT, check=False)
            lines = run.stdout.splitlines()
            if run.returncode or (expected in lines) != debug:
                print(run.stdout[-8000:], file=sys.stderr)
                print(f"FAIL: {region} debug={debug}, exit={run.returncode}", file=sys.stderr)
                return 1
        print(f"PASS: {region} native timing debug gate")
    return 0


if __name__ == "__main__":
    sys.exit(main())
