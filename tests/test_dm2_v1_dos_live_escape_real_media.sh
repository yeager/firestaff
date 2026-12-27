#!/bin/sh
set -eu

app=${1:?usage: test_dm2_v1_dos_live_escape_real_media.sh <firestaff>}
archive=${FIRESTAFF_DM2_DOS_ARCHIVE:-"$HOME/.firestaff/data/dm2/Dungeon-Master-II-Skullkeep_DOS_EN.zip"}
if [ ! -x "$app" ] || [ ! -f "$archive" ]; then
    echo 'SKIP: authentic DM2 DOS archive is not staged'
    exit 77
fi

scratch=${FIRESTAFF_TEST_SCRATCH:-"$PWD/.codex-scratch"}
mkdir -p "$scratch"
probe=$(mktemp "$scratch/dm2-live-escape.XXXXXX")
trap 'rm -f "$probe"' EXIT HUP INT TERM

# These keys enter through SDL_PushEvent and the ordinary live event pump.
# The boot-probe key route is distinct and cannot prove that Escape leaves
# the running dungeon active after the original DOS intro and New Game.
# The source DOS portrait rectangle at (1,1) opens CHARSHEET. Its first
# Escape closes that panel, then movement proves the close before the second
# Escape exercises the dungeon path.
FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$probe" \
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
    --width 320 --height 200 --menu --game dm2 --platform pc \
    --data-dir "$archive" \
    --script 'key:enter,key:enter,key:enter,wait:1800,key:enter,key:enter,wait20,click:1:1,wait20,key:escape,wait20,key:up,wait20,key:escape' \
    --duration 50000 >/dev/null 2>&1

python3 - "$probe" <<'PY'
import json
import sys

with open(sys.argv[1], encoding="utf-8") as stream:
    probe = json.load(stream)
party = probe["party"]
if (probe["launchedEver"], probe["active"], probe["sourceId"]) != (1, 1, "dm2"):
    raise SystemExit("FAIL: physical Escape left the live DM2 DOS session")
if (party["mapIndex"], party["mapX"], party["mapY"],
        party["direction"], party["championCount"]) != (0, 1, 7, 0, 1):
    raise SystemExit(f"FAIL: forward step after Escape did not reach (1,7,N): {party}")
print("PASS: live SDL Escape closes DOS CHARSHEET, stays in New Game, and forward movement works")
PY
