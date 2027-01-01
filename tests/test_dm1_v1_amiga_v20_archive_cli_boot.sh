#!/usr/bin/env bash
set -euo pipefail
. "$(dirname "$0")/lib/portable_sha256.sh"

app=${1:?usage: test_dm1_v1_amiga_v20_archive_cli_boot.sh <firestaff-binary>}
archive=${FIRESTAFF_DM1_AMIGA_V20_ARCHIVE:-"$HOME/.firestaff/data/dm1/Dungeon-Master_Amiga_EN_Version-20.zip"}
expected_md5=6a2f135b53c2220f0251fa103e2a6e7e
selected_media="$archive::Dungeon Master v2.0 (1988)(FTL).zip::Dungeon Master v2.0 (1988)(FTL).adf"
selected_save="$archive::Dungeon Master v2.0 (1988)(FTL)[save disk].zip::Dungeon Master v2.0 (1988)(FTL)[save disk].adf::DMGAMEG.DAT"

# This preservation package is ZIP -> ZIP -> ADF, all of which Firestaff
# reads through its native bounded-memory readers.  Keep the real-media
# regression independent of the diagnostic-only external archive opt-in: a
# developer shell must not accidentally hide a runtime dependency here.
unset FIRESTAFF_ENABLE_EXTERNAL_ARCHIVE_TOOLS

if [[ ! -x "$app" || ! -f "$archive" ]]; then
    printf '%s\n' 'SKIP: authentic DM1 Amiga 2.0 preservation archive is not staged'
    exit 77
fi

# Native virtual-media ingestion is read-only.  Retain the supplied outer
# archive hash across both normal boot and save-resume routes.
archive_hash_before=$(firestaff_sha256_file "$archive")

probe() {
    local output
    output=$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" "$@" 2>&1) || {
        printf '%s\n' "$output" >&2
        return 1
    }
    grep -Fq 'FIRESTAFF BOOT PROBE READY: gameId=dm1' <<<"$output" &&
    grep -Fq "assetMd5=$expected_md5" <<<"$output" &&
    grep -Fq "dataDir=$archive" <<<"$output" &&
    grep -Fq 'phase=dm1-runtime' <<<"$output" &&
    grep -Fq 'levelLoaded=1' <<<"$output"
}

probe --game dm1 --platform amiga --data-dir "$archive" \
    --boot-probe --boot-probe-frames 2 --duration 0
probe --game dm1 --platform amiga --data-dir "$archive" \
    --script enter,enter,enter --boot-probe --boot-probe-frames 2 --duration 0
bash "$(dirname "${BASH_SOURCE[0]}")/lib/test_dm1_source_mouse_direct_cli_route.sh" \
    "$app" amiga "$archive" "$expected_md5" 'Amiga v2.0 English'

# The ordinary v2.0 save disk is ZIP -> ADF inside the same preservation
# package. Exercise its real F0435 session through direct CLI, without
# extracting or rewriting any member. These tuple values are read from the
# authenticated DMGAMEG.DAT body, not a generated fixture. The M12 menu path
# below separately verifies that the selected nested ADF remains the launch
# owner; boot-probe deliberately cannot be combined with --menu.
probe_save_resume() {
    probe "$@" --save "$selected_save" --boot-probe \
        --boot-probe-expect-runtime --boot-probe-expect-level-loaded 1 \
        --boot-probe-expect-map 0 --boot-probe-expect-party 4,15,2 \
        --boot-probe-expect-champions 4 \
        --boot-probe-expect-runtime-tick-min 292 \
        --boot-probe-expect-runtime-tick-max 292 --duration 0
}
probe_save_resume --game dm1 --platform amiga --data-dir "$archive"

# Apply one source-backed input per fresh resume. All expected tuples below
# are observed from the authenticated save and its traversable neighboring
# squares, never inferred from a synthetic dungeon or generated save state.
probe_saved_input() {
    local input=$1
    local map=$2
    local party=$3
    local tick=${4:-293}
    probe --game dm1 --platform amiga --data-dir "$archive" \
        --save "$selected_save" --boot-probe --boot-probe-frames 0 \
        --boot-probe-expect-runtime \
        --boot-probe-expect-level-loaded 1 --boot-probe-expect-map "$map" \
        --boot-probe-expect-party "$party" --boot-probe-expect-champions 4 \
        --boot-probe-expect-runtime-tick-min "$tick" \
        --boot-probe-expect-runtime-tick-max "$tick" \
        --script "$input" --duration 0
}
probe_saved_input up 0 4,16,2
probe_saved_input down 0 4,14,2
probe_saved_input left 0 4,15,1
probe_saved_input right 0 4,15,3
# A wall leaves the input wait open (COMMAND.C F0366), so no tick passes.
probe_saved_input strafe-left 0 4,15,2 292
probe_saved_input action 0 4,15,2

# Returning from presentation must retain the authenticated Amiga card,
# rather than selecting the first (unavailable FM Towns) platform. Give each
# scripted input its own M12 frames: the native edition and asset scan can
# take longer than a single host frame, and input bursts can cross menu phases.
menu_output="$(FIRESTAFF_FAIL_IF_NO_LAUNCH=1 FIRESTAFF_EXIT_AFTER_LAUNCH=1 \
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" --menu --game dm1 \
    --platform amiga --data-dir "$archive" \
    --script 'wait20,enter,wait20,enter,wait20,back,wait20,enter,wait20,enter' \
    --duration 10000 2>&1)" || {
    printf '%s\n' "$menu_output" >&2
    exit 1
}
if grep -Fq 'DM1 READY:' <<<"$menu_output"; then
    printf '%s\n' "$menu_output" >&2
    printf '%s\n' 'FAIL: DM1 Amiga startup diagnostics were emitted without --debug' >&2
    exit 1
fi
echo 'PASS: authentic DM1 Amiga menu launch keeps diagnostics quiet without --debug'

# The ordinary New Game route above proves the selected virtual disk owns the
# launch. Also drive M12's Quick Resume row with the authenticated save-disk
# member and require the exact F0435 pose that the direct CLI path restored.
# This closes the menu-to-save handoff without manufacturing or extracting a
# save file.
resume_probe_root=${FIRESTAFF_TEST_SCRATCH:-"$PWD/.codex-scratch"}
mkdir -p "$resume_probe_root"
resume_probe="$resume_probe_root/dm1-amiga-save-menu-runtime-$$.json"
menu_probe="$resume_probe_root/dm1-amiga-new-game-menu-runtime-$$.json"
title_quit_scratch="$resume_probe_root/dm1-amiga-title-quit-$$"
title_quit_probe="$title_quit_scratch/runtime.json"
title_quit_trace="$title_quit_scratch/startup.log"
cleanup_resume_probe() {
    rm -f "$resume_probe" "$menu_probe"
    rm -rf "$title_quit_scratch"
}
trap cleanup_resume_probe EXIT HUP INT TERM
FIRESTAFF_FAIL_IF_NO_LAUNCH=1 FIRESTAFF_EXIT_AFTER_LAUNCH=1 \
    FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$resume_probe" \
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
    --menu --game dm1 --platform amiga --data-dir "$archive" \
    --save "$selected_save" --script enter,enter,enter --duration 3000 \
    >/dev/null 2>&1
python3 - "$resume_probe" <<'PY'
import json
import sys

with open(sys.argv[1], encoding="utf-8") as probe_file:
    probe = json.load(probe_file)
startup = probe["startup"]
party = probe["party"]
if (probe["launchedEver"] != 1 or probe["active"] != 1 or
        probe["sourceId"] != "dm1" or startup["receiptReady"] != 1 or
        startup["active"] != 1 or startup["startupActive"] != 0 or
        startup["phase"] != "dm1-runtime" or startup["levelLoaded"] != 1 or
        (party["mapIndex"], party["mapX"], party["mapY"],
         party["direction"], party["championCount"]) != (0, 4, 15, 2, 4) or
        probe["gameTick"] != 292):
    raise SystemExit(f"FAIL: authentic DM1 Amiga M12 Quick Resume failed: {probe}")
print("PASS: authentic DM1 Amiga M12 Quick Resume restored the saved runtime pose")
PY

# Closing after the first authenticated C001 zoom frame must unwind the
# selected-launch transaction as a clean quit. It must not be mistaken for a
# rejected title and fall through into the mouse-only F0441 entrance.
mkdir -p "$title_quit_scratch/home"
HOME="$title_quit_scratch/home" XDG_CONFIG_HOME="$title_quit_scratch/home" \
FIRESTAFF_CONFIG_PATH="$title_quit_scratch/config.toml" \
FIRESTAFF_AUTOTEST=1 FIRESTAFF_AUTOTEST_DM1_TITLE_QUIT_AFTER_FRAME=1 \
FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$title_quit_probe" \
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" --debug \
    --width 1920 --height 1080 --menu --game dm1 --platform amiga \
    --data-dir "$archive" \
    --script 'wait20,click:700:262,wait20,click:410:679,wait20,click:450:405,wait20' \
    --duration 10000 >"$title_quit_trace" 2>&1 || {
        cat "$title_quit_trace" >&2
        exit 1
    }
if ! grep -Fq \
        'AUTOTEST: DM1 Amiga title quit injected after first rendered frame' \
        "$title_quit_trace" ||
   grep -qi 'launch failed' "$title_quit_trace" ||
   grep -Fq 'phase=entrance-f0441' "$title_quit_trace" ||
   grep -Fq 'phase=entrance-door' "$title_quit_trace"; then
    cat "$title_quit_trace" >&2
    printf '%s\n' 'FAIL: Amiga title quit did not stop the startup handoff cleanly' >&2
    exit 1
fi
python3 - "$title_quit_probe" <<'PY'
import json
import sys

with open(sys.argv[1], encoding="utf-8") as probe_file:
    probe = json.load(probe_file)
if probe.get("launchedEver") != 1 or probe.get("active") != 0:
    raise SystemExit(f"FAIL: Amiga title quit did not exit cleanly: {probe}")
print("PASS: authentic DM1 Amiga M12 quit exits after the first title frame")
PY

# A close during the preceding Amiga SWSH prelude must also exit cleanly and
# stop before TITLE or F0441 Entrance begins.
swsh_quit_home="$title_quit_scratch/swsh-home"
swsh_quit_probe="$title_quit_scratch/swsh-runtime.json"
swsh_quit_trace="$title_quit_scratch/swsh-startup.log"
mkdir -p "$swsh_quit_home"
HOME="$swsh_quit_home" XDG_CONFIG_HOME="$swsh_quit_home" \
FIRESTAFF_CONFIG_PATH="$title_quit_scratch/swsh-config.toml" \
FIRESTAFF_AUTOTEST=1 FIRESTAFF_AUTOTEST_DM1_SWSH_QUIT_AFTER_FRAME=1 \
FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$swsh_quit_probe" \
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
    --debug --width 1920 --height 1080 --menu --game dm1 --platform amiga \
    --data-dir "$archive" \
    --script 'wait20,click:700:262,wait20,click:410:679,wait20,click:450:405,wait20' \
    --duration 10000 >"$swsh_quit_trace" 2>&1 || {
        cat "$swsh_quit_trace" >&2
        exit 1
    }
if ! grep -Fq \
        'AUTOTEST: DM1 SWSH quit injected after first rendered frame' \
        "$swsh_quit_trace" ||
   ! grep -Fq \
        'startup-source-quit game=dm1 phase=swsh-intro action=exit' \
        "$swsh_quit_trace" ||
   grep -qi 'launch failed' "$swsh_quit_trace" ||
   grep -Fq 'phase=title-f0437' "$swsh_quit_trace" ||
   grep -Fq 'phase=entrance-f0441' "$swsh_quit_trace" ||
   grep -Fq 'phase=entrance-door' "$swsh_quit_trace"; then
    cat "$swsh_quit_trace" >&2
    printf '%s\n' 'FAIL: Amiga SWSH quit did not stop the startup handoff cleanly' >&2
    exit 1
fi
python3 - "$swsh_quit_probe" <<'PY'
import json
import sys

with open(sys.argv[1], encoding="utf-8") as probe_file:
    probe = json.load(probe_file)
if probe.get("active") != 0:
    raise SystemExit(f"FAIL: Amiga SWSH quit left the game active: {probe}")
print("PASS: authentic DM1 Amiga SWSH quit exits before TITLE")
PY

# Keep M12 active through the native IMG2 handoff. Require the authenticated
# Amiga SWSH profile, the complete C001 title, and the source-owned Hall frame;
# a generic launch-ready line alone must not mask a skipped startup phase.
menu_startup_output=$(FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
    FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$menu_probe" \
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
    --debug --width 1920 --height 1080 --menu --game dm1 --platform amiga \
    --data-dir "$archive" \
    --script 'wait20,click:700:262,wait20,click:410:679,wait20,click:450:405,wait20' \
    --duration 8000 2>&1) || {
    printf '%s\n' "$menu_startup_output" >&2
    exit 1
}
if ! grep -Fq 'phase=amiga-swsh profile=a0ffbcc7ae8cecac03128ddb32887ef4 frames=10 source-vblanks=30' <<<"$menu_startup_output" ||
   ! grep -Fq 'platform=amiga-v20 phase=title-f0437 frames=18 palette-fades=5 source=a0ffbcc7ae8cecac03128ddb32887ef4 graphics=6a2f135b53c2220f0251fa103e2a6e7e' <<<"$menu_startup_output" ||
   ! grep -Fq 'platform=amiga-v20 phase=entrance-f0441 steps=31 graphics=6a2f135b53c2220f0251fa103e2a6e7e input=mouse-only palette=rgb4' <<<"$menu_startup_output" ||
   ! grep -Fq "DM1 READY: gameId=dm1 dataDir=$selected_media handoff=amiga-img2" <<<"$menu_startup_output"; then
    printf '%s\n' "$menu_startup_output" >&2
    printf '%s\n' 'FAIL: authentic DM1 Amiga startup did not complete authenticated A20 SWSH, F0437 title, and mouse-only F0441 entrance before the ADF handoff' >&2
    exit 1
fi
python3 -c 'import re, sys
output = sys.stdin.read()
frames = [tuple(map(int, match)) for match in re.findall(
    r"startup-source-vsync game=dm1 platform=amiga phase=title-zoom-vsync "
    r"step=(\d+)/18 source-deadline-ms=(\d+) present-start-ms=(\d+) "
    r"present-return-ms=(\d+) present-ms=(\d+)", output)]
if [step for step, *_ in frames] != list(range(1, 19)):
    raise SystemExit(f"FAIL: Amiga F0437 debug trace omitted/reordered zoom presents: {frames}")
deadlines = [deadline for _, deadline, *_ in frames]
if (any(right - left != 20 for left, right in zip(deadlines, deadlines[1:])) or
        any(returned < started or duration != returned - started
            for _, _, started, returned, duration in frames) or
        any(started < deadline for _, deadline, started, _, _ in frames)):
    raise SystemExit(f"FAIL: Amiga F0437 source/display timing trace is inconsistent: {frames}")
print("PASS: authentic DM1 Amiga F0437 logs all 18 50 Hz zoom deadlines and presents")' <<<"$menu_startup_output"
python3 -c 'import re, sys
output = sys.stdin.read()
line = next((line for line in output.splitlines()
             if "phase=title-f0437" in line), "")
values = {key: int(value) for key, value in re.findall(
    r"(palette-fades|zoom-elapsed-ms|hold-elapsed-ms|final-fade-elapsed-ms|total-elapsed-ms)=(\d+)",
    line)}
required = {"palette-fades": 5, "zoom-elapsed-ms": 340, "hold-elapsed-ms": 500,
            "final-fade-elapsed-ms": 150, "total-elapsed-ms": 1600}
if (set(values) != set(required) or values["palette-fades"] != 5 or
        any(values[key] < minimum for key, minimum in required.items()
            if key != "palette-fades")):
    raise SystemExit(f"FAIL: Amiga F0437 fade count or cadence mismatch: {line}")
print("PASS: authentic DM1 Amiga F0437 elapsed timing: " +
      ", ".join(f"{key}={value}ms" if key.endswith("-ms") else
                 f"{key}={value}" for key, value in values.items()))' <<<"$menu_startup_output"
python3 -c 'import re, sys
output = sys.stdin.read()
frames = [tuple(map(int, match)) for match in re.findall(
    r"platform=amiga phase=entrance-door frame=(\d+)/31 interval-ms=(\d+) wait-ms=(\d+)",
    output)]
if [frame for frame, _, _ in frames] != list(range(1, 32)):
    raise SystemExit(f"FAIL: Amiga F0441 did not present all ordered door frames: {frames}")
intervals = [interval for _, interval, _ in frames[1:]]
if any(interval < 35 or interval > 250 for interval in intervals):
    raise SystemExit(f"FAIL: Amiga F0441 two-VBlank cadence is outside tolerance: {intervals}")
print("PASS: authentic DM1 Amiga F0441 door cadence: " +
      ", ".join(f"{interval}ms" for interval in intervals))' <<<"$menu_startup_output"
python3 - "$menu_probe" <<'PY'
import json
import sys

with open(sys.argv[1], encoding="utf-8") as probe_file:
    probe = json.load(probe_file)
startup = probe["startup"]
party = probe["party"]
if (probe["launchedEver"] != 1 or probe["active"] != 1 or
        probe["sourceId"] != "dm1" or startup["receiptReady"] != 1 or
        startup["phase"] != "dm1-runtime" or startup["active"] != 1 or
        startup["startupActive"] != 0 or startup["levelLoaded"] != 1 or
        startup["dm1StartupHandoffExecuted"] != 1 or
        startup["dm1StartupHoCFirstFrameReady"] != 1 or
        (party["mapIndex"], party["mapX"], party["mapY"],
         party["direction"], party["championCount"]) != (0, 1, 3, 2, 0)):
    raise SystemExit(f"FAIL: authentic DM1 Amiga M12 failed to reach first runtime frame: {probe}")
print("PASS: authentic DM1 Amiga M12 reached the first runtime frame")
PY

# Amiga is the first card on the platform picker's second row.  The nested
# ZIP -> ADF route must remain launchable with pointer input alone.
FIRESTAFF_FAIL_IF_NO_LAUNCH=1 FIRESTAFF_EXIT_AFTER_LAUNCH=1 \
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
    --width 1920 --height 1080 --menu --game dm1 --platform amiga \
    --data-dir "$archive" \
    --script 'wait20,click:700:262,wait20,click:410:679,wait20,click:450:405,wait20' \
    --duration 3000 >/dev/null 2>&1

gameplay_output=$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
    --game dm1 --platform amiga --data-dir "$archive" \
    --save "$resume_probe_root/no-save.DAT" --boot-probe \
    --boot-probe-frames 0 --script up --duration 0 2>&1) || {
    printf '%s\n' "$gameplay_output" >&2
    exit 1
}
if ! grep -Fq 'phase=dm1-runtime' <<<"$gameplay_output" ||
   ! grep -Fq 'levelLoaded=1' <<<"$gameplay_output" ||
   ! grep -Fq 'map=0 party=1,4,2' <<<"$gameplay_output"; then
    printf '%s\n' "$gameplay_output" >&2
    printf '%s\n' 'FAIL: authentic DM1 Amiga 2.0 up input did not reach native movement' >&2
    exit 1
fi

[[ "$archive_hash_before" == "$(firestaff_sha256_file "$archive")" ]]

printf '%s\n' 'PASS: authentic DM1 Amiga 2.0 ZIP -> ZIP -> ADF reaches CLI, menu, and native movement runtime'
