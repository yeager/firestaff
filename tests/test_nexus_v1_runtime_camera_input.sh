#!/usr/bin/env bash
# Verify the debug source scene receives mouse and keyboard camera input.
set -eu
cli="${1:?Firestaff executable required}"
build="${2:?Build directory required}"
cue="${FIRESTAFF_NEXUS_CUE:?Japanese retail CUE required}"
: "${FIRESTAFF_NEXUS_TITLE_CAPTURE_DIR:?Title capture required}"
: "${FIRESTAFF_NEXUS_GAMEPLAY_CAPTURE_DIR:?Gameplay capture required}"
home="$(mktemp -d "$build/nexus-camera-input.XXXXXX")"
trap 'rm -rf "$home"' EXIT
HOME="$home" SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
    "$cli" --debug --game nexus --data-dir "$cue" --boot-probe \
    --boot-probe-frames 1200 --width 320 --height 224 \
    --script 'wait:900,key:enter,wait:30,key:enter,wait:30,click:112:158,wait:30,key:end,wait:30,key:up,wait:30' \
    >"$home/output.log" 2>&1 || { tail -40 "$home/output.log" >&2; exit 1; }
python3 - "$home/output.log" <<'PY'
import re
import sys

lines = open(sys.argv[1], encoding="utf-8").read().splitlines()
poses = [dict(re.findall(r"(\w+)=([^ ]+)", line))
         for line in lines if line.startswith("firestaff: nexus-pose ")]
# Each accepted action emits a native pose receipt.
if len(poses) < 4:
    raise SystemExit("Missing Nexus pose receipts")
initial, mouse, turn, forward = poses[-4:]
for action in ("input=pointer-click point=112,158 result=1",
               "input=turn-right result=1", "input=forward result=1"):
    if not any(action in line for line in lines):
        raise SystemExit("Missing accepted action: " + action)
if initial["heading"] == mouse["heading"]:
    raise SystemExit("Mouse turn did not change heading")
if mouse["heading"] == turn["heading"]:
    raise SystemExit("Keyboard turn did not change heading")
if forward["travel"] != "4" or (forward["cell"], forward["offset"]) == (turn["cell"], turn["offset"]):
    raise SystemExit("Forward movement did not commit")
print("PASS: retail Nexus mouse turn, keyboard turn and forward input")
PY
