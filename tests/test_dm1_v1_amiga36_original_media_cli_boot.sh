#!/usr/bin/env bash
set -euo pipefail

unset FIRESTAFF_ENABLE_EXTERNAL_ARCHIVE_TOOLS

app=${1:?usage: test_dm1_v1_amiga36_original_media_cli_boot.sh <firestaff-binary>}
archive=${FIRESTAFF_DM1_AMIGA36_ARCHIVE:-"$HOME/.firestaff/data/dm1/Dungeon-Master_Amiga_36.zip"}
expected_md5=7f9458e4a3972d06e649a6fa85a7f34b
capture_root=${FIRESTAFF_DM1_STARTUP_CAPTURE_DIR:-}
test_scratch=${FIRESTAFF_TEST_SCRATCH:-"$PWD/.codex-scratch"}
scan_root=$test_scratch/dm1-amiga36-scan-$$
menu_runtime_probe=$test_scratch/dm1-amiga36-menu-runtime-$$.json
direct_runtime_probe=$test_scratch/dm1-amiga36-direct-runtime-$$.json
direct_runtime_log=${direct_runtime_probe%.json}.log

cleanup() {
    rm -f "$menu_runtime_probe" "${menu_runtime_probe%.json}.log"
    rm -f "$direct_runtime_probe" "$direct_runtime_log"
    rm -f "$scan_root/dm1/Dungeon-Master_Amiga_36.zip"
    rmdir "$scan_root/dm1" "$scan_root" 2>/dev/null || true
}
trap cleanup EXIT HUP INT TERM

if [[ ! -x "$app" || ! -f "$archive" ]]; then
    printf '%s\n' 'SKIP: authentic DM1 Amiga 3.6 original-media ZIP is not staged'
    exit 77
fi

probe() {
    local output route=$1
    shift
    output=$(FIRESTAFF_DM1_STARTUP_CAPTURE_DIR="${capture_root:+$capture_root/$route}" SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" "$@" 2>&1) || {
        printf '%s\n' "$output" >&2
        return 1
    }
    grep -Fq 'FIRESTAFF BOOT PROBE READY: gameId=dm1' <<<"$output" &&
    grep -Fq "assetMd5=$expected_md5" <<<"$output" &&
    grep -Fq 'phase=dm1-runtime ' <<<"$output" &&
    grep -Fq 'map=0 party=1,3,2 champions=0' <<<"$output" &&
    grep -Fq 'dm1StartupHandoffExecuted=1' <<<"$output" &&
    grep -Fq 'platform=amiga-v36 phase=entrance-door frame=64/64 step-pixels=2 vblanks=2' <<<"$output" &&
    grep -Fq 'platform=amiga-v36 frames=15 driver=d86f045085481448f6ae3db8d3d640d2' <<<"$output" &&
    grep -Fq "startup-f0441-authenticated-handoff game=dm1 platform=amiga-v36 graphics=$expected_md5 input=keyboard+mouse palette=rgb4 visual-parity=unverified" <<<"$output" &&
    grep -Fq 'f0306FirstOperandFirst=0' <<<"$output"
}

probe cli-archive --debug --game dm1 --platform amiga --data-dir "$archive" \
    --boot-probe --boot-probe-frames 2 --duration 0

probe_language() {
    local output language=$1 dungeon=$2 resolved=$3
    output=$(FIRESTAFF_ASSET_TRACE=1 SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" --debug \
        --game dm1 --platform amiga --lang "$language" --data-dir "$archive" \
        --boot-probe --boot-probe-frames 2 --duration 0 2>&1) || {
        printf '%s\n' "$output" >&2
        return 1
    }
    grep -Fq "dungeonPath=$archive::Dungeon Master Amiga 3.6.adf::$dungeon" <<<"$output" &&
    grep -Fq "asset-language-remap game=dm1 platform=amiga-v36 requested=4 resolved=$resolved language=$language" <<<"$output" &&
    grep -Fq "startup-f0441-authenticated-handoff game=dm1 platform=amiga-v36 graphics=$expected_md5" <<<"$output" &&
    grep -Fq 'FIRESTAFF BOOT PROBE READY: gameId=dm1' <<<"$output" &&
    grep -Fq 'f0306FirstOperandFirst=0' <<<"$output" &&
    grep -Fq 'phase=dm1-runtime ' <<<"$output"
}

probe_language fr DUNGEONF.DAT 728
probe_language de DUNGEONG.DAT 738

mkdir -p "$scan_root/dm1"
ln -s "$archive" "$scan_root/dm1/Dungeon-Master_Amiga_36.zip"
probe cli-directory --debug --game dm1 --platform amiga --data-dir "$scan_root" \
    --boot-probe --boot-probe-frames 2 --duration 0

mkdir -p "$(dirname "$menu_runtime_probe")"
menu_output=${menu_runtime_probe%.json}.log
FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
FIRESTAFF_AUTOTEST_ENTRANCE_INPUT=key:return \
FIRESTAFF_DM1_STARTUP_CAPTURE_DIR="${capture_root:+$capture_root/menu}" \
FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$menu_runtime_probe" \
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" --debug \
    --menu --game dm1 --platform amiga --data-dir "$scan_root" \
    --script enter,enter,enter --duration 10000 >"$menu_output" 2>&1
grep -Fq "startup-f0441-authenticated-handoff game=dm1 platform=amiga-v36 graphics=$expected_md5 input=keyboard+mouse palette=rgb4 visual-parity=unverified" "$menu_output"
grep -Fq 'startup-input-source keyboard command=' "$menu_output"
grep -Fq 'platform=amiga-v36 phase=entrance-door frame=64/64 step-pixels=2 vblanks=2' "$menu_output"
grep -Fq 'platform=amiga-v36 frames=15 driver=d86f045085481448f6ae3db8d3d640d2' "$menu_output"
python3 - "$menu_runtime_probe" "$expected_md5" <<'PY'
import json
import sys

with open(sys.argv[1], encoding="utf-8") as probe_file:
    probe = json.load(probe_file)
startup = probe["startup"]
if (probe["launchedEver"] != 1 or probe["active"] != 1 or
        probe["sourceId"] != "dm1" or
        probe["bootAssetMd5"] != sys.argv[2] or
        startup["receiptReady"] != 1 or startup["phase"] != "dm1-runtime" or
        startup["active"] != 1 or startup["startupActive"] != 0 or
        startup["levelLoaded"] != 1 or
        startup["dm1StartupHandoffExecuted"] != 1 or
        (probe["party"]["mapIndex"], probe["party"]["mapX"],
         probe["party"]["mapY"], probe["party"]["direction"],
         probe["party"]["championCount"]) != (0, 1, 3, 2, 0)):
    raise SystemExit(f"FAIL: authentic DM1 Amiga 3.6 M12 launch failed: {probe}")
print("PASS: authentic DM1 Amiga 3.6 M12 reaches its direct runtime frame")
PY

# Exercise the complete direct CLI route with real SDL key events at the
# source-owned Amiga entrance, then leave the dungeon through Back. Direct
# starts must terminate instead of opening the launcher or rescanning media.
FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
FIRESTAFF_AUTOTEST_ENTRANCE_INPUT=key:return \
FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$direct_runtime_probe" \
FIRESTAFF_DM1_STARTUP_CAPTURE_DIR="${capture_root:+$capture_root/direct-cli}" \
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" --debug \
    --game dm1 --platform amiga --data-dir "$scan_root" \
    --script 'wait-game-runtime,back,wait20,enter' --duration 10000 \
    >"$direct_runtime_log" 2>&1 || {
        cat "$direct_runtime_log" >&2
        exit 1
    }
grep -Fq "startup-f0441-authenticated-handoff game=dm1 platform=amiga-v36 graphics=$expected_md5 input=keyboard+mouse palette=rgb4 visual-parity=unverified" "$direct_runtime_log"
grep -Fq 'startup-input-source keyboard command=' "$direct_runtime_log"
grep -Fq 'firestaff: direct game ended; exiting instead of opening the start menu' "$direct_runtime_log"
if grep -Fq 'return-menu rescan-complete' "$direct_runtime_log"; then
    cat "$direct_runtime_log" >&2
    printf '%s\n' 'FAIL: direct DM1 Amiga CLI route reopened the launcher after Back' >&2
    exit 1
fi
python3 - "$direct_runtime_probe" "$expected_md5" <<'PY'
import json
import sys

with open(sys.argv[1], encoding="utf-8") as probe_file:
    probe = json.load(probe_file)
startup = probe["startup"]
if (probe.get("launchedEver") != 1 or probe.get("active") != 1 or
        probe.get("sourceId") != "dm1" or
        probe.get("bootAssetMd5") != sys.argv[2] or
        startup.get("phase") != "dm1-runtime" or
        startup.get("levelLoaded") != 1 or
        startup.get("dm1StartupHandoffExecuted") != 1):
    raise SystemExit(f"FAIL: direct Amiga CLI did not reach runtime and exit cleanly: {probe}")
print("PASS: authentic DM1 Amiga 3.6 direct CLI accepts Return, reaches dungeon runtime, and exits after Back")
PY

printf '%s\n' \
    'PASS: authentic DM1 Amiga 3.6 English/French/German CLI and start-menu authenticated entrance handoff routes' \
    'PASS: M12 consumed a fresh Return after launch-input drain and reached the expected first A36 runtime pose' \
    'PASS: native A36 C696 zones, 64 two-pixel door steps and fifteen native driver palette steps run in CLI and M12' \
    'NOTE: original emulator frame alignment, native audible output and full viewport parity remain unverified'
