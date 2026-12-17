#!/usr/bin/env bash
# Exercise the SDL event route with the Japanese retail title and its source
# layout. The configuration action must be reached through a mouse press.
set -eu
cli="${1:?Firestaff executable required}"
build="${2:?Build directory required}"
data="${FIRESTAFF_NEXUS_DATA_DIR:-$HOME/.firestaff/data/nexus}"
cue="${FIRESTAFF_NEXUS_CUE:-$data/Dungeon Master Nexus (Japan).cue}"
if [ ! -x "$cli" ] || [ ! -f "$cue" ]; then
    echo "SKIP: Japanese retail Nexus CUE is unavailable"
    exit 77
fi
home="$(mktemp -d "$build/nexus-title-mouse.XXXXXX")"
trap 'rm -rf "$home"' EXIT
HOME="$home" SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
    "$cli" --game nexus --data-dir "$cue" --debug --no-music \
    --width 320 --height 224 --duration 22000 \
    --script 'wait900,key:return,wait30,click:140:182,wait20' \
    > "$home/output.log" 2>&1 || { cat "$home/output.log"; exit 1; }
if ! grep -Fq 'nexus startup-pointer window=140,182 source=140,182 result=1 menu=1 selection=2 configuration=1' "$home/output.log"; then
    tail -40 "$home/output.log" >&2
    exit 1
fi
echo "PASS: retail Nexus title configuration accepts an SDL mouse click"
