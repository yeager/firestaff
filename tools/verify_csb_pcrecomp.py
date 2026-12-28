#!/usr/bin/env python3
"""Compare isolated CSB PC-9801 instructions using a local pcrecomp checkout.

The input must be the original extracted CSB.EXE. No game bytes are written
to the repository. This does not execute the game or validate video output.
"""
import argparse
import hashlib
import pathlib
import re
import struct
import subprocess
import sys
import tempfile

LOAD_SHA256 = "9c511b7fef32c4b66abad7c0647a1608379ac676d5a4498ce1999c4ab3ad5738"


def validate_result(output, count, vectors):
    """Reject a successful harness run that skipped any requested vectors."""
    instructions = re.search(r"(\d+) distinct testable instructions", output)
    pairs = re.search(r"(\d+) \(instruction, vector\) pairs compared", output)
    actual_instructions = int(instructions[1]) if instructions else None
    actual_pairs = int(pairs[1]) if pairs else None
    if (count < 1 or vectors < 1 or actual_instructions != count
            or actual_pairs != count * vectors or "all agree" not in output):
        raise ValueError(
            "pcrecomp did not compare every selected vector "
            f"(instructions {actual_instructions}/{count}, "
            f"pairs {actual_pairs}/{count * vectors})")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pcrecomp", type=pathlib.Path, required=True)
    parser.add_argument("--exe", type=pathlib.Path, required=True)
    parser.add_argument("--offset", action="append", type=lambda s: int(s, 0),
                        help="load-module window offset, repeatable")
    parser.add_argument("--work-dir", type=pathlib.Path,
                        help="existing private directory for temporary original bytes")
    args = parser.parse_args()
    exe = args.exe.read_bytes()
    if exe[:2] != b"MZ" or len(exe) < 28:
        raise ValueError("Expected the original MZ executable")
    header = struct.unpack_from("<H", exe, 8)[0] * 16
    load = exe[header:]
    if hashlib.sha256(load).hexdigest() != LOAD_SHA256:
        raise ValueError("Unexpected CSB load module")
    offsets = args.offset or (0x400, 0x800, 0xc00, 0x1000)
    if any(offset < 0 or offset + 0x400 > len(load) for offset in offsets):
        parser.error("each 0x400-byte window must fit in the load module")
    if args.work_dir and not args.work_dir.is_dir():
        parser.error("--work-dir must be an existing private directory")
    root = args.pcrecomp.resolve()
    here = root / "tools/lift"
    script = (here / "difftest16.py").read_text()
    # Keep host checksum and code-segment adjustments in a temporary copy.
    replacements = (
        ("HERE = os.path.dirname(os.path.abspath(__file__))", f"HERE = {str(here)!r}"),
        ("ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))", f"ROOT = {str(root)!r}"),
        ("if 'cs:' in text:", r"if 'cs:' in text or re.search(r'\bcs\b', text):"),
        ("crc = crc * 16777619ul ^ w;", "crc = (crc * 16777619ul ^ w) & 0xFFFFFFFFul;"),
    )
    for old, new in replacements:
        if script.count(old) != 1:
            raise ValueError("Unsupported pcrecomp harness revision")
        script = script.replace(old, new)
    with tempfile.TemporaryDirectory(prefix="csb-pcrecomp-", dir=args.work_dir) as directory:
        work = pathlib.Path(directory)
        harness = work / "difftest16.py"
        image = work / "load.bin"
        harness.write_text(script)
        image.write_bytes(load)
        for offset in offsets:
            print(f"Load-module window {offset:#x}", flush=True)
            run = subprocess.run([sys.executable, str(harness), "--raw", str(image),
                                  "--offset", hex(offset), "--length", "0x400",
                                  "--vectors", "16"], text=True, stdout=subprocess.PIPE)
            print(run.stdout, end="", flush=True)
            run.check_returncode()
            # A window contains a variable number of testable instructions.
            match = re.search(r"(\d+) distinct testable instructions", run.stdout)
            validate_result(run.stdout, int(match[1]) if match else 0, 16)


if __name__ == "__main__":
    main()
