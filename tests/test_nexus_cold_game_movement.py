"""Verify native movement and turning against pinned Ymir input captures."""
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

INPUTS = {
    ("strafe-left", False): (
        "82ef85c09e61a13853cd9f62abde5554f76d823a013dab25c14d675e4fd16d7d",
        "ccdd890d07ad8a49a44679c625002d05aed403eeee869d9ee0f6fdbacf8d34be"),
    ("strafe-left", True): (
        "d478b48ca7359dbbdc46d50bab43adc1150a421c4f14d94f5442b7590d9d1e96",
        "1c9992c5f52278e6d5ba66c21a794722ebeff79b3056de466021cbefff25ad12"),
    ("strafe-right", False): (
        "473ea84c7927dc4b382b75335087c16a9eeaf86afb7de475870ec9e70612a8bd",
        "1750899f83df3044353a5fc8cfd163eb98acde9af5617d542fcadaa85cf0dde2"),
    ("strafe-right", True): (
        "943134fdff67747de3039ae4386d6d5a844163fce4982667ca5a888697656452",
        "6dec4fd16923bb499253ee9f77159955dff1395c572dd9876a50fd1a0ce083d5"),
    ("backward", False): (
        "46f2da1d60f2aecd5edb15b104665567f9fd57302809fe28d49f25c3a0641e5c",
        "d5d954f0367c10e6f86ec1e716048f895e3f887c2ac7571854966974f7a621c3"),
    ("backward", True): (
        "805a84f511f1b54a76690ef05c7c4c24e77634334c7a2c51bff7bf00e394499a",
        "df94dc4c6ede43201153851f92a0fd445e3e5841d50e9ecdaf8849dc6b99108a"),
    ("left", False): (
        "24cd7e5e192388d419150447096962cc91f1191aefd9b360ffbbc6ff6e229a49",
        "32f8c4be49df39a871ff311775158cc8161a193ec183554b35d2b8e7de289bda"),
    ("left", True): (
        "f733443515d0216d4d09d8cdb27533e5c7f8aaa847e8096132bf70f0d13e83cf",
        "8476f2af03c5d38df637834b34ea189c5caa841008d561e456f2afc77b5224ab"),
    ("right", False): (
        "365a599e89886513707f95047d1add3b2eb42521f6ab6cbb82f3076de3e3a4dc",
        "f19a32192f793d2107f51ad55b3c7fcb77e6e19e6e8bbc0aac543b1ce8160e7a"),
    ("right", True): (
        "d8d93ccde9f98266b869d012272e56cd83662592333dd85337546290ed3d11ce",
        "37ba7697cdc012478fe735a69b5adcf196006943e6da30fd878c2e2a192ea9da"),
}

FILES = {
    "wram-hi.bin": "e1dd86594e0e9db7358a6a38cce86aa69d1d67a5207bc976a6aab1cd85986940",
    "smpc-input-trace.csv": "80999531bd22dd928d772ed99e8f687821b91e97c2e28cd3944d30577496876b",
}


def main():
    mode = sys.argv[2] if len(sys.argv) == 3 else ""
    if len(sys.argv) not in (2, 3) or mode not in ("", "--long", "--down-contact", "--left", "--left-long",
                                                     "--right", "--right-long",
                                                     "--backward", "--backward-long", "--strafe-left", "--strafe-left-long",
                                                     "--strafe-right", "--strafe-right-long"):
        return 2
    long_run = mode.endswith("long")
    command = next((name for name in ("strafe-left", "strafe-right", "left", "right", "backward")
                 if mode.startswith("--" + name)), None)
    variable = (f"FIRESTAFF_NEXUS_COLD_GAME_{command.upper().replace('-', '_')}_{'LONG_' if long_run else ''}DUMP_DIR"
                if command else "FIRESTAFF_NEXUS_COLD_GAME_UP_LONG_DUMP_DIR" if long_run else
                "FIRESTAFF_NEXUS_COLD_GAME_UP_DUMP_DIR")
    if mode == "--down-contact":
        command = "backward"
        variable = "FIRESTAFF_NEXUS_COLD_GAME_DOWN_CONTACT_DUMP_DIR"
    directory = os.environ.get(variable)
    if (not directory or not os.environ.get("FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR")
            or not os.environ.get("FIRESTAFF_NEXUS_COLD_GAME_RETAIL_DIR")):
        print("SKIP: authenticated cold movement inputs unavailable")
        return 77
    root = Path(directory)
    if mode == "--down-contact":
        files = dict(zip(("wram-hi.bin", "smpc-input-trace.csv"), (
            "60606dbfa428716f734b1898144b7afa9650c119d292fe5de86c285312005f24",
            "da896665fae3ba6383debcd9e2d812a647b83a31387689cc3da77841d00bcfb0")))
    elif command:
        files = dict(zip(("wram-hi.bin", "smpc-input-trace.csv"), INPUTS[command, long_run]))
    elif long_run:
        files = {
            "wram-hi.bin": "d7529f2e82451f1086a0ffbf601783cc589ce7154a3e6e01b96894ef5c3adceb",
            "smpc-input-trace.csv": "5bcb30bf01ce96916874bc01ee967e70c47f3e4983020acbd7cb6bd7a188a63c",
        }
    else:
        files = FILES
    for name, digest in files.items():
        path = root / name
        if not path.is_file():
            print(f"SKIP: missing {name}")
            return 77
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            print(f"FAIL: Ymir movement evidence hash mismatch for {name}")
            return 1
    ram = (root / "wram-hi.bin").read_bytes()
    if len(ram) != 0x100000:
        return 1
    with tempfile.TemporaryDirectory(prefix="nexus-cold-movement-") as directory:
        output = Path(directory) / "pose.json"
        depth_output = Path(directory) / "depth.csv"
        shift_output = Path(directory) / "shift.csv"
        env = os.environ.copy()
        env["FIRESTAFF_NEXUS_COLD_LAUNCH_POSE_OUT"] = str(output)
        env["FIRESTAFF_NEXUS_COLD_LAUNCH_DEPTH_OUT"] = str(depth_output)
        env["FIRESTAFF_NEXUS_COLD_LAUNCH_SHIFT_OUT"] = str(shift_output)
        env["FIRESTAFF_NEXUS_COLD_LAUNCH_STEPS"] = (
            "48" if mode == "--down-contact" else "29" if long_run else "1")
        env["FIRESTAFF_NEXUS_COLD_LAUNCH_COMMAND"] = command or "forward"
        env["FIRESTAFF_NEXUS_GAMEPLAY_CAPTURE_DIR"] = env["FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR"]
        process = subprocess.run([sys.argv[1]], env=env, capture_output=True)
        if process.returncode:
            sys.stderr.buffer.write(process.stderr)
            return 1
        pose = json.loads(output.read_text())
        depth = tuple(map(int, depth_output.read_text().strip().split(",")))
        shift, _, _, far_depth = map(int, shift_output.read_text().strip().split(","))
    camera = ram[0x9707c:0x970a0]
    origin = list(struct.unpack_from(">III", camera, 12))
    angles = list(struct.unpack_from(">HHH", camera, 24))
    placement = ram[0x746e8:0x746f8].hex()
    if depth[0] != struct.unpack_from(">i", ram, 0x96880)[0]:
        print(f"FAIL: native bucket origin {depth[0]} differs from Ymir")
        return 1
    if depth[1] != struct.unpack_from(">i", ram, 0x970c0)[0]:
        print(f"FAIL: native grid depth {depth[1]} differs from Ymir")
        return 1
    if shift != struct.unpack_from(">i", ram, 0x96884)[0] or far_depth != struct.unpack_from(">i", ram, 0x970c4)[0]:
        print(f"FAIL: native depth shift {shift} or far bound {far_depth} differs from Ymir")
        return 1
    if (pose["placement"] != placement or pose["origin"] != origin
            or pose["angles"] != angles or pose["heading"] != angles[1]):
        print(f"FAIL: native pose {pose} differs from Ymir {placement}, {origin}, {angles}")
        return 1
    print("PASS: native placement and camera match the Ymir input capture")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
