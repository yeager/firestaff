#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 5 ]]; then
    printf 'usage: %s <firestaff-binary> <platform> <original-archive> <graphics-md5-list> <edition-label>\n' "$0" >&2
    exit 2
fi

app=$1
platform=$2
archive=$3
expected_md5s=$4
edition=$5
scratch=${FIRESTAFF_TEST_SCRATCH:-"$PWD/.codex-scratch"}
probe_json="$scratch/dm1-source-mouse-direct-runtime-$$.json"
log_file="${probe_json%.json}.log"
mkdir -p "$scratch"
trap 'rm -f "$probe_json" "$log_file"' EXIT HUP INT TERM

# ReDMCSB STARTUP1.C:F0437/F0441 (143-170) runs Atari ST title then entrance;
# STARTUP2.C:F0437 (1392) and F0441 (1444-48) do the same for Amiga. ENTRANCE.C
# F0441 (850-882) waits for fresh input. COMMAND.C G0445 maps the source
# left-button entrance zone to C200 (Atari 339-352; Amiga 53-72). Back after
# runtime confirms Return to Menu.
FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
FIRESTAFF_AUTOTEST_ENTRANCE_INPUT=mouse:enter \
FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$probe_json" \
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" --debug \
    --game dm1 --platform "$platform" --data-dir "$archive" \
    --script 'wait-game-runtime,back,wait20,enter' --duration 10000 \
    >"$log_file" 2>&1 || {
        cat "$log_file" >&2
        exit 1
    }

if ! grep -Eq 'startup-input-source mouse .*command=1' "$log_file" ||
   ! grep -Fq 'firestaff: direct game ended; exiting instead of opening the start menu' "$log_file" ||
   grep -Fq 'return-menu rescan-complete' "$log_file"; then
    cat "$log_file" >&2
    printf 'FAIL: authentic DM1 %s %s direct route did not accept C200 and exit cleanly\n' "$platform" "$edition" >&2
    exit 1
fi

python3 - "$probe_json" "$expected_md5s" "$platform" "$edition" <<'PY'
import json
import sys

with open(sys.argv[1], encoding="utf-8") as probe_file:
    probe = json.load(probe_file)
startup = probe["startup"]
expected_md5s = set(sys.argv[2].split())
platform = sys.argv[3]
edition = sys.argv[4]
if (probe.get("launchedEver") != 1 or probe.get("active") != 1 or
        probe.get("sourceId") != "dm1" or
        probe.get("bootAssetMd5") not in expected_md5s or
        startup.get("phase") != "dm1-runtime" or
        startup.get("levelLoaded") != 1 or
        startup.get("dm1StartupHandoffExecuted") != 1):
    raise SystemExit(
        f"FAIL: authentic DM1 {platform} {edition} direct CLI did not reach runtime and exit cleanly: {probe}")
print(f"PASS: authentic DM1 {platform} {edition} direct CLI accepts source mouse C200, reaches dungeon runtime, and exits after Back")
PY
