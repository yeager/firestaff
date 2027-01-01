#!/bin/sh
set -eu

firestaff_cli="${1:?Firestaff executable is required}"

# This is an opt-in real-media check. The generic per-game data directory
# may contain FM Towns, DOS, or unrelated Amiga archives, none of which is
# sufficient evidence for the native Amiga multi-language startup route.
# Do not infer a source package merely because ~/.firestaff/data/csb exists;
# the caller must name the curated original archive explicitly.
data_dir="${FIRESTAFF_CSB_AMIGA_DATA_DIR:-${FIRESTAFF_CSB_AMIGA31_DATA_DIR:-$HOME/.firestaff/data/csb/Dungeon-Master-Chaos-Strikes-Back---Expansion-Set-1_Amiga_EN.zip}}"

if [ ! -x "$firestaff_cli" ]; then
    echo "SKIP: Firestaff executable is unavailable"
    exit 77
fi
if [ ! -e "$data_dir" ]; then
    echo "SKIP: local CSB Amiga data is unavailable: $data_dir"
    exit 77
fi

# Route the authentic source through a temporary path containing spaces.
# This keeps the direct CLI and M12 menu checks sensitive to path splitting in
# both shell launchers and the native media readers.
source_data_dir=$data_dir
test_scratch=${FIRESTAFF_TEST_SCRATCH:-"$PWD/.codex-scratch"}
mkdir -p "$test_scratch"
spaced_media_root=$(mktemp -d "$test_scratch/csb original media.XXXXXX")
case "$source_data_dir" in
    *.zip) data_dir="$spaced_media_root/CSB original media.zip" ;;
    *.7z) data_dir="$spaced_media_root/CSB original media.7z" ;;
    *.sit) data_dir="$spaced_media_root/CSB original media.sit" ;;
    *) data_dir="$spaced_media_root/CSB original media" ;;
esac
ln -s "$source_data_dir" "$data_dir"
cleanup_spaced_media_path() {
    if [ -n "$spaced_media_root" ] && [ -d "$spaced_media_root" ]; then
        find "$spaced_media_root" -depth -delete
    fi
}
trap cleanup_spaced_media_path EXIT HUP INT TERM

# A31M/A33M availability requires the source-owned APPA -> ANIM -> APPB ->
# KAOS program chain as well as the title and dungeon data. Rebuild an isolated
# negative package from real loose original files with KAOS removed; it may not
# remain a selectable edition or produce a direct-launch receipt. This does
# not alter or replace the supplied original media.
if [ -d "$data_dir" ]; then
    python3 - "$data_dir" "$firestaff_cli" "$test_scratch" <<'PY'
import shutil
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

source = Path(sys.argv[1])
app = sys.argv[2]
scratch = sys.argv[3]
with tempfile.TemporaryDirectory(prefix="csb-amiga-missing-kaos-",
                                 dir=scratch) as temp_dir:
    incomplete = Path(temp_dir) / "amiga33-original"
    shutil.copytree(source, incomplete,
                    ignore=shutil.ignore_patterns("KAOS.FTL"))
    scan = subprocess.run(
        [app, "--scan-data", "--game", "csb", "--data-dir",
         str(incomplete), "--debug"],
        text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
        check=False)
    if scan.returncode != 0:
        raise SystemExit(f"FAIL: CSB missing-KAOS scan exited {scan.returncode}:\n"
                         f"{scan.stdout}")
    if re.search(r"Amiga 3\.1/3\.3 Multilanguage +FOUND", scan.stdout):
        raise SystemExit("FAIL: M12 still lists A31M/A33M without original KAOS.FTL")
    launch = subprocess.run(
        [app, "--game", "csb", "--platform", "amiga", "--data-dir",
         str(incomplete), "--boot-probe", "--duration", "0"],
        text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
        check=False)
    if (launch.returncode == 0 or "CSB READY:" in launch.stdout or
            "FIRESTAFF BOOT PROBE READY:" in launch.stdout):
        raise SystemExit("FAIL: direct CSB CLI accepted Amiga media without "
                         f"original KAOS.FTL:\n{launch.stdout}")

    menu = subprocess.run(
        [app, "--menu", "--game", "csb", "--platform", "amiga",
         "--data-dir", str(incomplete), "--script", "enter,enter,enter",
         "--duration", "1000"],
        text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
        check=False,
        env={**os.environ,
             "SDL_VIDEODRIVER": "dummy",
             "FIRESTAFF_FAIL_IF_NO_LAUNCH": "1",
             "FIRESTAFF_EXIT_AFTER_LAUNCH": "1"})
    if (menu.returncode == 0 or
            "CSB READY:" in menu.stdout or
            "FIRESTAFF BOOT PROBE READY:" in menu.stdout or
            "launch smoke failed: no launch reached before exit"
            not in menu.stdout):
        raise SystemExit("FAIL: M12 accepted incomplete A31M/A33M media "
                         f"without original KAOS.FTL:\n{menu.stdout}")
    print("PASS: M12 and direct CSB launch reject original A31M/A33M "
          "media missing KAOS.FTL")
PY
fi

# The scanner remains the only authority on the selected original package;
# this test supplies neither fixture bytes nor a substitute PC34 asset.
# A31M/A33M takes APPA.C -> ANIM.C's TITL.DAT phase before APPB selects the
# source KAOS.FTL C03_GAME; A31E instead uses APPB/BJELoad_R's direct
# C03_GAME -> F0441 handoff. ReDMCSB COMPILE.H:199-213, 246-272; APPA.C:51-81.
probe_output="$(SDL_VIDEODRIVER=dummy "$firestaff_cli" \
    --game csb --data-dir "$data_dir" --platform amiga --boot-probe --debug 2>&1)" || {
    printf '%s\n' "$probe_output" >&2
    exit 1
}

case "$probe_output" in
    *"phase=csb-amiga-a31-titl"*"startupActive=1"*"startupAnimation=titl-dat"*"levelLoaded=0"*) ;;
    *"phase=csb-title-1"*"startupActive=1"*"startupAnimation=csb-title"*"levelLoaded=1"*) ;;
    *"phase=csb-entrance-0"*"startupActive=1"*"startupAnimation=csb-entrance"*"levelLoaded=1"*) ;;
    *)
        echo "FAIL: native Amiga CSB CLI boot did not reach its source startup phase" >&2
        printf '%s\n' "$probe_output" >&2
        exit 1
        ;;
esac

if ! printf '%s\n' "$probe_output" | grep -Eq \
    'startup-source-complete game=csb phase=amiga-swsh-ftl profile=ff3872baaed8ee4e83ee3c0684b2eeec frames=[1-9][0-9]* source-vblanks=30 audio='; then
    echo "FAIL: native Amiga CSB CLI boot did not play its authenticated SWSH intro" >&2
    printf '%s\n' "$probe_output" >&2
    exit 1
fi

echo "PASS: native CSB Amiga CLI boot reaches its source startup phase"

# The direct CLI path must also be able to leave the authentic Amiga title
# owner and run the selected campaign.  The two inputs are intentionally
# source-visible input events, rather than a host shortcut: A31M reaches its
# TITL.DAT selector before KAOS/ANIM/APPB and consumes the source English-box
# click at (100,100); A31E reaches C03_GAME through APPB/BJELoad_R, where that
# point is inert.  Both original routes then accept the bounded
# continue/move sequence and must cross into the verified runtime without a
# generated save or a PC34 title substitution.
for mode in v1 v21; do
case "$mode" in v1) expected_mode=0;; v21) expected_mode=2;; esac
runtime_output="$(SDL_VIDEODRIVER=dummy "$firestaff_cli" \
    --presentation-mode "$mode" \
    --width 320 --height 200 --game csb --data-dir "$data_dir" --platform amiga --boot-probe \
    --boot-probe-frames 800 --script 'wait700,click:100:100,wait:60,key:enter,up' \
    --boot-probe-expect-runtime --boot-probe-expect-startup-active 0 \
    --boot-probe-expect-level-loaded 1 \
    --boot-probe-expect-runtime-tick-min 1 2>&1)" || {
    printf '%s\n' "$runtime_output" >&2
    exit 1
}

case "$runtime_output" in
    *"phase=inactive"*"startupActive=0"*"levelLoaded=1"*"party=9,1,2"*"runtimeTick="*) ;;
    *)
        echo "FAIL: native Amiga CSB CLI route did not consume its first UP movement" >&2
        printf '%s\n' "$runtime_output" >&2
        exit 1
        ;;
esac

# A31's native F0128 route has no PC-title receipt, but it must still publish
# the digest of the source-decoded 224x136 dungeon aperture.  A zero digest
# would make a successful title/input handoff indistinguishable from a black
# or unrendered Amiga viewport.
if ! printf '%s\n' "$runtime_output" | grep -Eq 'csbViewportHash=[1-9][0-9]*'; then
    echo "FAIL: native Amiga CSB runtime did not publish its source viewport receipt" >&2
    printf '%s\n' "$runtime_output" >&2
    exit 1
fi

if ! printf '%s\n' "$runtime_output" | grep -Fq "presentationMode=$expected_mode "; then
    printf '%s\n' "$runtime_output" >&2; exit 1
fi
done
echo "PASS: native CSB Amiga Original/Modern title input reaches verified runtime movement"

# Run each initial runtime action through a fresh, scanner-owned A31 launch.
# This deliberately does not reuse a mutable process or fabricate a save: the
# original Amiga archive must supply the title owner, campaign state and first
# live party position on every probe. The matrix mirrors the Atari and FM
# Towns real-media checks, while keeping each expected result source-visible.
probe_runtime_input() {
    input="$1"
    expected_party="$2"
    input_output="$(SDL_VIDEODRIVER=dummy "$firestaff_cli" \
        --width 320 --height 200 --game csb --data-dir "$data_dir" --platform amiga --boot-probe \
        --boot-probe-frames 800 --script "click:100:100,wait:60,key:enter,$input" \
        --boot-probe-expect-runtime --boot-probe-expect-startup-active 0 \
        --boot-probe-expect-level-loaded 1 \
        --boot-probe-expect-runtime-tick-min 1 2>&1)" || {
        printf '%s\n' "$input_output" >&2
        exit 1
    }

    case "$input_output" in
        *"phase=inactive"*"startupActive=0"*"levelLoaded=1"*"party=$expected_party"*"runtimeTick="*) ;;
        *)
            echo "FAIL: native Amiga CSB CLI route did not consume $input" >&2
            printf '%s\n' "$input_output" >&2
            exit 1
            ;;
    esac
}

probe_runtime_input down 9,0,2
probe_runtime_input left 9,0,1
probe_runtime_input right 9,0,3
probe_runtime_input strafe-left 9,0,2
probe_runtime_input strafe-right 9,0,2
probe_runtime_input action 9,0,2

echo "PASS: native CSB Amiga CLI title input reaches the complete runtime input matrix"

# The normal M12 Start menu must retain the scanner-selected Amiga package as
# well.  This is intentionally separate from --boot-probe: that flag enters
# the direct-launch path and cannot prove Enter on the visible game row keeps
# the A31 program/title owner. Its receipt must report the admitted native
# A31M title or A31E C03 boundary, then advance that exact handoff to runtime.
# ReDMCSB COMPILE.H:199-213, 246-269.
test_scratch=${FIRESTAFF_TEST_SCRATCH:-"$PWD/.codex-scratch"}
mkdir -p "$test_scratch"
menu_probe_json="$test_scratch/csb-menu-runtime-$$.json"
auto_home=""
cleanup_menu_temps() {
    rm -f "$menu_probe_json"
    if [ -n "$auto_home" ] && [ -d "$auto_home" ]; then
        find "$auto_home" -depth -delete
    fi
    cleanup_spaced_media_path
}
trap cleanup_menu_temps EXIT HUP INT TERM
menu_output="$(FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
    FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$menu_probe_json" \
    SDL_VIDEODRIVER=dummy "$firestaff_cli" \
    --width 320 --height 200 \
    --menu --game csb --data-dir "$data_dir" --platform amiga \
    --script 'enter,enter,enter,wait:1000,click:100:100,wait:60,key:enter,up' \
    --duration 30000 2>&1)" || {
    printf '%s\n' "$menu_output" >&2
    exit 1
}

case "$menu_output" in
    *"CSB READY: gameId=csb"*"dataDir=$data_dir"*"variant=csb-amiga-a31m"*"route=startup"*"handoff=a31m-titl-dat"*"handoffHash="*) ;;
    *"CSB READY: gameId=csb"*"dataDir=$data_dir"*"variant=csb-amiga-a31e"*"route=startup"*"handoff=a31e-appb-bjeload-c03"*"handoffHash="*) ;;
    *)
        echo "FAIL: CSB Amiga start-menu Enter did not retain native media" >&2
        printf '%s\n' "$menu_output" >&2
        exit 1
        ;;
esac

python3 - "$menu_probe_json" <<'PY'
import json
import sys

with open(sys.argv[1], encoding="utf-8") as probe_file:
    probe = json.load(probe_file)
startup = probe["startup"]
if (probe["launchedEver"] != 1 or probe["active"] != 1 or
        startup["receiptReady"] != 1 or startup["active"] != 1 or
        startup["startupActive"] != 0 or startup["levelLoaded"] != 1 or
        startup["phase"] != "inactive" or
        probe.get("csbViewportHash", 0) == 0):
    raise SystemExit(f"FAIL: authentic CSB Amiga menu did not reach runtime: {probe}")
print("PASS: authentic CSB Amiga start menu reached its source-owned runtime frame")
PY

# Verify the ordinary AUTO platform route against the authentic FTL Amiga
# archive when it is present. Passing the single original archive keeps this
# assertion independent of other retail variants a test library may contain.
auto_data_root=$(dirname "$(dirname "$source_data_dir")")
auto_archive="$auto_data_root/csb/Chaos Strikes Back (FTL).zip"
if [ -f "$auto_archive" ]; then
    auto_home=$(mktemp -d "$test_scratch/csb-amiga-auto-home.XXXXXX")
    auto_probe_json="$auto_home/runtime.json"
    auto_output="$(HOME="$auto_home" XDG_CONFIG_HOME="$auto_home" \
        APPDATA="$auto_home" FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
        FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$auto_probe_json" \
        SDL_VIDEODRIVER=dummy "$firestaff_cli" \
        --width 320 --height 200 --menu --game csb \
        --data-dir "$auto_archive" \
        --script 'enter,enter,enter,wait:1000,click:100:100,wait:60,key:enter,up' \
        --duration 30000 2>&1)" || {
        printf '%s\n' "$auto_output" >&2
        exit 1
    }
    case "$auto_output" in
        *"CSB READY: gameId=csb"*"dataDir=$auto_archive"*"variant=csb-amiga-a31e"*"handoff=a31e-appb-bjeload-c03"*) ;;
        *)
            echo "FAIL: CSB AUTO did not select the installed authentic A31E package" >&2
            printf '%s\n' "$auto_output" >&2
            exit 1
            ;;
    esac
    python3 - "$auto_probe_json" <<'PY'
import json
import sys

with open(sys.argv[1], encoding="utf-8") as probe_file:
    probe = json.load(probe_file)
startup = probe["startup"]
party = probe["party"]
if (probe["launchedEver"] != 1 or probe["active"] != 1 or
        probe["sourceId"] != "csb" or startup["receiptReady"] != 1 or
        startup["active"] != 1 or startup["startupActive"] != 0 or
        startup["levelLoaded"] != 1 or startup["phase"] != "inactive" or
        (party["mapIndex"], party["mapX"], party["mapY"],
         party["direction"], party["championCount"]) != (0, 9, 0, 2, 0)):
    raise SystemExit(f"FAIL: authentic CSB AUTO Amiga menu did not reach runtime: {probe}")
print("PASS: clean-config CSB AUTO menu discovered A31E and reached its runtime")
PY
else
    echo "SKIP: CSB AUTO Amiga route requires the authentic FTL archive at $auto_archive"
fi
