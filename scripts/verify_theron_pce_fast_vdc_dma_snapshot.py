#!/usr/bin/env python3
"""Replay observed CPU and internal DMA writes against a private VRAM snapshot."""
import heapq
from pathlib import Path
import sys


def fields(line, kind):
    parts = line.rstrip("\n").split()
    if not line.endswith("\n") or not parts or parts[0] != kind:
        raise ValueError(f"Invalid {kind} record")
    result = {}
    for part in parts[1:]:
        key, value = part.split("=", 1)
        if key in result:
            raise ValueError(f"Duplicate {key}")
        result[key] = value
    return result


def cpu_writes(path):
    with open(path, encoding="ascii") as f:
        if f.readline().strip() != "FIRESTAFF_THERON_PCE_FAST_VRAM_COMMIT_TRACE_V3":
            raise ValueError("Invalid CPU trace header")
        if not f.readline().startswith("source=mednafen-1.32.1-pce-fast-vdc-vwr-commit"):
            raise ValueError("Invalid CPU trace source")
        if not f.readline().startswith("scope=cpu-port-vwr-commits-only;"):
            raise ValueError("Invalid CPU trace scope")
        previous = -1
        for sequence, line in enumerate(f):
            row = fields(line, "vram_commit")
            if int(row["sequence"]) != sequence or int(row["chip"]) != 0:
                raise ValueError("Invalid CPU sequence or chip")
            event = int(row["event_sequence"])
            address, value = int(row["address"], 16), int(row["value"], 16)
            if event <= previous or not 0 <= address < 32768 or not 0 <= value < 65536:
                raise ValueError("Invalid CPU write")
            previous = event
            yield event, address, value, "cpu"


def dma_writes(path, boundary):
    with open(path, encoding="ascii") as f:
        if f.readline().strip() != "FIRESTAFF_THERON_PCE_FAST_VDC_DMA_WRITE_TRACE_V1":
            raise ValueError("Invalid DMA trace header")
        if f.readline().strip() != "source=mednafen-1.32.1-pce-fast-vdc-dma-write":
            raise ValueError("Invalid DMA trace source")
        previous, count = -1, 0
        for line in f:
            if line.startswith("vdc_dma_boundary "):
                row = fields(line, "vdc_dma_boundary")
                if int(row["sequence"]) != count or int(row["next_event_sequence"]) != boundary:
                    raise ValueError("DMA boundary differs from frame receipt")
                if f.read():
                    raise ValueError("Data after DMA boundary")
                return
            row = fields(line, "vdc_dma_write")
            if int(row["sequence"]) != count or count >= 2097152:
                raise ValueError("Invalid DMA sequence")
            event = int(row["event_sequence"])
            address, value = int(row["address"], 16), int(row["value"], 16)
            source = int(row["source_address"], 16)
            if event <= previous or not 0 <= address < 32768 or not 0 <= source < 32768 or not 0 <= value < 65536:
                raise ValueError("Invalid DMA write")
            previous, count = event, count + 1
            yield event, address, value, "dma"
        raise ValueError("Missing DMA boundary")


def receipt(path):
    lines = Path(path).read_text(encoding="ascii").splitlines()
    if not lines or lines[0] != "FIRESTAFF_THERON_PCE_FAST_VDC_FRAME_RECEIPT_V1":
        raise ValueError("Invalid frame receipt")
    values = dict(line.split("=", 1) for line in lines[1:])
    if values["capture_boundary"] != "after_VDC_RunFrame" or values["vdc_chips"] != "1":
        raise ValueError("Unsupported frame boundary")
    if int(values["rendered_frame"]) != int(values["input_script_frame"]):
        raise ValueError("Frame mismatch")
    return int(values["event_sequence"])


def main():
    if len(sys.argv) != 5:
        raise SystemExit("usage: verify_theron_pce_fast_vdc_dma_snapshot.py CPU_TRACE DMA_TRACE VRAM RECEIPT")
    cpu, dma, snapshot, frame = sys.argv[1:]
    try:
        boundary = receipt(frame)
        expected = Path(snapshot).read_bytes()
        if len(expected) != 65536:
            raise ValueError("Invalid VRAM size")
        replay, touched = bytearray(65536), set()
        counts = {"cpu": 0, "dma": 0}
        previous = -1
        for event, address, value, kind in heapq.merge(cpu_writes(cpu), dma_writes(dma, boundary)):
            if not previous < event < boundary:
                raise ValueError("Duplicate or out-of-bound event")
            previous = event
            replay[2 * address:2 * address + 2] = value.to_bytes(2, "little")
            touched.add(address)
            counts[kind] += 1
        if not touched:
            raise ValueError("No VRAM writes")
        mismatches = sum(replay[2 * a:2 * a + 2] != expected[2 * a:2 * a + 2] for a in touched)
        print(f"CPU={counts['cpu']} DMA={counts['dma']} touched={len(touched)} mismatched={mismatches}")
        return int(bool(mismatches))
    except (OSError, ValueError, KeyError) as exc:
        print(f"FAIL: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
