#!/usr/bin/env python3
"""Compare a bounded selection of static CSB entry candidates with pcrecomp."""
import argparse
import hashlib
import importlib.util
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

from audit_csb_pc9801_entry import audit_entry, parse_mz
from verify_csb_pcrecomp import LOAD_SHA256


def prepare_harness(root, work):
    """Use a private copy with the same host fixes as verify_csb_pcrecomp."""
    here = root / "tools/lift"
    script = (here / "difftest16.py").read_text()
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
    harness = work / "difftest16.py"
    harness.write_text(script)
    return harness


def select_candidates(image, boundaries, collect, limit, scan_limit):
    """Keep distinct instructions accepted individually by pcrecomp's harness."""
    selected, seen = [], set()
    base = image.entry_cs * 16
    for ip, size in sorted(boundaries.items())[:scan_limit]:
        offset = base + ip
        if any(pos in image.relocations for pos in range(offset, offset + size)):
            continue
        raw = image.load[offset:offset + size]
        if raw in seen:
            continue
        seen.add(raw)
        tests = collect(offset, size)
        if len(tests) == 1 and tests[0][0] == raw:
            selected.append((offset, raw))
            if len(selected) == limit:
                break
    return selected


def validate_result(output, count, vectors):
    """Reject the harness's successful-but-empty and partially compared runs."""
    instructions = re.search(r"(\d+) distinct testable instructions", output)
    pairs = re.search(r"(\d+) \(instruction, vector\) pairs compared", output)
    if (not instructions or not pairs or int(instructions[1]) != count
            or int(pairs[1]) != count * vectors or "all agree" not in output):
        raise ValueError("pcrecomp did not compare every selected vector")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pcrecomp", type=Path, required=True)
    parser.add_argument("--exe", type=Path, required=True)
    parser.add_argument("--work-dir", type=Path, required=True,
                        help="existing private directory for temporary game bytes")
    parser.add_argument("--limit", type=int, default=8, help="maximum distinct instructions (1..32)")
    parser.add_argument("--scan-limit", type=int, default=256, help="maximum boundaries inspected (1..10000)")
    parser.add_argument("--vectors", type=int, default=2, help="vectors per instruction (1..16)")
    args = parser.parse_args()
    if not (1 <= args.limit <= 32 and 1 <= args.scan_limit <= 10000 and 1 <= args.vectors <= 16):
        parser.error("limit, scan-limit or vectors outside supported bounds")
    try:
        image = parse_mz(args.exe.read_bytes())
        if hashlib.sha256(image.load).hexdigest() != LOAD_SHA256:
            raise ValueError("Unexpected CSB load module")
        if not args.work_dir.is_dir():
            raise ValueError("Work directory must already exist")
        audit = audit_entry(image)
        with tempfile.TemporaryDirectory(prefix="csb-reachable-", dir=args.work_dir.resolve()) as tmp:
            work = Path(tmp)
            root = args.pcrecomp.resolve()
            harness = prepare_harness(root, work)
            spec = importlib.util.spec_from_file_location("csb_private_difftest16", harness)
            module = importlib.util.module_from_spec(spec)
            # The imported harness loads modules from the user's checkout.
            # Keep their bytecode caches out of that checkout.
            sys.dont_write_bytecode = True
            spec.loader.exec_module(module)
            load = work / "load.bin"
            load.write_bytes(image.load)

            def collect(offset, size):
                return module.collect(argparse.Namespace(raw=str(load), ne=None,
                    offset=offset, length=size, filter=None))

            selected = select_candidates(image, audit["instruction_sizes"], collect,
                                         args.limit, args.scan_limit)
            if not selected:
                raise ValueError("No individually testable candidate instructions")
            print("Selected load offsets:", " ".join(f"{off:#x}" for off, _ in selected), flush=True)
            selected_file = work / "selected.bin"
            selected_file.write_bytes(b"".join(raw for _, raw in selected))
            env = os.environ.copy()
            env["TMPDIR"] = str(work)
            env["PYTHONDONTWRITEBYTECODE"] = "1"
            run = subprocess.run([sys.executable, str(harness), "--raw", str(selected_file),
                                  "--vectors", str(args.vectors)], env=env,
                                 text=True, capture_output=True)
            print(run.stdout, end="")
            if run.stderr:
                print(run.stderr, file=sys.stderr, end="")
            if run.returncode:
                raise ValueError(f"pcrecomp differential failed with exit {run.returncode}")
            validate_result(run.stdout, len(selected), args.vectors)
        print("Isolated instruction agreement only. No runtime execution or video verification.")
        return 0
    except (OSError, ValueError, ImportError) as exc:
        print(f"Verification failed: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
