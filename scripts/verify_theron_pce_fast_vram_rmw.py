#!/usr/bin/env python3
"""Verify the bounded JP frame-3796 VRR/RAM transform/TIA/VWR capture."""

import argparse
import json
from pathlib import Path
import subprocess
import sys

UP_HEADER = "FIRESTAFF_THERON_WRITER_UPSTREAM_V1 shared=TheronTraceCDSharedEventSequence"
VRR_HEADER = "FIRESTAFF_THERON_VDC_READ_V1 shared=TheronTraceCDSharedEventSequence"
TIA_HEADER = ("FIRESTAFF_THERON_CAUSAL_TIA_V1 shared=TheronTraceCDSharedEventSequence "
              "scope=ram-to-vdc-tia-after-input-gate")
VWR_HEADER = (
    "FIRESTAFF_THERON_PCE_FAST_VRAM_COMMIT_TRACE_V5",
    "source=mednafen-1.32.1-pce-fast-vdc-vwr-commit-mpr-code-window",
    "scope=cpu-port-vwr-commits-only;dma-writes-excluded;prefix=omitted-until-controller-read-pc-raw-match",
)
STORES = (0xba21, 0xba2c, 0xba37, 0xba42)
READS = (0xba18, 0xba23, 0xba2e, 0xba39)


def require(condition, message):
    if not condition:
        raise ValueError(message)


def number(row, field, base=16):
    return int(row[field], base)


def load(path, headers, tags, index=None):
    lines = Path(path).read_text(encoding="ascii").splitlines()
    require(lines[:len(headers)] == list(headers), f"{path}: wrong header")
    result = []
    previous = -1
    for line in lines[len(headers):]:
        fields = line.split()
        require(fields and fields[0] in tags, f"{path}: unexpected or truncated row")
        row = {}
        for field in fields[1:]:
            key, value = field.split("=", 1)
            require(key not in row, f"{path}: duplicate field {key}")
            row[key] = value
        if index:
            require(number(row, index, 10) == len(result), f"{path}: missing {index}")
        event = number(row, "event_sequence", 10)
        require(event > previous, f"{path}: unordered event {event}")
        previous = event
        result.append((fields[0], row))
    require(result, f"{path}: empty trace")
    return result


def code(row, pc, prefix):
    require(number(row, "pc") == pc and number(row, "physical_pc") ==
            0x0e0000 + (pc & 0x1fff) and row["code_valid"] == "f" and
            row["code"].startswith(prefix), f"unexpected code at {pc:04x}")


def verify_transform(writer, events):
    """Return the input writer and check the three reads preceding this store."""
    event = number(writer, "event_sequence", 10)
    pc = number(writer, "pc")
    plane = STORES.index(pc)
    code(writer, pc, ("9562", "9563", "9572", "9573")[plane])
    address = number(writer, "address")
    require(0x1f0062 <= address <= 0x1f0081, "store outside buffer")
    old, mask, control = (events[event - n] for n in (6, 4, 2))
    for row, at, addr, prefix in (
        (old, READS[plane], address, ("b562", "b563", "b572", "b573")[plane]),
        (mask, READS[plane] + 2, 0x1f00a8, "25a8"),
        (control, READS[plane] + 4, 0x1f00b7, f"{0x0f + 16 * plane:02x}b70205"),
    ):
        require(row[0] == "read", "expected transform read")
        r = row[1]
        code(r, at, prefix)
        require(number(r, "address") == addr, "wrong transform operand address")
    old, mask, control = old[1], mask[1], control[1]
    for r in (old, mask, control):
        require(r["writer_valid"] == "1", "missing operand writer")
        prior_event = number(r, "writer_event", 10)
        require(prior_event < number(r, "event_sequence", 10), "late operand writer")
        prior = events[prior_event]
        require(prior[0] == "write" and prior[1]["pc"] == r["writer_pc"] and
                prior[1]["address"] == r["address"] and
                prior[1]["value"] == r["value"] == r["writer_value"],
                "operand writer mismatch")
    require(mask["writer_pc"] == "b9d6", "missing mask producer")
    a8 = events[number(mask, "writer_event", 10)][1]
    code(a8, 0xb9d6, "85a8")
    a9 = events[number(mask, "writer_event", 10) - 3]
    require(a9[0] == "write", "missing complementary mask")
    code(a9[1], 0xb9d2, "85a949ff")
    require(number(a9[1], "address") == 0x1f00a9, "wrong mask address")
    lookup = events[number(a9[1], "event_sequence", 10) - 2]
    require(lookup[0] == "read", "missing lookup read")
    code(lookup[1], 0xb9cf, "bd91b9")
    instruction = events[number(lookup[1], "event_sequence", 10) - 1]
    require(instruction[0] == "instruction", "missing lookup instruction")
    code(instruction[1], 0xb9cf, "bd91b9")
    require(number(lookup[1], "address") == 0x0e1991 + number(instruction[1], "x"),
            "wrong lookup address")
    require(number(a8, "value") == (number(a9[1], "value") ^ 255) and
            a9[1]["value"] == lookup[1]["value"], "mask complement mismatch")
    m = number(a9[1], "value")
    expected = (number(old, "value") & (m ^ 255)) | (
        m if number(control, "value") & (1 << plane) else 0)
    require(number(writer, "value") == expected, "transform output mismatch")
    return old


def store_observation(writer, old, events):
    """Describe a store after verify_transform has validated its operands."""
    event = number(writer, "event_sequence", 10)
    return {
        "frame": number(writer, "frame", 10),
        "store_event": event,
        "store_pc": number(writer, "pc"),
        "ram_address": number(writer, "address"),
        "plane": STORES.index(number(writer, "pc")),
        "old": number(old, "value"),
        "mask": number(events[event - 4][1], "value") ^ 255,
        "control": number(events[event - 2][1], "value"),
        "output": number(writer, "value"),
    }


def verify(up_path, vrr_path, tia_path, vwr_path):
    upstream = load(up_path, (UP_HEADER,), {"read", "write", "instruction"}, "row")
    vrr = load(vrr_path, (VRR_HEADER,), {"vdc_read"}, "row")
    tia = load(tia_path, (TIA_HEADER,), {"causal_tia"}, "row")
    vwr = load(vwr_path, VWR_HEADER, {"vram_commit"}, "sequence")
    events = {number(row, "event_sequence", 10): (tag, row)
              for tag, row in upstream}
    require(len(vrr) == 128 and len(tia) == 2560, "incomplete frame-3796 capture")
    vrr_by_write = {}
    for index, (_, r) in enumerate(vrr):
        require(r["frame"] == "3796" and r["pc"] == "b9c5" and
                r["chip"] == "0" and r["select"] == "02" and
                r["valid"] == "1" and r["buffer"] == r["vram_word"],
                "invalid VRR read")
        port = number(r, "port")
        require(port == 2 + index % 2, "invalid VRR port order")
        start = number(vrr[index - index % 32][1], "marr")
        require(number(r, "marr") == start + (index % 32) // 2, "invalid VRR address")
        e = number(r, "event_sequence", 10)
        tag, read = events[e + 1]
        require(tag == "read" and read["pc"] == "b9c5" and
                number(read, "address") == 0x1fe000 + port, "missing VRR bus read")
        word = number(r, "buffer")
        value = (word >> (8 * (port - 2))) & 255
        require(number(read, "value") == value, "VRR byte mismatch")
        tag, write = events[e + 2]
        require(tag == "write" and write["pc"] == "b9c5" and
                number(write, "value") == value and
                number(write, "address") == 0x1f0062 + index % 32,
                "missing VRR RAM write")
        code(write, 0xb9c5, "f3020062")
        vrr_by_write[e + 2] = write
    stores = {e: r for e, (tag, r) in events.items() if tag == "write" and
              number(r, "pc") in STORES and r["frame"] == "3796"}
    require(len(stores) == 128, "incomplete transform stores")
    old_by_store = {}
    observations = []
    for e, r in stores.items():
        old = verify_transform(r, events)
        require(old["writer_pc"] == "b9c5" and
                number(old, "writer_event", 10) in vrr_by_write,
                "old byte lacks VRR provenance")
        old_by_store[e] = number(old, "writer_event", 10)
        observations.append(store_observation(r, old, events))
    require(set(old_by_store.values()) == set(vrr_by_write), "unjoined VRR reads")
    commits = {number(r, "event_sequence", 10): r for _, r in vwr
               if r["logical_pc"] == "b9fc"}
    require(len(commits) == 1280, "incomplete VWR commits")
    used_stores, used_commits = set(), set()
    for i in range(0, len(tia), 2):
        pair = [r for _, r in tia[i:i + 2]]
        for j, r in enumerate(pair):
            e = number(r, "writer_event", 10)
            offset = (i + j) % 32
            plane = (offset // 16) * 2 + offset % 2
            require(r["frame"] == "3796" and r["pc"] == "b9fc" and
                    r["physical_pc"] == "0e19fc" and r["writer_valid"] == "1" and
                    number(r, "destination") == 0x1fe002 + j and
                    number(r, "source") == 0x1f0062 + offset and
                    r["writer_pc"] == f"{STORES[plane]:04x}",
                    "invalid TIA source or destination")
            require(e in stores and e < number(r, "event_sequence", 10),
                    "missing or late TIA writer")
            w = stores[e]
            vrr_index = (i // 640) * 32 + offset
            require(old_by_store[e] ==
                    number(vrr[vrr_index][1], "event_sequence", 10) + 2,
                    "wrong VRR source group")
            require(w["pc"] == r["writer_pc"] and w["address"] == r["source"] and
                    w["value"] == r["value"] == r["writer_value"],
                    "TIA writer mismatch")
            used_stores.add(e)
        event = number(pair[1], "event_sequence", 10) + 1
        require(event in commits, "missing VWR commit")
        c = commits[event]
        start = number(vrr[(i // 640) * 32][1], "marr")
        require(c["chip"] == "0" and c["physical_pc"] == "0e19fc" and
                number(c, "address") == start + (i % 640) // 2 and
                c["code_bytes"].startswith("e3622002") and
                c["low"] == pair[0]["value"] and c["high"] == pair[1]["value"] and
                number(c, "value") == number(pair[0], "value") +
                (number(pair[1], "value") << 8), "VWR output mismatch")
        used_commits.add(event)
    require(used_stores == set(stores) and used_commits == set(commits),
            "unjoined stores or VWR commits")
    return len(stores), len(tia), len(commits), observations


def verify_native_helper(observations, executable):
    """Compare complete traced tiles with the native four-plane helper."""
    require(len(observations) % 32 == 0, "incomplete tile group")
    cases, expected = [], []
    for i in range(0, len(observations), 32):
        group = observations[i:i + 32]
        mask, control = group[0]["mask"], group[0]["control"]
        require(all(r["mask"] == mask and r["control"] == control for r in group),
                "inconsistent plane group inputs")
        old, output = [0] * 32, [0] * 32
        for index, row in enumerate(group):
            plane, line = index % 4, index // 4
            offset = (plane // 2) * 16 + line * 2 + plane % 2
            require(row["plane"] == plane and row["ram_address"] == 0x1f0062 + offset,
                    "wrong tile plane address")
            old[offset], output[offset] = row["old"], row["output"]
        cases.append(" ".join(map(str, [*old, mask, control])))
        expected.append(tuple(output))
    result = subprocess.run([executable, "--tiles"], input="\n".join(cases) + "\n",
                            text=True, capture_output=True, check=True)
    actual = [tuple(map(int, row.split())) for row in result.stdout.splitlines()]
    require(actual == expected, "native plane helper differs from traced stores")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("upstream", "vrr", "tia", "vwr"):
        parser.add_argument("--" + name, required=True, type=Path)
    parser.add_argument("--observations", action="store_true",
                        help="emit verified per-store JSON lines on stdout")
    parser.add_argument("--native-helper", type=Path,
                        help="compare traced plane groups with the native test executable")
    args = parser.parse_args()
    try:
        stores, bytes_sent, commits, observations = verify(
            args.upstream, args.vrr, args.tia, args.vwr)
        if args.native_helper:
            verify_native_helper(observations, args.native_helper)
    except (OSError, ValueError, KeyError, IndexError, subprocess.SubprocessError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1
    if args.observations:
        for observation in observations:
            print(json.dumps(observation, sort_keys=True))
    print(f"PASS: {stores} transform stores, {bytes_sent} TIA bytes, {commits} VWR commits",
          file=sys.stderr if args.observations else sys.stdout)
    return 0


if __name__ == "__main__":
    sys.exit(main())
