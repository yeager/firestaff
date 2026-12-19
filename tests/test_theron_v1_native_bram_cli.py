#!/usr/bin/env python3
"""Verify explicit native BRAM paths using a private copy of a real save."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    if len(sys.argv) != 2:
        return 2
    region = os.environ.get("FIRESTAFF_THERON_BRAM_CLI_REGION", "jp")
    reference = os.environ.get("FIRESTAFF_THERON_BRAM_CLI_REFERENCE")
    descriptor = os.environ.get(
        "FIRESTAFF_THERON_JP_CUE" if region == "jp" else "FIRESTAFF_THERON_US_CCD")
    if region not in ("jp", "us") or not reference or not descriptor:
        return 77
    if not Path(reference).is_file() or not Path(descriptor).is_file():
        return 77
    original = Path(reference).read_bytes()
    scratch = Path(os.environ.get("FIRESTAFF_TEST_SCRATCH_ROOT",
                                  str(Path(sys.argv[1]).resolve().parent)))
    scratch.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="theron-bram-cli-", dir=scratch) as tmp:
        home = Path(tmp)
        save = home / "selected.bram"
        save.write_bytes(original)
        env = dict(os.environ, HOME=str(home), XDG_DATA_HOME=str(home / "data"),
                   XDG_CONFIG_HOME=str(home / "config"), XDG_CACHE_HOME=str(home / "cache"),
                   SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
        command = [sys.argv[1], "--game", "theron", "--theron-native", region,
                   "--data-dir", str(Path(descriptor).absolute().parent),
                   "--save", str(save), "--debug", "--duration", "2"]
        run = subprocess.run(command, env=env, text=True, stdout=subprocess.PIPE,
                             stderr=subprocess.STDOUT, timeout=30, check=False)
        if run.returncode or "theron-native-session active=1" not in run.stdout:
            print(run.stdout[-8000:], file=sys.stderr)
            return 1
        # A new explicit path starts with uninitialized physical backup RAM.
        # Only the guest may create a directory and persist it.
        fresh = home / "new.bram"
        command[command.index("--save") + 1] = str(fresh)
        run = subprocess.run(command, env=env, text=True, stdout=subprocess.PIPE,
                             stderr=subprocess.STDOUT, timeout=30, check=False)
        if (run.returncode or "theron-native-session active=1" not in run.stdout or
                (fresh.exists() and fresh.stat().st_size != len(original))):
            print(run.stdout[-8000:], file=sys.stderr)
            return 1
        # The original JP empty directory is valid physical BRAM even
        # though it has no restorable campaign. The game owns Continue.
        if region == "jp":
            empty = Path(os.environ.get(
                "FIRESTAFF_THERON_JP_EMPTY_BRAM",
                str(Path(os.environ.get("MEDNAFEN_SAV_DIR", str(Path.home() / ".mednafen/sav"))) /
                    "Dungeon Master - Theron's Quest (Japan).0daf24b401cbe8c84e88114eab6a3625.sav")))
            if empty.is_file():
                empty_bytes = empty.read_bytes()
                if hashlib.md5(empty_bytes).hexdigest() != "dbdedb0ec809227b289c2bc5b18b9c9d":
                    print("Unauthenticated empty JP BRAM", file=sys.stderr)
                    return 1
                selected = home / "empty.bram"
                selected.write_bytes(empty_bytes)
                command[command.index("--save") + 1] = str(selected)
                run = subprocess.run(command, env=env, text=True, stdout=subprocess.PIPE,
                                     stderr=subprocess.STDOUT, timeout=30, check=False)
                if run.returncode or "theron-native-session active=1" not in run.stdout:
                    print(run.stdout[-8000:], file=sys.stderr)
                    return 1
        # A damaged copy must be rejected and left untouched.
        bad = home / "invalid.bram"
        damaged = bytearray(original)
        if not damaged:
            return 1
        damaged[0] ^= 1
        bad.write_bytes(damaged)
        command[command.index("--save") + 1] = str(bad)
        run = subprocess.run(command, env=env, text=True, stdout=subprocess.PIPE,
                             stderr=subprocess.STDOUT, timeout=30, check=False)
        if ("invalid native backup RAM" not in run.stdout or
                "theron-native-session active=1" in run.stdout or
                bad.read_bytes() != damaged):
            print(run.stdout[-8000:], file=sys.stderr)
            return 1
    if Path(reference).read_bytes() != original:
        return 1
    print(f"PASS: {region} explicit native BRAM path and invalid-file rejection")
    return 0


if __name__ == "__main__":
    sys.exit(main())
