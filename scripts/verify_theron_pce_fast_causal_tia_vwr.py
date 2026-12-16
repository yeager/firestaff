#!/usr/bin/env python3
"""Verify complete, bounded causal TIA/VWR observations from the private probe."""
import argparse
from collections import Counter
import json
from pathlib import Path
import re

CAUSAL_HEADER = ("FIRESTAFF_THERON_CAUSAL_TIA_V1 "
                 "shared=TheronTraceCDSharedEventSequence "
                 "scope=ram-to-vdc-tia-after-input-gate")
VWR_HEADER = (
    "FIRESTAFF_THERON_PCE_FAST_VRAM_COMMIT_TRACE_V5",
    "source=mednafen-1.32.1-pce-fast-vdc-vwr-commit-mpr-code-window",
    "scope=cpu-port-vwr-commits-only;dma-writes-excluded;prefix=omitted-until-controller-read-pc-raw-match",
)
MOVEMENT_HEADER = ("source=mednafen-pce-fast-theron-movement-context-v5 "
                   "event_sequence_source=TheronTraceCDSharedEventSequence")
CAUSAL = re.compile(
    r"causal_tia frame=(\d+) row=(\d+) event_sequence=(\d+) "
    r"pc=([0-9a-f]{4}) physical_pc=([0-9a-f]{6}) source=([0-9a-f]{6}) "
    r"destination=([0-9a-f]{6}) value=([0-9a-f]{2}) writer_valid=([01]) "
    r"writer_event=(\d+) writer_pc=([0-9a-f]{4}) writer_value=([0-9a-f]{2})")
VWR = re.compile(
    r"vram_commit sequence=(\d+) chip=(\d+) display_counter=(\d+) "
    r"logical_pc=([0-9a-f]{4}) physical_pc=([0-9a-f]{6}) "
    r"mpr_slot=(\d+) mpr_bank=([0-9a-f]{2}) "
    r"code_mpr_banks=([0-9a-f]{16}) code_bytes=([0-9a-f]{16}) "
    r"address=([0-9a-f]{4}) value=([0-9a-f]{4}) "
    r"low=([0-9a-f]{2}) high=([0-9a-f]{2}) event_sequence=(\d+)")


def verify_streams(causal, vwr, movement, first, last):
    if not 0 <= first <= last <= 10000000:
        raise ValueError("invalid requested frame window")
    if causal.readline().rstrip("\n") != CAUSAL_HEADER:
        raise ValueError("invalid causal header")
    if tuple(vwr.readline().rstrip("\n") for _ in VWR_HEADER) != VWR_HEADER:
        raise ValueError("invalid VWR header")
    if movement.readline().rstrip("\n") != MOVEMENT_HEADER:
        raise ValueError("invalid movement header")

    commits = {}
    previous_event = -1
    for sequence, line in enumerate(vwr):
        match = VWR.fullmatch(line.rstrip("\n"))
        if not match:
            raise ValueError("malformed VWR row")
        f = match.groups()
        event = int(f[13])
        pc, physical, slot, bank = int(f[3], 16), int(f[4], 16), int(f[5]), int(f[6], 16)
        if (int(f[0]) != sequence or event <= previous_event or slot != pc >> 13 or
                physical != (bank << 13 | pc & 0x1fff) or
                int(f[7][:2], 16) != bank or
                int(f[10], 16) != int(f[11], 16) | int(f[12], 16) << 8):
            raise ValueError("invalid VWR sequence, PC mapping or word")
        previous_event = event
        commits[event] = f
    if not commits or len(commits) >= 65536:
        raise ValueError("empty or capped VWR stream")

    counts = Counter()
    frames = Counter()
    pcs = Counter()
    writers = Counter()
    previous_event = -1
    previous_frame = -1
    low = None
    for line in causal:
        match = CAUSAL.fullmatch(line.rstrip("\n"))
        if not match:
            raise ValueError("malformed or capped causal stream")
        f = match.groups()
        frame, row, event = map(int, f[:3])
        if (not first <= frame <= last or row != counts["bytes"] or
                event <= previous_event or frame < previous_frame or
                event in commits or int(f[5], 16) not in range(0x1f0000, 0x1f2000) or
                f[6] not in ("1fe002", "1fe003")):
            raise ValueError("invalid causal order, frame or address")
        previous_event = event
        previous_frame = frame
        if f[8] != "1" or int(f[9]) >= event or f[10] == "" or f[11] != f[7]:
            raise ValueError("missing or mismatched preceding RAM writer")
        counts["bytes"] += 1
        counts["matching_writer_bytes"] += 1
        frames[str(frame)] += 1
        pcs[f[3]] += 1
        writers[f[10]] += 1
        if low is None:
            if f[6] != "1fe002":
                raise ValueError("causal stream begins with an unpaired high byte")
            low = f
            continue
        if (f[6] != "1fe003" or f[0] != low[0] or f[3:5] != low[3:5] or
                event != int(low[2]) + 1 or int(f[5], 16) != int(low[5], 16) + 1):
            raise ValueError("unpaired causal bytes")
        commit = commits.get(event + 1)
        if (not commit or commit[3:5] != f[3:5] or not commit[8].startswith("e3") or
                bytes.fromhex(commit[8])[3:5] != b"\x02\x00" or
                commit[11] != low[7] or commit[12] != f[7]):
            raise ValueError("missing or mismatched TIA VWR commit")
        counts["matched_vwr_words"] += 1
        low = None
    if low is not None or not counts["matched_vwr_words"] or counts["bytes"] >= 8192:
        raise ValueError("empty or incomplete causal stream")

    context = Counter()
    for line in movement:
        kind = line.split(" ", 1)[0]
        if kind in ("map_reader_scratch_read", "map_reader_scratch_write",
                    "map_array_read", "map_locator_list_read",
                    "pose_candidate_instruction_context"):
            fields = dict(item.split("=", 1) for item in line.split()[1:])
            frame = int(fields["frame"])
            int(fields["event_sequence"])
            if first <= frame <= last:
                context[f"{kind}:frame={frame}"] += 1
    return {"counts": counts, "frames": frames, "tia_pcs": pcs,
            "writer_pcs": writers, "movement_context": context,
            "scope": "Sampled RAM-backed TIA to CPU VWR transport. Writer metadata "
                     "is recorded inside the emulator. Movement rows provide "
                     "temporal context only."}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("run", type=Path)
    parser.add_argument("--first", type=int, required=True)
    parser.add_argument("--last", type=int, required=True)
    args = parser.parse_args()
    try:
        with (args.run / "causal-tia").open() as c, (args.run / "vwr").open() as v, \
                (args.run / "movement").open() as m:
            result = verify_streams(c, v, m, args.first, args.last)
    except (OSError, KeyError, ValueError) as exc:
        parser.exit(1, f"FAIL: {exc}\n")
    print(json.dumps(result, indent=2, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
