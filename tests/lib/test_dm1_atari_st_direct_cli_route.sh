#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 4 ]]; then
    printf 'usage: %s <firestaff-binary> <original-archive> <graphics-md5-list> <edition-label>\n' "$0" >&2
    exit 2
fi

app=$1
archive=$2
expected_md5s=$3
edition=$4
scratch=${FIRESTAFF_TEST_SCRATCH:-"$PWD/.codex-scratch"}
probe_json="$scratch/dm1-atari-direct-runtime-$$.json"
log_file="${probe_json%.json}.log"
mkdir -p "$scratch"
trap 'rm -f "$probe_json" "$log_file"' EXIT HUP INT TERM

# ReDMCSB STARTUP1.C:F0437/F0441 (143-170) runs the title then entrance on
# Atari ST. ENTRANCE.C:F0441 waits for fresh input; COMMAND.C:G0445 (339-352)
# maps the left-button entrance zone to C200. Once runtime is reached, Back
# confirms Return to Menu.
FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
FIRESTAFF_AUTOTEST_ENTRANCE_INPUT=mouse:enter \
FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$probe_json" \
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" --debug \
    --game dm1 --platform atari-st --data-dir "$archive" \
    --script 'wait-game-runtime,back,wait20,enter' --duration 10000 \
    >"$log_file" 2>&1 || {
        cat "$log_file" >&2
        exit 1
    }

if ! grep -Eq 'startup-input-source mouse .*command=1' "$log_file" ||
   ! grep -Fq 'firestaff: direct game ended; exiting instead of opening the start menu' "$log_file" ||
   grep -Fq 'return-menu rescan-complete' "$log_file"; then
    cat "$log_file" >&2
    printf 'FAIL: authentic DM1 Atari ST %s direct route did not accept C200 and exit cleanly\n' "$edition" >&2
    exit 1
fi

python3 - "$probe_json" "$expected_md5s" "$edition" <<'PY'
import json
import sys

with open(sys.argv[1], encoding="utf-8") as probe_file:
    probe = json.load(probe_file)
startup = probe["startup"]
expected_md5s = set(sys.argv[2].split())
edition = sys.argv[3]
if (probe.get("launchedEver") != 1 or probe.get("active") != 1 or
        probe.get("sourceId") != "dm1" or
        probe.get("bootAssetMd5") not in expected_md5s or
        startup.get("phase") != "dm1-runtime" or
        startup.get("levelLoaded") != 1 or
        startup.get("dm1StartupHandoffExecuted") != 1):
    raise SystemExit(
        f"FAIL: authentic DM1 Atari ST {edition} direct CLI did not reach runtime and exit cleanly: {probe}")
print(f"PASS: authentic DM1 Atari ST {edition} direct CLI accepts source mouse C200, reaches dungeon runtime, and exits after Back")
PY
