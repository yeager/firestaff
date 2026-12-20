"""Compare the composer slot writes with authenticated Ymir captures."""
import hashlib
import os
from pathlib import Path
import subprocess
import struct
import sys
import tarfile

ARCHIVES = {
    "control-down-captures": "aec86838b7b2ce233cd808d0c93a8db4357f70525457665bbead5a1de7e3c79c",
    "up-a-capture": "bd356db27b3bc5aa1706c376856b2ed16dd7c29e2627f1da8e5698c7451cce4c",
    "diag-up-right-a-capture": "648625e2d61f122fdbd33c35bbda096e79ce5b24074b5f60e3ab45032c348175",
    "right-a-capture": "b33ac894d74471b008832a6e8bf1a39a45ff2ce71e25dece41f2d5160f75c467",
    "diag-down-right-a-capture": "7a8e3c8423d67b2f59da3628406643236f7fa22d3157ad422f2e2bb2b337c094",
    "down-a-capture": "c898b58eb6da2b0885e9e1d74466adb7ee89f9bc89acecffb38d9778abba16d6",
    "diag-down-left-a-capture": "7eee3d5b680c641888f17a35ab8a50a78d0cdb96a8879f86b9864a9f61e21919",
    "four-action0-capture": "994fbffc33bf1f2dce04f2227f4b48e14183dd05fc0a411b9df772282e61ad83",
}


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_MAGIC_COMPOSER_EVIDENCE")
    dm = os.environ.get("FIRESTAFF_NEXUS_MAGIC_COMPOSER_DM")
    if len(sys.argv) != 2 or not root or not dm or not Path(dm).is_file():
        return 77
    if hashlib.sha256(Path(dm).read_bytes()).hexdigest() != (
        "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124"
    ):
        raise SystemExit("Retail DM.BIN identity mismatch")
    captures = {}
    rows = {}
    for name, digest in ARCHIVES.items():
        path = Path(root) / (name + ".tar.gz")
        if not path.is_file():
            return 77
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise SystemExit(f"Capture identity mismatch: {name}")
        with tarfile.open(path) as archive:
            members = [m for m in archive if m.name.endswith("/wram-hi.bin")]
            if name == "control-down-captures":
                members = [m for m in members if "clean-control" in m.name]
            if len(members) != 1:
                raise SystemExit(f"Unexpected capture members: {name}")
            ram = archive.extractfile(members[0]).read()
        if len(ram) != 0x100000:
            raise SystemExit("Unexpected high WRAM size")
        base = 0x7fba0
        rows[name] = ram[base:base + 0x131]
        captures[name] = (
            ram[base + 0x3d:base + 0x42].hex(),
            struct.unpack_from(">i", ram, base + 0x10)[0],
            struct.unpack_from(">I", ram, base + 0x54)[0],
            struct.unpack_from(">H", ram, base + 0x114)[0],
            struct.unpack_from(">H", ram, 0x800f2)[0],
        )

    def append(row, action, applied):
        output = subprocess.check_output(
            [sys.argv[1], row, str(action), str(applied)], text=True).split()
        return int(output[0]), output[1]

    def apply(state, action, bypass=0, operation="--apply"):
        row, mana, attributes, condition, mode = state
        output = subprocess.check_output(
            [sys.argv[1], operation, dm, row, str(action), str(mode),
             str(condition), str(bypass), str(mana), str(attributes)], text=True
        ).split()
        result, row, mana, attributes, cost = output
        return int(result), (row, int(mana), int(attributes), condition, mode), int(cost)

    initial_state = captures["control-down-captures"]
    row, mana, attributes, condition, mode = initial_state

    def select_input(value):
        return subprocess.check_output(
            [sys.argv[1], "--select", dm, row, value, str(mode), str(condition),
             "0", str(mana), str(attributes)], text=True).strip()

    centers = ((285, 79), (297, 85), (303, 97), (297, 109),
               (285, 115), (273, 109), (267, 97), (273, 85))
    directions = (1, 3, 2, 6, 4, 12, 8, 9)
    for slot, ((x, y), mask) in enumerate(zip(centers[:6], directions[:6])):
        expected = select_input(str(slot))
        if select_input(f"p:{x}:{y}") != expected or select_input(f"d:{mask}") != expected:
            raise SystemExit(f"Ring input differs from direct selection {slot}")
    if select_input("p:0:0").split()[0] != "0" or select_input("d:5").split()[0] != "0":
        raise SystemExit("Unrecognized ring input was accepted")
    names = ("up-a-capture", "diag-up-right-a-capture", "right-a-capture",
             "diag-down-right-a-capture", "down-a-capture", "diag-down-left-a-capture")
    def row_probe(row, *args):
        fields = subprocess.check_output([sys.argv[1], *args], input=row, text=False).decode().split()
        return [int(x) for x in fields[:5]], bytes.fromhex(fields[5])

    for slot, ((x, y), mask) in enumerate(zip(centers[:6], directions[:6])):
        for request in (f"s:{slot}", f"p:{x}:{y}", f"d:{mask}"):
            fields, updated = row_probe(rows["control-down-captures"], "--row", dm,
                request, str(mode), "0")
            assert fields[0:2] == [1, slot]
            assert updated[0x3d:0x42].hex() == select_input(str(slot)).split()[1]
            assert struct.unpack_from(">i", updated, 0x10)[0] == captures[names[slot]][1]
            assert fields[2] == mana - captures[names[slot]][1]
    fields, submitted = row_probe(rows["up-a-capture"], "--row-submit", "65535", "65023")
    assert fields[0] == 1 and fields[3:] == [1, 32]
    assert submitted[0x3d] == 0
    assert submitted[0x3e:0x42] == rows["up-a-capture"][0x3e:0x42]
    initial = initial_state[0]
    for action, name in enumerate(names):
        if append(initial, action, 1) != (1, captures[name][0]):
            raise SystemExit(f"Composer mismatch for {name}")
    if append(initial, 0, 0) != (0, initial) or append(initial, 6, 1) != (-1, initial):
        raise SystemExit("Rejected action changed the composer")
    row = initial
    for cursor in range(4):
        result, row = append(row, 0, 1)
        if result != (2 if cursor == 3 else 1):
            raise SystemExit("Unexpected composer result")
    if row != captures["four-action0-capture"][0]:
        raise SystemExit("Full composer differs from Ymir")
    for action, name in enumerate(names):
        result, state, cost = apply(initial_state, action)
        actual = captures[name]
        if result != 1 or state[:2] != actual[:2] or cost != initial_state[1] - actual[1]:
            raise SystemExit(f"Resource mismatch for {name}: {state[:2]}, cost {cost}")
        # The frame-end captures have already cleared the resource flags.
        literal = int.from_bytes(Path(dm).read_bytes()[0x1d304:0x1d306], "big")
        if state[2] != initial_state[2] | literal | 0x400000:
            raise SystemExit(f"Resource literal mismatch for {name}")
    state = initial_state
    for cursor in range(4):
        result, state, _ = apply(state, 0)
        if result != (2 if cursor == 3 else 1):
            raise SystemExit("Unexpected resource update result")
    full_state = state
    if state[:2] != captures["four-action0-capture"][:2]:
        raise SystemExit(f"Full resource sequence differs from Ymir: {state[:2]}")
    result, state, cost = apply(initial_state, 0, bypass=1)
    if (result != 1 or state[1] != initial_state[1]
            or state[2] != initial_state[2] | 0x400000 or cost != 1):
        raise SystemExit("Resource bypass modified mana or attributes")
    # Undo is source-derived. The captured full state supplies authentic input.
    state = full_state
    refunded = []
    for _ in range(4):
        result, state, cost = apply(state, 0, operation="--undo")
        if result != 3:
            raise SystemExit("Undo failed")
        refunded.append(cost)
    if state[:2] != initial_state[:2] or refunded != [2, 4, 2, 1]:
        raise SystemExit(f"Undo did not restore the initial state: {state}, {refunded}")
    result, unchanged, cost = apply(state, 0, operation="--undo")
    if result != 7 or unchanged != state or cost != -1:
        raise SystemExit("Empty undo changed state")
    print("PASS: six actions and the full sequence match Ymir; source-derived undo restores state")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
