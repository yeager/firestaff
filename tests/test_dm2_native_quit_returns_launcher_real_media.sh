#!/usr/bin/env bash
set -euo pipefail
. "$(dirname "$0")/lib/portable_sha256.sh"

app=${1:?usage: test_dm2_native_quit_returns_launcher_real_media.sh <firestaff> <data-root> <platform>}
data_root=${2:?usage: test_dm2_native_quit_returns_launcher_real_media.sh <firestaff> <data-root> <platform>}
platform=${3:-amiga}
case "$platform" in
    amiga)
        launch_platform=Amiga
        edition=amiga-en
        archive=${FIRESTAFF_DM2_AMIGA_ARCHIVE:-"$data_root/dm2/Dungeon-Master-II-Skullkeep_Amiga_EN.zip"}
        ;;
    fmtowns)
        launch_platform='FM Towns'
        edition=fmtowns-ja
        # The authenticated HME-242 TITLE's final frame holds for about
        # 1,920 Timer-A ticks after the 420th image. Let that source-owned
        # display duration elapse before the scripted menu Quit.
        duration_ms=150000
        archive=${FIRESTAFF_DM2_FMTOWNS_ARCHIVE:-"$data_root/dm2/Dungeon-Master-II-Skullkeep_FM-Towns_JA.zip"}
        ;;
    *) echo "FAIL: unsupported DM2 Quit platform $platform" >&2; exit 2 ;;
esac
if [[ "$platform" == "amiga" ]]; then
    duration_ms=90000
fi

if [[ ! -x "$app" || ! -f "$archive" ]]; then
    printf 'SKIP: authentic DM2 %s archive is required\n' "$platform"
    exit 77
fi

scratch_root=${FIRESTAFF_TEST_SCRATCH:-"$PWD/.codex-scratch"}
mkdir -p "$scratch_root"
scratch=$(mktemp -d "$scratch_root/dm2-native-quit.XXXXXX")
cleanup() {
    if [[ ${FIRESTAFF_KEEP_TEST_SCRATCH:-0} == 1 ]]; then
        echo "TEST SCRATCH PRESERVED: $scratch"
    else
        rm -rf "$scratch"
    fi
}
trap cleanup EXIT HUP INT TERM

archive_hash=$(firestaff_sha256_file "$archive")
probe="$scratch/runtime.json"
log="$scratch/firestaff.log"

# The original Amiga/FMTowns menu's Quit action enters AUTOEXEC's end stream.
# Inject a window close only after the launcher starts its return scan. This
# makes the test fail quickly if the host loop drops ENDA's final tick result.
FIRESTAFF_CONFIG_PATH="$scratch/config.toml" \
FIRESTAFF_AUTOTEST=1 \
FIRESTAFF_AUTOTEST_QUIT_DURING_RESCAN=1 \
FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$probe" \
HOME="$scratch" XDG_CONFIG_HOME="$scratch" APPDATA="$scratch" \
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
    "$app" --width 320 --height 200 --menu \
        --game dm2 --platform "$platform" --data-dir "$data_root" --debug \
        --script 'key:enter,key:enter,key:enter,wait-dm2-menu,click:dm2-quit' \
        --duration "$duration_ms" >"$log" 2>&1 || {
            cat "$log" >&2
            exit 1
        }

for required in \
    "launch phase=game-handoff mode=menu game=dm2 platform=$launch_platform edition=$edition" \
    'autotest dm2-menu-ready source-rect=' \
    'autotest dm2-quit source-rect=' \
    'autotest injected window-close during return-menu rescan' \
    'return-menu rescan-cancelled by window close'; do
    if ! grep -Fq "$required" "$log"; then
        printf 'FAIL: authentic DM2 %s Quit route omitted %s\n' "$platform" "$required" >&2
        tail -120 "$log" >&2
        exit 1
    fi
done

python3 - "$probe" "$platform" <<'PY'
import json
import sys

with open(sys.argv[1], encoding="utf-8") as source:
    probe = json.load(source)
if (probe.get("launchedEver") != 1 or probe.get("active") != 0 or
        probe.get("script") != {"waitFramesRemaining": 0, "pending": 0}):
    raise SystemExit(f"FAIL: DM2 {sys.argv[2]} Quit did not return to the launcher: {probe}")
print(f"PASS: authentic DM2 {sys.argv[2]} native Quit returned after the original end stream")
PY

if [[ $(firestaff_sha256_file "$archive") != "$archive_hash" ]]; then
    printf 'FAIL: original DM2 %s archive changed during Quit test\n' "$platform" >&2
    exit 1
fi
