#!/bin/bash
set -eu
test "$#" -eq 4 || { echo "usage: $0 MEDNAFEN SYSCARD CUE NEW_PRIVATE_OUTPUT" >&2; exit 2; }
exe=$(realpath "$1")
bios=$(realpath "$2")
cue=$(realpath "$3")
out=$4
umask 077
mkdir "$out"
out=$(cd "$out" && pwd)
mkdir -p "$out/home" "$out/tmp"
export HOME=$out/home TMPDIR=$out/tmp XDG_CACHE_HOME=$out/cache
export XDG_CONFIG_HOME=$out/config XDG_DATA_HOME=$out/data SDL_AUDIODRIVER=dummy
unset MEDNAFEN_HOME
export FIRESTAFF_THERON_MOTION_RECEIPT=$out/motion.trace
Xvfb -displayfd 3 -screen 0 1280x800x24 -nolisten tcp 3>"$out/display" >"$out/xvfb.log" 2>&1 &
xp=$!; mp=
cleanup() {
 if [ -n "$mp" ]; then kill -TERM "$mp" 2>/dev/null || true; wait "$mp" 2>/dev/null || true; fi
 kill "$xp" 2>/dev/null || true
}
trap cleanup EXIT
for n in $(seq 1 50); do test -s "$out/display" && break; sleep .1; done
export DISPLAY=:$(cat "$out/display")
nice -n 19 "$exe" -autosave 0 -force_module pce_fast -sound 0 -video.driver softfb \
 -pce.input.multitap 0 -pce_fast.arcadecard 0 -pce_fast.cdbios "$bios" \
 -pce_fast.input.port1 gamepad -pce_fast.input.port1.gamepad.run 'keyboard 0x0 40' \
 -pce_fast.input.port1.gamepad.up 'keyboard 0x0 82' -pce_fast.input.port1.gamepad.down 'keyboard 0x0 81' \
 -pce_fast.input.port1.gamepad.left 'keyboard 0x0 80' -pce_fast.input.port1.gamepad.right 'keyboard 0x0 79' \
 -pce_fast.input.port1.gamepad.ii 'keyboard 0x0 27' -pce_fast.input.port1.gamepad.i 'keyboard 0x0 29' \
 "$cue" >"$out/mednafen.log" 2>&1 &
mp=$!
win=
for n in $(seq 1 100); do
 win=$(xdotool search --onlyvisible --pid "$mp" 2>/dev/null | tail -1 || true)
 test -z "$win" || break
 kill -0 "$mp"; sleep .2
done
test -n "$win"; xdotool windowfocus --sync "$win"
hold() { xdotool keydown "$1"; sleep "$2"; xdotool keyup "$1"; }
chord() { xdotool keydown x; sleep .2; xdotool keydown "$1"; sleep .5; xdotool keyup "$1"; sleep .2; xdotool keyup x; sleep 1; }
sleep 5; hold Return 4; sleep 3; hold z 4; sleep 2; hold z 4; sleep 2
for n in $(seq 1 16); do hold z 1; sleep 1; done
sleep 1
chord Right; chord Up; chord Left; chord Down
sleep 2
echo "Private output: $out"
test -s "$out/motion.trace" || { echo "No trace recorded" >&2; exit 1; }
