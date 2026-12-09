#!/usr/bin/env sh
set -eu
. "$(dirname "$0")/lib/portable_sha256.sh"

app=${1:?usage: test_dm2_v1_mac_open_game_real_media.sh <firestaff>}
archive=${FIRESTAFF_DM2_MAC_ARCHIVE:-"$HOME/.firestaff/data/dm2/Dungeon-Master-II-Skullkeep_Mac_EN.zip"}
dos_save=${FIRESTAFF_DM2_DOS_SAVE:-"$HOME/.firestaff/data/dm2/dos_extract/data/sksave1.dat"}
test_scratch=${FIRESTAFF_TEST_SCRATCH:-"$PWD/.codex-scratch"}

if [ ! -x "$app" ] || [ ! -f "$archive" ]; then
    echo 'SKIP: authentic DM2 Macintosh retail archive is required'
    exit 77
fi

unset FIRESTAFF_ENABLE_EXTERNAL_ARCHIVE_TOOLS
mkdir -p "$test_scratch"
install_root=$(mktemp -d "$test_scratch/dm2-mac-open-game.XXXXXX")
cleanup() {
    if [ -d "$install_root" ]; then
        rm -rf "$install_root"
    fi
}
trap cleanup EXIT HUP INT TERM
mkdir -p "$install_root/data/dm2" "$install_root/data/saves/dm2"
archive_name=${archive##*/}
ln -s "$archive" "$install_root/data/dm2/$archive_name"

# The Mac media is authentic, while the install's original-save location is
# intentionally empty. Do not copy or synthesize a save for this rejection
# path. A unique config also keeps launcher state isolated from the user.
config_path="$install_root/config.toml"
archive_hash_before=$(firestaff_sha256_file "$archive")
run_open_game_probe() {
    expected=$1
    case_name=$2
    probe_path="$install_root/runtime-$case_name.json"
    output=$(FIRESTAFF_DATA="$install_root/data" \
        FIRESTAFF_CONFIG_PATH="$config_path" \
        FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$probe_path" \
        SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
        --game dm2 --platform mac \
        --data-dir "$install_root/data/dm2/$archive_name" \
        --width 320 --height 200 \
        --script 'wait:1200,key:enter,wait:30,click:115:65,wait:30,click:112:130,wait-game-runtime,key:command+o' \
        --duration 30000 2>&1) || {
        printf '%s\n' "$output" >&2
        exit 1
    }
    python3 - "$probe_path" "$expected" "$case_name" <<'PY'
import json
import sys

with open(sys.argv[1], encoding="utf-8") as probe_file:
    probe = json.load(probe_file)

startup = probe.get("startup", {})
party = probe.get("party", {})
expected = sys.argv[2]
case_name = sys.argv[3]
if (
    probe.get("sourceId") != "dm2"
    or probe.get("dm2Startup", {}).get("platform") != 4
    or startup.get("phase") != "dm2-runtime"
    or startup.get("levelLoaded") != 1
    or probe.get("lastAction") != "DM2 MAC"
    or probe.get("lastOutcome") != expected
    or party.get("mapIndex") != 0
    or party.get("mapX") != 1
    or party.get("mapY") != 8
    or party.get("championCount") != 1
):
    raise SystemExit(
        f"FAIL: Macintosh Command-O did not safely reject the {case_name} "
        "save corpus while keeping its runtime "
        f"unmodified: {probe}")
print(f"PASS: authentic DM2 Macintosh Command-O safely rejects the {case_name} save corpus")
PY
    rm -f "$probe_path"
}

run_open_game_probe 'NO COMPLETE ORIGINAL SAVE' empty

if [ -f "$dos_save" ]; then
    # This is the real retail DOS SKSave stream. Present it only in this
    # disposable Mac install to detect cross-platform save-roster leakage.
    dos_save_hash_before=$(firestaff_sha256_file "$dos_save")
    ln -s "$dos_save" "$install_root/data/saves/dm2/sksave1.dat"
    run_open_game_probe 'NO COMPLETE ORIGINAL SAVE' authentic-dos
    dos_save_hash_after=$(firestaff_sha256_file "$dos_save")
    if [ "$dos_save_hash_before" != "$dos_save_hash_after" ]; then
        echo 'FAIL: authentic DOS SKSave changed during Macintosh Open Game test' >&2
        exit 1
    fi
else
    echo 'SKIP: authentic DM2 DOS SKSave is not staged for cross-platform Mac rejection'
fi

archive_hash_after=$(firestaff_sha256_file "$archive")
if [ "$archive_hash_before" != "$archive_hash_after" ]; then
    echo 'FAIL: Macintosh retail archive changed during File/Open Game test' >&2
    exit 1
fi
