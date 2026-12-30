#!/usr/bin/env python3
"""Run the native Theron cold-input replays with private original media."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys

from theron_native_provenance import source_digest


def executable_digest(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def verify_build_provenance(executable, source_root):
    """Reject stale or unrecognized replay binaries before opening original media."""
    expected = source_digest(source_root)
    result = subprocess.run([str(executable), "--build-provenance"],
                            capture_output=True, text=True, timeout=10, check=True)
    actual = json.loads(result.stdout)
    if actual != expected:
        raise ValueError(f"native replay source mismatch: expected {expected}, got {actual}")
    return expected


def source_unchanged(source_root, provenance):
    """Reject receipts if source inputs changed while the replay was running."""
    try:
        return source_digest(source_root) == provenance
    except (OSError, ValueError):
        return False


def cold_plan(move):
    events = ["run@240:240", "i@660:240", "i@1020:240"]
    events.extend(f"i@{1500 + 120 * n}:60" for n in range(16))
    events.append("ii@4399:61")
    if move:
        events.append("up@4400:60")
    return ",".join(events)


def replay_receipt(log):
    """Extract the last native probe and replay receipts without changing them."""
    probe = re.compile(r"WORLD probe=script frames=(\d+) result=(-?\d+) pc=([0-9a-fA-F]+)"
                       r"(?: bank-qualified-boundaries=([01]+) position-changes=(\d+))?")
    replay = re.compile(r"WORLD replay reads=(\d+) mismatches=(\d+) "
                        r"observed=([0-9a-fA-F]+) required=([0-9a-fA-F]+)")
    motion = re.compile(r"WORLD motion=(control|move) .*matched=(\d+)")
    us_motion = re.compile(r"WORLD us-motion copies=(\d+) bad=(\d+) matched=(\d+)")
    stopped = re.compile(r"WORLD stopped frame=(\d+) result=(-?\d+) pc=([0-9a-fA-F]+) "
                         r"sp=([0-9a-fA-F]+) p=([0-9a-fA-F]+) "
                         r"mpr3=([0-9a-fA-F]+) mpr6=([0-9a-fA-F]+)"
                         r"(?: vector=([0-9a-fA-F]+))?"
                         r"(?: stack=([0-9a-fA-F]{2}(?:,[0-9a-fA-F]{2})*))?")
    stopped_registers = re.compile(
        r"WORLD stopped registers a=([0-9a-fA-F]{2}) x=([0-9a-fA-F]{2}) y=([0-9a-fA-F]{2})")
    stopped_mapping = re.compile(
        r"WORLD code pc=([0-9a-fA-F]{4}) a=[0-9a-fA-F]{2} x=[0-9a-fA-F]{2} "
        r"y=[0-9a-fA-F]{2} mpr=([0-9a-fA-F]{2}(?:,[0-9a-fA-F]{2}){7})")
    bridge_boundary = re.compile(
        r"WORLD bridge boundary phase=(\d+) startup=(\d+) pc=([0-9a-fA-F]{4}) "
        r"sp=([0-9a-fA-F]{2}) p=([0-9a-fA-F]{2}) mpr3=([0-9a-fA-F]{2}) "
        r"mpr6=([0-9a-fA-F]{2}) irq=(\d+) ram-graphics=(\d+) vector=([0-9a-fA-F]{4})")
    bridge_site = re.compile(
        r"WORLD bridge boundary-site line=(\d+) clip-phase=(\d+) scene-phase=(\d+)")
    bridge_registers = re.compile(
        r"WORLD bridge registers a=([0-9a-fA-F]{2}) x=([0-9a-fA-F]{2}) "
        r"y=([0-9a-fA-F]{2}) mpr=((?:[0-9a-fA-F]{2} ){7}[0-9a-fA-F]{2})")
    bridge_zero_page = re.compile(
        r"WORLD bridge zero-page 01\.\.04=((?:[0-9a-fA-F]{2} ){3}[0-9a-fA-F]{2}) "
        r"sprite-far=([01]) c7-sprite=([01]) scene=([01]) low-jp=([01])")
    bridge_continuation = re.compile(
        r"WORLD bridge continuation ba-dispatch=([01]) target=([0-9a-fA-F]{4}) "
        r"transfer=([01]) src=([0-9a-fA-F]{4}) dst=([0-9a-fA-F]{4}) "
        r"index=(\d+) len=(\d+)")
    trace = re.compile(r"WORLD loaded trace \d+ pc=([0-9a-fA-F]+)")
    cd_irq = re.compile(r"WORLD cd-irq mask=([0-9a-fA-F]+) status=([0-9a-fA-F]+) "
                        r"latch=([0-9a-fA-F]+) service=([0-9a-fA-F]+),"
                        r"([0-9a-fA-F]+),([0-9a-fA-F]+)")
    irq_counters = re.compile(
        r"WORLD irq-counters vblank-count=([0-9a-fA-F]+) "
        r"irq-control=([0-9a-fA-F]+) irq-status=([0-9a-fA-F]+) "
        r"vdc-cr=([0-9a-fA-F]+) vdc-status=([0-9a-fA-F]+) "
        r"vdc-irq=(\d+) vblank-phase=(\d+)")
    cd_state = re.compile(
        r"WORLD cd-state now=(\d+) phase=(\d+) command=([0-9a-fA-F]+) "
        r"bus=([0-9a-fA-F]+) req=(\d+) ack=(\d+) sector=(\d+)/(\d+) "
        r"left=(\d+) next-lba=(\d+) sector-pending=(\d+) ack-pending=(\d+) "
        r"sector-due=(\d+) ack-due=(\d+) flags=([0-9a-fA-F]+) dma=([0-9a-fA-F]+) "
        r"write-pending=(\d+) write-due=(\d+) data=([0-9a-fA-F]+) "
        r"read-pending=(\d+) read-due=(\d+) dma-ack-pending=(\d+)")
    receipt = {}
    recent = []
    with log.open(encoding="utf-8", errors="replace") as stream:
        for line in stream:
            match = probe.search(line)
            if match:
                receipt["probe"] = {"frames": int(match[1]), "result": int(match[2]),
                                    "pc": match[3].upper()}
                if match[4]:
                    receipt["probe"].update(bank_qualified_boundaries=match[4],
                                            position_changes=int(match[5]))
            match = replay.search(line)
            if match:
                receipt["replay"] = {"reads": int(match[1]), "mismatches": int(match[2]),
                                     "observed": match[3], "required": match[4]}
            match = motion.search(line)
            if match:
                receipt["motion"] = {"mode": match[1], "matched": bool(int(match[2]))}
            match = us_motion.search(line)
            if match:
                receipt["us_motion"] = {"copies": int(match[1]), "bad": bool(int(match[2])),
                                        "matched": bool(int(match[3]))}
            match = stopped.search(line)
            if match:
                receipt["stop"] = {"frame": int(match[1]), "result": int(match[2]),
                                   "pc": match[3].upper(), "sp": match[4].upper(),
                                   "p": match[5].upper(), "mpr3": match[6].upper(),
                                   "mpr6": match[7].upper()}
                if match[8]:
                    receipt["stop"]["vector"] = match[8].upper()
                if match[9]:
                    receipt["stop"]["stack"] = match[9].upper().split(",")[:32]
            match = stopped_registers.search(line)
            if match and "stop" in receipt:
                receipt["stop"]["registers"] = dict(zip(("a", "x", "y"),
                                                        (v.upper() for v in match.groups())))
            match = stopped_mapping.search(line)
            if match and "stop" in receipt and match[1].upper() == receipt["stop"]["pc"]:
                receipt["stop"]["mpr"] = match[2].upper().split(",")
            match = bridge_boundary.search(line)
            if match:
                receipt["bridge"] = {
                    "phase": int(match[1]), "startup": int(match[2]),
                    "pc": match[3].upper(), "sp": match[4].upper(),
                    "p": match[5].upper(), "mpr3": match[6].upper(),
                    "mpr6": match[7].upper(), "irq": int(match[8]),
                    "ram_graphics": int(match[9]), "vector": match[10].upper(),
                }
            match = bridge_site.search(line)
            if match and "bridge" in receipt:
                receipt["bridge"]["site"] = dict(zip(
                    ("line", "clip_phase", "scene_phase"), map(int, match.groups())))
            match = bridge_registers.search(line)
            if match and "bridge" in receipt:
                receipt["bridge"]["registers"] = dict(zip(("a", "x", "y"),
                                                          (v.upper() for v in match.groups()[:3])))
                receipt["bridge"]["mpr"] = match[4].upper().split()
            match = bridge_zero_page.search(line)
            if match and "bridge" in receipt:
                receipt["bridge"]["zero_page_01_04"] = match[1].upper().split()
                receipt["bridge"]["owners"] = dict(zip(
                    ("sprite_far", "c7_sprite", "scene", "low_jp"),
                    (bool(int(v)) for v in match.groups()[1:])))
            match = bridge_continuation.search(line)
            if match and "bridge" in receipt:
                receipt["bridge"]["continuation"] = {
                    "ba_dispatch": bool(int(match[1])), "target": match[2].upper(),
                    "transfer": bool(int(match[3])), "src": match[4].upper(),
                    "dst": match[5].upper(), "index": int(match[6]), "len": int(match[7]),
                }
            match = cd_irq.search(line)
            if match:
                receipt["cd_irq"] = {"mask": match[1].upper(), "status": match[2].upper(),
                                     "latch": match[3].upper(),
                                     "service": [part.upper() for part in match.groups()[3:]]}
            match = irq_counters.search(line)
            if match:
                names = ("vblank_count", "irq_control", "irq_status", "vdc_control", "vdc_status")
                receipt["irq_counters"] = dict(zip(names, (v.upper() for v in match.groups()[:5])))
                receipt["irq_counters"].update(vdc_irq=int(match[6]), vblank_phase=int(match[7]))
            match = cd_state.search(line)
            if match:
                names = ("now", "phase", "command", "bus", "req", "ack", "sector_pos",
                         "sector_len", "sectors_left", "next_lba", "sector_pending",
                         "ack_pending", "sector_due", "ack_due", "flags", "dma",
                         "write_pending", "write_due", "data", "read_pending",
                         "read_due", "dma_ack_pending")
                hex_fields = {"command", "bus", "flags", "dma", "data"}
                receipt["cd_state"] = {
                    name: value.upper() if name in hex_fields else int(value)
                    for name, value in zip(names, match.groups())
                }
            match = trace.search(line)
            if match:
                recent.append(match[1].upper())
                recent = recent[-8:]
    if recent:
        receipt["recent_pcs"] = recent
    return receipt


def valid_receipt(receipt, mode):
    probe = receipt.get("probe", {})
    replay = receipt.get("replay", {})
    if not isinstance(probe, dict) or not isinstance(replay, dict):
        return False
    try:
        required = int(replay.get("required", "0"), 16)
        observed = int(replay.get("observed", "0"), 16)
    except (TypeError, ValueError):
        return False
    # FRAME is the native frontend result at the requested stopping frame.
    # Fixed cold plan: 19 startup events followed by II (bit 19)
    # and, for move/replay, UP (bit 20). Do not trust a receipt to
    # choose its own required mask or stopping frame.
    expected_required = 0x00080000 if mode == "control" else 0x00180000
    expected_frame = 4490 if mode == "replay" else 4500
    if (mode not in ("control", "move", "replay")
            or probe.get("result") != 1 or not isinstance(probe.get("frames"), int)
            or probe["frames"] != expected_frame
            or not isinstance(replay.get("reads"), int) or replay["reads"] <= 0
            or replay.get("mismatches") != 0
            or required != expected_required or not 0 <= observed <= 0xffffffff
            or observed & required != required):
        return False
    if mode == "replay":
        # The US observer authenticates the coordinate-copy instruction but
        # has no paired no-UP control or source-proven directional effect.
        # A copy can occur without the requested movement. Keep its diagnostic
        # receipt, and do not admit it as proof of interactive movement.
        return False
    if probe.get("bank_qualified_boundaries") != "111111":
        return False
    if receipt.get("motion") != {"mode": mode, "matched": True}:
        return False
    changes = probe.get("position_changes")
    return isinstance(changes, int) and (changes > 0 if mode == "move" else changes == 0)


def replay_environment(region, mode, trace_pose_chain=False):
    """Isolate replay inputs from ambient world settings."""
    env = {key: value for key, value in os.environ.items()
           if not key.startswith("FIRESTAFF_THERON_WORLD_")}
    env.update({
        "FIRESTAFF_THERON_WORLD_PROBE": "script",
        "FIRESTAFF_THERON_WORLD_PROBE_FRAME": "4399",
        "FIRESTAFF_THERON_WORLD_PROBE_SCRIPT": cold_plan(mode != "control"),
        "FIRESTAFF_THERON_WORLD_DIAGNOSTICS": "1",
        "FIRESTAFF_THERON_WORLD_VERIFY_REPLAY": "1",
    })
    if region == "jp":
        env["FIRESTAFF_THERON_WORLD_VERIFY_MOTION"] = mode
    else:
        env["FIRESTAFF_THERON_WORLD_VERIFY_US_MOTION"] = "1"
    if trace_pose_chain:
        env["FIRESTAFF_THERON_WORLD_TRACE_POSE_GATE"] = "1"
        env["FIRESTAFF_THERON_WORLD_TRACE_POSE_CHAIN"] = "1"
    return env


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--executable", type=Path, required=True,
                        help="built test_theron_v1_native_zip_stage")
    parser.add_argument("--source-root", type=Path, default=Path(__file__).resolve().parents[1],
                        help="source checkout to compare with the executable (default: this checkout)")
    parser.add_argument("--output-dir", type=Path, required=True,
                        help="private directory for new logs")
    selection = parser.add_mutually_exclusive_group()
    selection.add_argument("--region", choices=("jp", "us", "all"), default="all")
    selection.add_argument("--case", action="append",
                           choices=("jp-control", "jp-move", "us-replay"),
                           help="run a specific replay; repeat to select multiple cases")
    parser.add_argument("--trace-pose-chain", action="store_true",
                        help="include bounded pose-chain diagnostics in private logs")
    parser.add_argument("--timeout", type=int, default=600,
                        help="seconds per replay (default 600)")
    args = parser.parse_args()
    if args.timeout <= 0:
        parser.error("--timeout must be positive")
    executable = args.executable.resolve()
    if not executable.is_file() or not os.access(executable, os.X_OK):
        parser.error(f"executable unavailable: {executable}")
    try:
        provenance = verify_build_provenance(executable, args.source_root)
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        parser.error(f"native build provenance unavailable or stale: {error}")
    if args.case:
        if len(set(args.case)) != len(args.case):
            parser.error("--case cannot be repeated with the same value")
        cases = [tuple(case.split("-", 1)) for case in args.case]
    else:
        regions = ("jp", "us") if args.region == "all" else (args.region,)
        cases = [(region, mode) for region in regions
                 for mode in (("control", "move") if region == "jp" else ("replay",))]
    regions = sorted({region for region, _ in cases})
    required = ["FIRESTAFF_THERON_SYSCARD3_RAW"]
    required.extend(f"FIRESTAFF_THERON_{region.upper()}_ZIP" for region in regions)
    for name in required:
        if not os.environ.get(name) or not Path(os.environ[name]).is_file():
            parser.error(f"{name} must point to an existing original file")

    args.output_dir.mkdir(mode=0o700, parents=True, exist_ok=True)
    logs = [args.output_dir / f"{region}-{mode}.log" for region, mode in cases]
    summary = args.output_dir / "summary.json"
    if summary.exists() or any(path.exists() for path in logs):
        parser.error("output logs already exist; choose a fresh directory")

    failed = False
    results = []
    for (region, mode), log in zip(cases, logs):
        executable_sha256 = executable_digest(executable)
        env = replay_environment(region, mode, args.trace_pose_chain)
        descriptor = os.open(log, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
        with os.fdopen(descriptor, "w", encoding="utf-8") as output:
            try:
                result = subprocess.run([str(executable), region], env=env,
                                        stdout=output, stderr=subprocess.STDOUT,
                                        timeout=args.timeout, check=False)
                status = result.returncode
            except subprocess.TimeoutExpired:
                output.write("\nReplay timed out.\n")
                status = 124
        receipt = replay_receipt(log)
        try:
            unchanged = executable_digest(executable) == executable_sha256
        except OSError:
            unchanged = False
        if not unchanged:
            status = 1
            receipt["error"] = "native executable changed during replay"
        same_source = source_unchanged(args.source_root, provenance)
        if not same_source:
            status = 1
            receipt["error"] = "native source changed during replay"
        if status == 0 and not valid_receipt(receipt, mode):
            status = 1
            receipt["error"] = "missing or incomplete native verification receipt"
        results.append({"region": region, "mode": mode, "exit": status,
                        "executable_sha256": executable_sha256,
                        "native_source_provenance": provenance,
                        "log": log.name, **receipt})
        probe = receipt.get("probe", {})
        print(f"{region} {mode}: exit={status} frames={probe.get('frames', '?')} "
              f"pc={probe.get('pc', '?')} log={log}", flush=True)
        failed |= status != 0
        if not same_source:
            break
    descriptor = os.open(summary, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
    with os.fdopen(descriptor, "w", encoding="utf-8") as output:
        json.dump(results, output, indent=2)
        output.write("\n")
    return int(failed)


if __name__ == "__main__":
    sys.exit(main())
