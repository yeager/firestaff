#!/usr/bin/env python3
"""Check the private JP cold RNG write stream and its shared gate marker."""
import hashlib
import os
import pathlib
import sys

WRITES_SHA = "8524959f9b0496a2db85183c242fdffa9eb8d8f8b93418421f157de4041a1714"
GATE_SHA = "18c40936b727dab80eb7092f7db072a2aadf92d1150cd968b2781bb4e7fc44ac"


def seed(first, second):
    total = ((first << 1) & 255) + 0x42 + (first >> 7)
    return total & 255, ((second + 0x64 + (total >> 8)) & 255) ^ 0x4D


def advance(low, high):
    rotated = ((low << 1) | (low >> 7)) & 255
    total = rotated + 0x4E + (low >> 7)
    low = (total & 255) ^ 0x3A
    high = ((low ^ high) + 0xC3 + (total >> 8)) & 255
    return low, high


def fields(line):
    return dict(word.split("=", 1) for word in line.split() if "=" in word)


def read_checked(path, expected):
    data = pathlib.Path(path).read_bytes()
    if hashlib.sha256(data).hexdigest() != expected:
        raise ValueError("unexpected private capture identity")
    return data.decode("ascii").splitlines()


def verify(writes_path, gate_path):
    lines = read_checked(writes_path, WRITES_SHA)
    gate_lines = read_checked(gate_path, GATE_SHA)
    if len(gate_lines) != 1 or len(lines) != 23:
        raise ValueError("unexpected capture length")
    gate = fields(gate_lines[0])
    if (gate["event_sequence"], gate["timer"], gate["frame"], gate["pc"],
        gate["pose"], gate["enabled"], gate["busy"], gate["count"],
        gate["seed"], gate["override"]) != (
            "18", "07", "4232", "cb9a", "010000", "01", "00", "00",
            "2942", "00000000000000"):
        raise ValueError("unexpected gate")
    rows = [fields(line) for line in lines[1:]]
    if [int(row["sequence"]) for row in rows] != list(range(22)):
        raise ValueError("write sequence discontinuity")
    if [int(row["event_sequence"]) for row in rows] != list(range(18)) + list(range(19, 23)):
        raise ValueError("shared sequence discontinuity")
    seeded = seed(0, 0)
    if seeded != (0x42, 0x29):
        raise ValueError("seed arithmetic mismatch")
    expected = [
        ("28b9", "42", "4650"), ("28ba", "29", "465a"),
        ("28bb", "29", "465d"),
    ]
    state = seeded
    for _ in range(2):
        state = advance(*state)
        expected.extend([("28b9", f"{state[0]:02x}", "466d"),
                         ("28ba", f"{state[1]:02x}", "4675")])
    actual = [(row["logical_address"], row["value"], row["writer_pc"])
              for row in rows[15:]]
    if actual != expected or any(int(row["writer_physical_pc"], 16) != (0x68 << 13 | (int(row["writer_pc"], 16) & 0x1FFF))
                                 for row in rows[15:]):
        raise ValueError("source RNG writes differ")
    return state


if __name__ == "__main__":
    paths = sys.argv[1:] if len(sys.argv) == 3 else [
        os.environ.get("FIRESTAFF_THERON_V1_COLD_RNG_WRITES"),
        os.environ.get("FIRESTAFF_THERON_V1_COLD_RNG_GATE"),
    ]
    if len(sys.argv) not in (1, 3):
        raise SystemExit("usage: verify_theron_v1_cold_rng_jp.py PRIVATE_WRITES PRIVATE_GATE")
    if not all(paths):
        print("SKIP: private cold RNG captures not provided")
        raise SystemExit(77)
    try:
        verify(*paths)
    except (OSError, ValueError, KeyError) as exc:
        raise SystemExit(str(exc)) from exc
    print("PASS: cold JP seed, gate and two RNG advances")
