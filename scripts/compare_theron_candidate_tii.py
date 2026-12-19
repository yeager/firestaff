#!/usr/bin/env python3
"""Compare bounded observed TII bytes after physical pad samples. Logs must share event order."""
import argparse
from pathlib import Path


def fields(line):
    return dict(word.split("=", 1) for word in line.split() if "=" in word)


def number(row, key, base=16):
    return int(row[key], base)


def transfer(row):
    try:
        pc = number(row, "opcode_pc")
        bank = number(row, "opcode_mpr")
        phys_pc = number(row, "opcode_physical_pc")
        src = number(row, "source_logical_address")
        dst = number(row, "logical_address")
        value = number(row, "value")
        if (pc, bank, phys_pc) != (0xc1fc, 0x6e, 0xdc1fc):
            return None
        if dst not in (0x2040, 0x2041) or src != dst + 0x74:
            return None
        if number(row, "mpr1") != 0xf8:
            return None
        if (number(row, "source_physical_address") != 0x1f0000 + (src & 0x1fff)
                or number(row, "physical_address") != 0x1f0000 + (dst & 0x1fff)
                or number(row, "source_value") != value or not 0 <= value <= 255):
            return None
        return dst, value
    except (ValueError, KeyError):
        return None


def reference(input_path, trace_path, mask, lag):
    polls = []
    with input_path.open() as f:
        header = f.readline()
        if ("source=mednafen-pce-fast-instrumented-input" not in header
                or "event_sequence_source=TheronTraceCDSharedEventSequence" not in header):
            raise ValueError("input trace lacks PCE Fast shared-sequence provenance header")
        for line in f:
            if not line.startswith("pce_input_read "):
                continue
            r = fields(line)
            if r.get("module") == "pce_fast" and r.get("cpu_pc") in ("44c1", "44d2"):
                matched = number(r, "raw") == mask and number(r, "scripted_mask") == mask
                polls.append((number(r, "event_sequence", 10), number(r, "frame", 10), matched))
    polls.sort()
    idx = 0
    last = None
    pending = None
    with trace_path.open() as f:
        header = f.readline()
        if ("source=mednafen-pce-fast-theron-movement-context-v5" not in header
                or "event_sequence_source=TheronTraceCDSharedEventSequence" not in header):
            raise ValueError("movement trace lacks PCE Fast shared-sequence provenance header")
        for line in f:
            if not line.startswith("tii_candidate_state_transfer "):
                continue
            r = fields(line)
            seq = number(r, "event_sequence", 10)
            frame = number(r, "frame", 10)
            while idx < len(polls) and polls[idx][0] < seq:
                last = polls[idx]
                idx += 1
            item = transfer(r)
            if not item or not last or not last[2] or not 0 <= frame-last[1] <= lag:
                pending = None
                continue
            dst, value = item
            if dst == 0x2040:
                pending = (seq, frame, last, value)
            elif pending and seq > pending[0] and frame == pending[1] and last == pending[2]:
                yield (frame, last[1], pending[3], value)
                pending = None
            else:
                pending = None


def native(path, mask, lag):
    last = None
    pending = None
    with path.open() as f:
        for line in f:
            if line.startswith("WORLD pad-sample "):
                r = fields(line)
                frame = number(r, "native_frame", 10)
                last = (frame, number(r, "held"))
            elif line.startswith("THERON_NATIVE_TII "):
                r = fields(line)
                frame = number(r, "native_frame", 10)
                item = transfer(r)
                if (not item or not last or last[1] != mask
                        or not 0 <= frame-last[0] <= lag):
                    pending = None
                    continue
                dst, value = item
                if dst == 0x2040:
                    pending = (frame, last, value)
                elif pending and pending[0] == frame and pending[1] == last:
                    yield (frame, last[0], pending[2], value)
                    pending = None
                else:
                    pending = None


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--input", type=Path, required=True)
    p.add_argument("--reference", type=Path, required=True)
    p.add_argument("--native", type=Path, required=True)
    p.add_argument("--mask", type=lambda s: int(s, 0), default=0x12)
    p.add_argument("--lag", type=int, default=16)
    p.add_argument("--reference-frame", type=int)
    p.add_argument("--native-frame", type=int)
    p.add_argument("--ordinal", type=int, default=0, help="zero-based matching pair per trace")
    a = p.parse_args()
    if a.ordinal < 0 or a.lag < 0 or not 0 < a.mask <= 255:
        p.error("invalid ordinal, lag or mask")
    import itertools
    def select(rows, frame, label):
        rows = (r for r in rows if frame is None or r[0] == frame)
        row = next(itertools.islice(rows, a.ordinal, None), None)
        if row is None:
            raise ValueError(f"no qualifying {label} pair")
        return row
    ref = select(reference(a.input, a.reference, a.mask, a.lag), a.reference_frame, "reference")
    nat = select(native(a.native, a.mask, a.lag), a.native_frame, "native")
    print(f"reference transfer_frame={ref[0]} poll_frame={ref[1]} bytes={ref[2]:02x},{ref[3]:02x}")
    print(f"native transfer_frame={nat[0]} last_sample_frame={nat[1]} bytes={nat[2]:02x},{nat[3]:02x}")
    if ref[2:] != nat[2:]:
        raise ValueError("transfer byte mismatch")
    print("MATCH: selected source-qualified transfer bytes agree.")
    print("Scope: observed pad samples and copy only. Align map/state independently. No collision or mouse parity claim.")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, KeyError, ValueError) as exc:
        raise SystemExit(str(exc)) from exc
