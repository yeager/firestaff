"""Verify spell preparation with the retail failure and success captures."""
import csv
import hashlib
import os
from pathlib import Path
import subprocess
import sys

HASHES = {
    "spell-award-base/fail-award.csv": "8c9e621cc5c0d7c1a878c1fdc2de9dfdc8b1b66e6c0be657de1772d46f0a4ff3",
    "spell-skill-value/fail-rng.csv": "aa6eeb689bc605c058e6d5be3a76f988b399b774121080c9d0356c62ada56399",
    "spell-skill-value/score-rng.csv": "25c0d37f107f71783090e2eaea7da03640531fa8f474e30ef432e6c6362d72fb",
    "RHIFIX.BIN": "472cfeb21b9023dde9d4857c6faad90b4794ee2a3195b2e100f4aedd007235e3",
    "skill-gate/skill.csv": "3a83e4e25b2bde198fc7233da98b662a4cb4315b932cba5f2efbb946315be944",
    "skill-gate/roll.csv": "10bcc611a7864269a58f2cf603d7cb50149d15fb0300257142735825e177a304",
    "skill-gate/wram-hi.bin": "bf83dbbc253791a5f9c8cf14f974d27699d762e4911acf086067845910ca0adc",
    "skill-success/skill.csv": "3c44d4a05982230c7f5d5fe97885354aed21c44b256c0d88cda715d8b0aed77c",
    "skill-success/wram-hi.bin": "48a69cc5a22cd0562343f6db804244b43a663556de9b936d1730f07a82c6d040",
    "skill-boundary/skill.csv": "249fa10b5c8c3c3714d0a0d34ccd5a5c22441d2469bb026059aa1e64f8651cab",
    "skill-boundary/roll.csv": "eccbc42a42e84f5308937e22bb34dd84d79bdaee4d8dbd72a8459b7194cd7a89",
    "skill-boundary/wram-hi.bin": "1ab61e6a760e0262be52841a3da2c51535db4728e39e2b9461741cf3ae8b8fa4",
    "timer-effect/DM.BIN": "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124",
    "timer-effect/0602c8f8.csv": "caa6e4fe2afaa320d778a9d976d09b239ded38de7c87ea303544b898bbf98af0",
    "timer-effect/timer-writes.csv": "be23b6c2c99893e2328a25ee59d76b619dbb35b50462d2b35fd13000b0a8e6f2",
}


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_MAGIC_SUBMIT_EVIDENCE")
    if not root or len(sys.argv) != 2:
        return 77
    root = Path(root)
    for name, digest in HASHES.items():
        path = root / name
        if not path.is_file():
            return 77
        assert hashlib.sha256(path.read_bytes()).hexdigest() == digest, name
    def trace(name):
        with (root / name / "skill.csv").open(newline="") as stream:
            return list(csv.DictReader(stream))[0]
    fail, success = trace("skill-gate"), trace("skill-success")
    assert int(fail["r0"], 0) == 1 and int(success["r0"], 0) == 3
    assert int(success["r13"], 0) == 0x60c7934 + 5 * 28
    with (root / "skill-gate/roll.csv").open(newline="") as stream:
        roll = int(list(csv.DictReader(stream))[0]["r0"], 0)
    def prepare(actions, capture, rolls, blocked):
        trace_row = trace(capture)
        offset = int(trace_row["r14"], 0) - 0x06000000
        return subprocess.check_output(
            [sys.argv[1], str(root / "RHIFIX.BIN"), actions, "--prepare",
             str(root / capture / "wram-hi.bin"), hex(offset), bytes(rolls).hex(),
             str(blocked)], text=True).strip()
    assert prepare("dae0e980", "skill-gate", [], 0) == "1 0 999"
    assert prepare("dae0e980", "skill-gate", [roll], 1) == "2 1 999"
    assert prepare("dae0e980", "skill-gate", [72, 72], 1) == "3 2 999"
    assert prepare("dae0e980", "skill-gate", [72, 72], 0) == "4 2 0"
    boundary = trace("skill-boundary")
    assert int(boundary["r0"], 0) == 1 and int(boundary["r10"], 0) == 2
    with (root / "skill-boundary/roll.csv").open(newline="") as stream:
        boundary_roll = int(list(csv.DictReader(stream))[0]["r0"], 0)
    assert prepare("dae18080", "skill-boundary", [], 0) == "1 0 999"
    assert prepare("dae18080", "skill-boundary", [boundary_roll], 0) == "2 1 999"
    assert prepare("dae38080", "skill-success", [], 0) == "4 0 5"
    assert prepare("dae38080", "skill-success", [], 1) == "3 0 999"
    assert prepare("dae0ec80", "skill-gate", [], 0) == "0 0 999"
    def prepare_rng(actions, capture, rolls, blocked):
        offset = int(trace(capture)["r14"], 0) - 0x06000000
        return subprocess.check_output(
            [sys.argv[1], str(root / "RHIFIX.BIN"), actions, "--prepare-rng",
             str(root / capture / "wram-hi.bin"), hex(offset), bytes(rolls).hex(),
             str(blocked)], text=True).strip()
    def initial_draw(name):
        with (root / "spell-skill-value" / name).open(newline="") as stream:
            return int(next(csv.DictReader(stream))["r0"], 0) & 7
    first = initial_draw("score-rng.csv")
    failed_first = initial_draw("fail-rng.csv")
    assert prepare_rng("dae38080", "skill-success", [], 0) == "1 0 999 999"
    assert prepare_rng("dae38080", "skill-success", [first], 0) == "4 1 5 43"
    assert prepare_rng("dae38080", "skill-success", [first], 1) == "3 1 999 999"
    assert prepare_rng("dae0e980", "skill-gate", [failed_first], 0) == "1 1 999 999"
    assert prepare_rng("dae0e980", "skill-gate", [failed_first, roll], 0) == "2 2 0 16"
    assert prepare_rng("dae0ec80", "skill-gate", [], 0) == "0 0 999 999"
    def cast_event(actions, capture, rolls, blocked, ignore=False, row=False):
        offset = int(trace(capture)["r14"], 0) - 0x06000000
        return subprocess.check_output(
            [sys.argv[1], str(root / "RHIFIX.BIN"), actions,
             "--row-cast-event" if row else ("--cast-event-ignore" if ignore else "--cast-event"),
             str(root / capture / "wram-hi.bin"), hex(offset), bytes(rolls).hex(),
             str(blocked)], text=True).strip()
    assert cast_event("dae38080", "skill-success", [first], 0) == "5 1 5 43 999 999 3 dae38080"
    assert cast_event("dae38080", "skill-success", [first], 1) == "4 1 999 999 120 1 0 80808080"
    assert cast_event("dae0e980", "skill-gate", [failed_first, roll], 0) == "3 2 0 16 999 999 3 dae0e980"
    assert cast_event("dae0ec80", "skill-gate", [], 0) == "2 0 999 999 120 0 0 80808080"
    assert cast_event("dae0e980", "skill-gate", [failed_first], 0) == "1 1 999 999 999 999 3 dae0e980"
    assert cast_event("dae38080", "skill-success", [first], 0, True) == "0 0 999 999 999 999 3 dae38080"
    with (root / "spell-award-base/fail-award.csv").open(newline="") as stream:
        failure_award, = csv.DictReader(stream)
    assert int(failure_award["r6"], 0) == 16
    for actions, capture, rolls, blocked in (
        ("dae38080", "skill-success", [first], 0),
        ("dae38080", "skill-success", [first], 1),
        ("dae0e980", "skill-gate", [failed_first, roll], 0),
        ("dae0e980", "skill-gate", [failed_first], 0),
        ("dae0ec80", "skill-gate", [], 0),
    ):
        actual = cast_event(actions, capture, rolls, blocked, row=True)
        expected = cast_event(actions, capture, rolls, blocked)
        assert actual == expected, (actions, actual, expected)
    def effect5(actions, capture, rolls, blocked, value):
        trace_row = fail if capture == "skill-gate" else success
        offset = int(trace_row["r14"], 0) - 0x06000000
        return subprocess.check_output(
            [sys.argv[1], str(root / "RHIFIX.BIN"), actions, "--effect5-cast",
             str(root / capture / "wram-hi.bin"), hex(offset), bytes(rolls).hex(),
             str(blocked), str(root / "timer-effect/DM.BIN"), str(value)],
            text=True).strip()
    with (root / "timer-effect/0602c8f8.csv").open(newline="") as stream:
        old = int(list(csv.DictReader(stream))[0]["r0"], 0)
    with (root / "timer-effect/timer-writes.csv").open(newline="") as stream:
        written = int(list(csv.DictReader(stream))[0]["value"], 0)
    assert effect5("dae38080", "skill-success", [], 0, old) == f"4 0 1 {written}"
    assert effect5("dae38080", "skill-success", [], 1, old) == f"3 0 0 {old}"
    assert effect5("dae0e980", "skill-gate", [roll], 0, old) == f"2 1 0 {old}"
    print("Retail spell preparation agrees with captured failure and success")
    return 0


if __name__ == "__main__":
    sys.exit(main())
