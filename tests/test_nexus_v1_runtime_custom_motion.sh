#!/usr/bin/env bash
# Verify a custom Nexus movement key repeats while physically held.
set -eu
cli="${1:?Firestaff executable required}"
build="${2:?Writable build directory required}"
cue="${FIRESTAFF_NEXUS_CUE:?Japanese retail CUE required}"
: "${FIRESTAFF_NEXUS_TITLE_CAPTURE_DIR:?Title capture required}"
: "${FIRESTAFF_NEXUS_GAMEPLAY_CAPTURE_DIR:?Gameplay capture required}"
for command in Xvfb xdotool python3; do
    command -v "$command" >/dev/null || { echo "SKIP: $command unavailable"; exit 77; }
done
home="$(mktemp -d "$build/nexus-custom-motion.XXXXXX")"
xpid=
gpid=
cleanup() {
    if [ -n "$gpid" ]; then kill "$gpid" 2>/dev/null || true; wait "$gpid" 2>/dev/null || true; fi
    if [ -n "$xpid" ]; then kill "$xpid" 2>/dev/null || true; wait "$xpid" 2>/dev/null || true; fi
    rm -rf "$home"
}
trap cleanup EXIT
mkdir -p "$home/.firestaff"
# SDL_SCANCODE_Y is 28. Remove the secondary binding as well.
printf 'move_forward = 28, 0\n' >"$home/.firestaff/keybinds.ini"
Xvfb -displayfd 3 -screen 0 640x480x24 -nolisten tcp 3>"$home/display" >"$home/xvfb.log" 2>&1 &
xpid=$!
for i in $(seq 1 100); do [ ! -s "$home/display" ] || break; sleep .1; done
[ -s "$home/display" ] || { cat "$home/xvfb.log" >&2; exit 1; }
export DISPLAY=":$(cat "$home/display")" HOME="$home" SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy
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
xdotool keydown y
sleep 2
xdotool keyup y
sleep .5
before="$(grep -c 'input=forward result=1' "$home/game.log" || true)"
sleep 1
after="$(grep -c 'input=forward result=1' "$home/game.log" || true)"
if [ "$before" -lt 3 ] || [ "$before" -ne "$after" ]; then
    grep -E 'nexus-pose|input=forward' "$home/game.log" | tail -25 >&2 || true
    echo "Unexpected held/released action counts: $before/$after" >&2
    exit 1
fi
echo "PASS: Nexus custom movement binding repeats while held and stops on release"
