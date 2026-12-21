#!/usr/bin/env bash
# Exercise physical keyboard input while the Nexus hand pointer opens.
set -eu
cli="${1:?Firestaff executable required}"
build="${2:?Writable build directory required}"
cue="${FIRESTAFF_NEXUS_CUE:?Japanese retail CUE required}"
: "${FIRESTAFF_NEXUS_TITLE_CAPTURE_DIR:?Title capture required}"
: "${FIRESTAFF_NEXUS_GAMEPLAY_CAPTURE_DIR:?Gameplay capture required}"
for command in Xvfb xdotool xdpyinfo python3; do
    command -v "$command" >/dev/null || { echo "SKIP: $command unavailable"; exit 77; }
done
home="$(mktemp -d "$build/nexus-pitch-pointer.XXXXXX")"
xpid=
gpid=
cleanup() {
    [ -z "$gpid" ] || kill "$gpid" 2>/dev/null || true
    [ -z "$xpid" ] || kill "$xpid" 2>/dev/null || true
    rm -rf "$home"
}
trap cleanup EXIT
Xvfb -displayfd 3 -screen 0 640x480x24 -nolisten tcp 3>"$home/display" >"$home/xvfb.log" 2>&1 &
xpid=$!
for i in $(seq 1 100); do [ ! -s "$home/display" ] || break; sleep .1; done
[ -s "$home/display" ] || { cat "$home/xvfb.log" >&2; exit 1; }
export DISPLAY=":$(cat "$home/display")" HOME="$home"
export SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy
"$cli" --debug --no-music --game nexus --data-dir "$cue" --width 320 --height 224 \
    --duration 90000 --script 'wait900,key:return,wait30,key:return' >"$home/game.log" 2>&1 &
gpid=$!
for i in $(seq 1 600); do
    grep -q 'firestaff: nexus-pose' "$home/game.log" && break
    kill -0 "$gpid" 2>/dev/null || { tail -30 "$home/game.log" >&2; exit 1; }
    sleep .1
done
grep -q 'firestaff: nexus-pose' "$home/game.log" || { tail -30 "$home/game.log" >&2; exit 1; }
window="$(xdotool search --onlyvisible --name '.*' | tail -1)"
xdotool windowfocus --sync "$window"
xdotool keydown shift keydown Up
sleep .5
xdotool key z
sleep .3
xdotool keyup Up keyup shift
sleep 2
xdotool key z
sleep .5
xdotool key z
sleep .3
xdotool key f
sleep .5
xdotool key f
sleep .5
xdotool key z
sleep .5
python3 - "$home/game.log" <<'PY'
import re
import sys
lines = open(sys.argv[1], encoding="utf-8").read().splitlines()
pitches = []
for i, line in enumerate(lines):
    if "input=nexus-pointer-toggle result=1" not in line:
        continue
    for following in lines[i + 1:]:
        if following.startswith("firestaff: nexus-pose "):
            pitches.append(int(re.search(r"pitch=(\d+)", following)[1]))
            break
if len(pitches) < 2 or pitches[0] == 0 or pitches[1] != 0:
    raise SystemExit(f"Unexpected pointer-toggle pitches: {pitches}")
starts = [line for line in lines if "input=freeze-toggle result=1" in line]
if len(starts) != 2:
    raise SystemExit(f"Expected two accepted Nexus Start actions, got {len(starts)}")
print("PASS: Nexus camera returns to neutral while the hand pointer is active")
print("PASS: Nexus Start pauses and resumes with the hand pointer active")
PY
