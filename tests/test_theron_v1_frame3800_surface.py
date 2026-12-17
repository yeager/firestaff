#!/usr/bin/env python3
"""Verify private capture hashes before running the native frame regression."""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess

HASHES = {
    "receipt": "67d1afe5aa947c5b3b8b8b41f4513333f25cf2c566e0347e257798cde7b7e3eb",
    "vdc-state": "ffd2a0bbc6610c3ba837fd095b1ba3ca64ae4b4c88d61710a465aa2853147dc3",
    "vram": "33c7fc87e27cd0fa29f9f08878c840ce2fda86b4e9dbe236e542e8701c174a93",
    "vce": "ba02dbd8f03665cce75dae462f53c0120757adc5864d751693d0744e2d0b2875",
    "sat": "fed997c3a2d1f2437f87c2d020db68769ed1fdfa25680f45d86fb89d28d6432a",
    "surface": "2457ac29f017f16ce78c9d0dd5e05b10ba863e96dc2d5b90b49ced0580c89abb",
}


GAMEPLAY_4300_HASHES = {
    "receipt": "c4e43f5e988ed787dbdb83c6f969bf62b15541b3c57d3d91169f48866b9be9da",
    "vdc-state": "2390ae5ddbd036b47bfbb5b64d497327169ab9528e2f9207232b68aaaf69e1f8",
    "vram": "6d640c063dfb0cdf0c767d650fb80b87d358fc43ef42064218eb5d33b6768f69",
    "vce": "ba02dbd8f03665cce75dae462f53c0120757adc5864d751693d0744e2d0b2875",
    "sat": "c546ac140d8bd70165a4fa6dc45d8fa511b4238911976a7553e9e213fab2439d",
    "surface": "6a53a6a787782385d177c63048c6ad74877116ff79947d9d2ce10572245c9dd2",
}


US_5135_HASHES = {
    "receipt": "cbf19e54909df36f078d83e1a23af6e40ef2c0b7bcfdd5daf52b591fdf949833",
    "vdc-state": "2390ae5ddbd036b47bfbb5b64d497327169ab9528e2f9207232b68aaaf69e1f8",
    "vram": "0c979e0a5f2262f0d015241775adfcca43a46a6349a8f31451535756433f5c7e",
    "vce": "ba02dbd8f03665cce75dae462f53c0120757adc5864d751693d0744e2d0b2875",
    "sat": "6b4de261bda7304f4f8e4669931412561a8be0d8bec9385199062bcdc83f2e36",
    "surface": "4a7fd19f03e9a644957559b2b2c372c2ab8ae006c34a4aeee1ee5ac5bc092fc5",
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("prefix", help="capture path without suffix, or - for the CTest environment")
    parser.add_argument("executable", type=Path, help="compiled C regression")
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument("--gameplay-4300", action="store_true")
    modes.add_argument("--us-5135", action="store_true")
    args = parser.parse_args()
    if args.prefix == "-":
        variable = ("FIRESTAFF_THERON_FRAME5135_PREFIX" if args.us_5135 else
                    "FIRESTAFF_THERON_FRAME4300_PREFIX" if args.gameplay_4300
                    else "FIRESTAFF_THERON_FRAME3800_PREFIX")
        args.prefix = os.environ.get(variable)
        if not args.prefix:
            print(f"SKIP: private Theron capture is not staged ({variable})")
            return 77
    hashes = US_5135_HASHES if args.us_5135 else GAMEPLAY_4300_HASHES if args.gameplay_4300 else HASHES
    for suffix, expected in hashes.items():
        path = Path(f"{args.prefix}.{suffix}")
        try:
            actual = hashlib.sha256(path.read_bytes()).hexdigest()
        except OSError as exc:
            parser.exit(1, f"Cannot read {path}: {exc}\n")
        if actual != expected:
            parser.exit(1, f"SHA-256 mismatch: {path}\n")
    command = [str(args.executable.resolve()), str(args.prefix)]
    if args.us_5135:
        command.append("--us-5135")
    elif args.gameplay_4300:
        command.append("--gameplay-4300")
    return subprocess.run(command, check=False).returncode


if __name__ == "__main__":
    raise SystemExit(main())
