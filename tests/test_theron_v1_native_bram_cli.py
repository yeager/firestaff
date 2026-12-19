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
        # Default and explicit backing files must use the same Theron
        # validation. Work only on private copies of the reference.
        if (len(original) != 2048 or original[:4] != b"HUBM" or
                original[0x16:0x20] != b"DMS-SG.001"):
            print("Reference is not the expected Theron record", file=sys.stderr)
            return 1
        if os.name == "nt":
            env["APPDATA"] = str(home / "appdata")
            data = home / "appdata" / "Firestaff"
        elif sys.platform == "darwin":
            data = home / "Library" / "Application Support" / "Firestaff"
        else:
            data = home / "data" / "firestaff"
        default = data / "saves" / "theron" / f"theron-native-{region}.bram"
        default.parent.mkdir(parents=True, exist_ok=True)
        default.write_bytes(original)
        default_command = command.copy()
        save_arg = default_command.index("--save")
        del default_command[save_arg:save_arg + 2]
        run = subprocess.run(default_command, env=env, text=True, stdout=subprocess.PIPE,
                             stderr=subprocess.STDOUT, timeout=30, check=False)
        if run.returncode or "theron-native-session active=1" not in run.stdout:
            print(run.stdout[-8000:], file=sys.stderr)
            return 1
        # Exercise the System Card's named-record scan when Theron is not
        # first. The payload is the original save; only a test-only preceding
        # record and the directory length are constructed here.
        record_size = int.from_bytes(original[0x10:0x12], "little")
        if record_size < 16 or 16 + 2 * record_size + 2 > len(original):
            return 1
        shifted = bytearray(original)
        record = original[16:16 + record_size]
        preceding = bytearray(record)
        preceding[4:16] = b"TEST-RECORD!"
        checksum = -sum(preceding[4:]) & 0xffff
        preceding[2:4] = checksum.to_bytes(2, "little")
        shifted[16:16 + record_size] = preceding
        shifted[16 + record_size:16 + 2 * record_size] = record
        end = 16 + 2 * record_size
        shifted[end:end + 2] = b"\0\0"
        shifted[6:8] = (0x8000 + end).to_bytes(2, "little")
        multi = home / "multi.bram"
        multi.write_bytes(shifted)
        command[command.index("--save") + 1] = str(multi)
        run = subprocess.run(command, env=env, text=True, stdout=subprocess.PIPE,
                             stderr=subprocess.STDOUT, timeout=30, check=False)
        if run.returncode or "theron-native-session active=1" not in run.stdout:
            print(run.stdout[-8000:], file=sys.stderr)
            return 1
        # Corruption of the preceding record still invalidates the directory.
        damaged_multi = bytearray(shifted)
        damaged_multi[16 + 4] ^= 1
        multi.write_bytes(damaged_multi)
        run = subprocess.run(command, env=env, text=True, stdout=subprocess.PIPE,
                             stderr=subprocess.STDOUT, timeout=30, check=False)
        if ("invalid native backup RAM" not in run.stdout or
                "theron-native-session active=1" in run.stdout or
                multi.read_bytes() != damaged_multi):
            print(run.stdout[-8000:], file=sys.stderr)
            return 1
        # A checksum-valid record with a different name belongs to an
        # unknown game. Accept it and preserve its physical bytes.
        other_record = bytearray(original)
        size = int.from_bytes(other_record[0x10:0x12], "little")
        if size < 16 or 0x10 + size > len(other_record):
            return 1
        other_record[0x16] ^= 1
        checksum = -sum(other_record[0x14:0x10 + size]) & 0xffff
        other_record[0x12:0x14] = checksum.to_bytes(2, "little")
        default.write_bytes(other_record)
        run = subprocess.run(default_command, env=env, text=True, stdout=subprocess.PIPE,
                             stderr=subprocess.STDOUT, timeout=30, check=False)
        if (run.returncode or "theron-native-session active=1" not in run.stdout or
                default.read_bytes() != other_record):
            print(run.stdout[-8000:], file=sys.stderr)
            return 1
        # A named Theron record with an invalid selected slot must still
        # fail closed even when its physical checksum is valid.
        bad_payload = bytearray(original)
        bad_payload[0x20 + 0x198] = 0xff
        checksum = -sum(bad_payload[0x14:0x10 + size]) & 0xffff
        bad_payload[0x12:0x14] = checksum.to_bytes(2, "little")
        default.write_bytes(bad_payload)
        run = subprocess.run(default_command, env=env, text=True, stdout=subprocess.PIPE,
                             stderr=subprocess.STDOUT, timeout=30, check=False)
        if ("invalid native backup RAM in the default save file" not in run.stdout or
                "theron-native-session active=1" in run.stdout or
                default.read_bytes() != bad_payload):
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
