#!/usr/bin/env sh
set -eu
. "$(dirname "$0")/lib/portable_sha256.sh"

app=${1:?usage: test_dm2_v1_mac_extracted_native_cli_boot.sh <firestaff>}
data_dir=${FIRESTAFF_DM2_MAC_EXTRACTED_DIR:-"$HOME/.firestaff/data/dm2/mac-en/Dungeon Master II/DMFiles"}
data_root=${FIRESTAFF_DATA:-"$HOME/.firestaff/data"}
scratch=${FIRESTAFF_TEST_SCRATCH:-"$PWD/.codex-scratch"}

if [ ! -x "$app" ]; then
    echo 'SKIP: Firestaff executable is unavailable'
    exit 77
fi
for name in Graphics.dat Dungeon.dat Title.MooV; do
    if [ ! -f "$data_dir/$name" ]; then
        echo "SKIP: authentic extracted DM2 Macintosh media is unavailable ($name)"
        exit 77
    fi
done

mkdir -p "$scratch"
probe="$scratch/dm2-mac-extracted-$$.json"
output="$scratch/dm2-mac-extracted-$$.log"
menu_probe="$scratch/dm2-mac-extracted-menu-$$.json"
menu_output="$scratch/dm2-mac-extracted-menu-$$.log"
no_game_data_root="$scratch/dm2-mac-no-game-data-$$"
no_game_home="$scratch/dm2-mac-no-game-home-$$"
no_game_probe="$scratch/dm2-mac-no-game-$$.json"
no_game_output="$scratch/dm2-mac-no-game-$$.log"
source_hashes="$scratch/dm2-mac-source-hashes-$$.txt"
repacked_zip="$scratch/Dungeon-Master-II-Skullkeep_Mac_EN-Original-Files-$$.zip"
zip_data_root="$scratch/dm2-mac-zip-data-$$"
zip_probe="$scratch/dm2-mac-zip-$$.json"
zip_output="$scratch/dm2-mac-zip-$$.log"
cleanup() {
    rm -f "$probe" "$output" "$menu_probe" "$menu_output" \
        "$no_game_probe" "$no_game_output" "$source_hashes" \
        "$repacked_zip" "$zip_probe" "$zip_output"
    if [ -d "$zip_data_root" ]; then
        rm -rf "$zip_data_root"
    fi
    if [ -d "$no_game_data_root" ]; then
        rm -rf "$no_game_data_root"
    fi
    if [ -d "$no_game_home" ]; then
        rm -rf "$no_game_home"
    fi
}
trap cleanup EXIT
trap 'exit 129' HUP
trap 'exit 130' INT
trap 'exit 143' TERM

python3 - "$data_dir" "$repacked_zip" <<'PY'
from pathlib import Path
import struct
import subprocess
import sys
import zipfile

source = Path(sys.argv[1])
required = ("Graphics.dat", "Dungeon.dat", "Title.MooV")
if any(not (source / name).is_file() for name in required):
    raise SystemExit("SKIP: required authentic extracted Macintosh files are missing")

def resource_fork(path):
    sidecar = path.with_name("._" + path.name)
    if sidecar.is_file():
        return sidecar.read_bytes()
    if sys.platform != "darwin":
        return None
    result = subprocess.run(
        ["xattr", "-px", "com.apple.ResourceFork", str(path)],
        check=False, capture_output=True, text=True,
    )
    if result.returncode != 0 or not result.stdout.strip():
        return None
    try:
        fork = bytes.fromhex(result.stdout)
    except ValueError as error:
        raise SystemExit(f"invalid resource-fork hex for {path.name}: {error}")
    header_size = 26 + 12
    header = struct.pack(">II16sHIII", 0x00051607, 0x00020000,
                         bytes(16), 1, 2, header_size, len(fork))
    return header + fork

with zipfile.ZipFile(sys.argv[2], "w", compression=zipfile.ZIP_DEFLATED) as archive:
    for path in sorted(source.iterdir()):
        if path.is_file():
            archive.write(path, "HFS/DMFiles/" + path.name)
            if not path.name.startswith("._"):
                fork = resource_fork(path)
                if fork:
                    archive.writestr("HFS/DMFiles/._" + path.name, fork)
PY

for media_path in "$data_dir"/*; do
    [ -f "$media_path" ] || continue
    media_name=${media_path##*/}
    printf '%s %s\n' "$media_name" \
        "$(firestaff_sha256_file "$media_path")" >>"$source_hashes"
done
graphics_before=$(firestaff_sha256_file "$data_dir/Graphics.dat")
dungeon_before=$(firestaff_sha256_file "$data_dir/Dungeon.dat")
movie_before=$(firestaff_sha256_file "$data_dir/Title.MooV")

if ! FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$probe" \
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
    --game dm2 --platform mac --data-dir "$data_dir" \
    --width 320 --height 200 \
    --script 'wait:1200,key:enter,wait:30,click:115:65,wait:30,click:112:130,wait:30,key:right,wait:30,key:s,wait:30,key:up' \
    --duration 45000 >"$output" 2>&1; then
    cat "$output" >&2
    exit 1
fi

python3 - "$probe" <<'PY'
import json
import sys

with open(sys.argv[1], encoding="utf-8") as probe_file:
    probe = json.load(probe_file)

startup = probe.get("startup", {})
movie = probe.get("dm2Startup", {})
party = probe.get("party", {})
frame = probe.get("dm2RuntimeFrame", {})
output = probe.get("outputSize", {})
script = probe.get("script", {})
if (
    probe.get("sourceId") != "dm2"
    or probe.get("bootAssetMd5") != "5cab25f6b975957eae4a203174e7f2a6"
    or movie.get("platform") != 4
    or movie.get("movieActive") != 0
    or movie.get("movieComplete") != 1
    or movie.get("movieRejected") != 0
    or startup.get("phase") != "dm2-runtime"
    or startup.get("startupActive") != 0
    or startup.get("levelLoaded") != 1
    or (party.get("mapIndex"), party.get("mapX"), party.get("mapY"),
        party.get("direction"), party.get("championCount")) != (0, 3, 8, 1, 1)
    or frame != {"accepted": 1, "realAssets": 1,
                 "noCoreFallbacks": 1, "fallbackDraws": 0}
    or script.get("waitFramesRemaining") != 0
    or script.get("pending") != 0
    or output.get("valid") != 1
    or (output.get("windowWidth"), output.get("windowHeight"),
        output.get("drawableWidth"), output.get("drawableHeight")) !=
       (320, 200, 320, 200)
):
    raise SystemExit(f"FAIL: extracted original DM2 Macintosh route: {probe}")
PY

if ! FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$zip_probe" \
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
    --game dm2 --platform mac --data-dir "$repacked_zip" \
    --width 320 --height 200 \
    --script 'wait:1200,key:enter,wait:30,click:115:65,wait:30,click:112:130,wait:30,key:right,wait:30,key:s,wait:30,key:up' \
    --duration 45000 >"$zip_output" 2>&1; then
    cat "$zip_output" >&2
    exit 1
fi
python3 - "$zip_probe" <<'PY'
import json
import sys

with open(sys.argv[1], encoding="utf-8") as probe_file:
    probe = json.load(probe_file)
startup = probe.get("startup", {})
party = probe.get("party", {})
frame = probe.get("dm2RuntimeFrame", {})
movie = probe.get("dm2Startup", {})
if (
    probe.get("sourceId") != "dm2"
    or probe.get("bootAssetMd5") != "5cab25f6b975957eae4a203174e7f2a6"
    or movie.get("platform") != 4
    or movie.get("movieComplete") != 1
    or movie.get("movieRejected") != 0
    or startup.get("phase") != "dm2-runtime"
    or startup.get("levelLoaded") != 1
    or (party.get("mapIndex"), party.get("mapX"), party.get("mapY"),
        party.get("direction"), party.get("championCount")) != (0, 3, 8, 1, 1)
    or frame != {"accepted": 1, "realAssets": 1,
                 "noCoreFallbacks": 1, "fallbackDraws": 0}
):
    raise SystemExit(f"FAIL: original-files ZIP DM2 Macintosh route: {probe}")
PY

mkdir -p "$zip_data_root/dm2"
cp "$repacked_zip" \
    "$zip_data_root/dm2/Dungeon-Master-II-Skullkeep_Mac_EN.zip"
if ! FIRESTAFF_DATA="$zip_data_root" FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
    FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$menu_probe" \
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
    --scale-mode 0 --width 1920 --height 1080 --menu --game dm2 --platform mac \
    --data-dir "$zip_data_root" \
    --script 'wait20,click:1645:262,wait20,click:410:679,wait20,click:450:405,wait20,wait:1200,key:enter,click:900:500,wait:20,click:1074:580,wait:30,key:up,wait:30,key:right,wait:30,key:up,wait:30,key:up' \
    --duration 44000 >"$menu_output" 2>&1; then
    cat "$menu_output" >&2
    exit 1
fi

python3 - "$menu_probe" <<'PY'
import json
import sys

with open(sys.argv[1], encoding="utf-8") as probe_file:
    probe = json.load(probe_file)

startup = probe.get("startup", {})
movie = probe.get("dm2Startup", {})
party = probe.get("party", {})
frame = probe.get("dm2RuntimeFrame", {})
output = probe.get("outputSize", {})
script = probe.get("script", {})
if (
    probe.get("sourceId") != "dm2"
    or probe.get("bootAssetMd5") != "5cab25f6b975957eae4a203174e7f2a6"
    or probe.get("launchedEver") != 1
    or probe.get("active") != 1
    or movie.get("platform") != 4
    or movie.get("movieActive") != 0
    or movie.get("movieComplete") != 1
    or movie.get("movieRejected") != 0
    or startup.get("phase") != "dm2-runtime"
    or startup.get("startupActive") != 0
    or startup.get("levelLoaded") != 1
    or (party.get("mapIndex"), party.get("mapX"), party.get("mapY"),
        party.get("direction"), party.get("championCount")) != (0, 3, 6, 1, 1)
    or frame != {"accepted": 1, "realAssets": 1,
                 "noCoreFallbacks": 1, "fallbackDraws": 0}
    or script.get("waitFramesRemaining") != 0
    or script.get("pending") != 0
    or output.get("valid") != 1
    or (output.get("windowWidth"), output.get("windowHeight"),
        output.get("drawableWidth"), output.get("drawableHeight")) !=
       (1920, 1080, 1920, 1080)
):
    raise SystemExit(f"FAIL: extracted original DM2 Macintosh menu route: {probe}")
PY

# Exercise the first-run collection picker with no selected game. The staged
# ZIP contains only authentic Macintosh files and AppleDouble sidecars, so the
# menu must discover the retail edition and reach its native
# movie, New Game, mirror-selection, and dungeon paths without CLI hints.
mkdir -p "$no_game_data_root/dm2" "$no_game_home"
cp "$repacked_zip" \
    "$no_game_data_root/dm2/Dungeon-Master-II-Skullkeep_Mac_EN.zip"
if ! FIRESTAFF_CONFIG_PATH="$no_game_home/config.toml" \
    FIRESTAFF_DATA="$no_game_data_root" \
    FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
    FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$no_game_probe" \
    HOME="$no_game_home" XDG_CONFIG_HOME="$no_game_home" \
    APPDATA="$no_game_home" SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
    "$app" --debug --width 1920 --height 1080 \
    --data-dir "$no_game_data_root" \
    --script 'wait-scan-complete,wait20,click:1680:262,wait20,click:410:679,wait20,click:450:405,wait:1200,key:enter,click:900:500,wait:20,click:1074:580,wait:30,key:up,wait:30,key:right,wait:30,key:up,wait:30,key:up' \
    --duration 70000 >"$no_game_output" 2>&1; then
    cat "$no_game_output" >&2
    exit 1
fi
if ! grep -Fq 'startup game=none mode=menu' "$no_game_output" ||
   ! grep -Fq "launch phase=game-handoff mode=menu game=dm2 platform=Macintosh edition=mac-en-retail source=$no_game_data_root/dm2/Dungeon-Master-II-Skullkeep_Mac_EN.zip" "$no_game_output"; then
    echo 'FAIL: no-game M12 picker did not select authentic DM2 Macintosh media' >&2
    cat "$no_game_output" >&2
    exit 1
fi
python3 - "$no_game_probe" <<'PY'
import json
import sys

with open(sys.argv[1], encoding="utf-8") as probe_file:
    probe = json.load(probe_file)

startup = probe.get("startup", {})
movie = probe.get("dm2Startup", {})
party = probe.get("party", {})
frame = probe.get("dm2RuntimeFrame", {})
script = probe.get("script", {})
output = probe.get("outputSize", {})
if (
    probe.get("sourceId") != "dm2"
    or probe.get("bootAssetMd5") != "5cab25f6b975957eae4a203174e7f2a6"
    or probe.get("launchedEver") != 1
    or probe.get("active") != 1
    or movie != {"platform": 4, "movieActive": 0, "movieComplete": 1,
                 "movieRejected": 0, "movieFrame": 0}
    or startup.get("phase") != "dm2-runtime"
    or startup.get("startupActive") != 0
    or startup.get("levelLoaded") != 1
    or frame != {"accepted": 1, "realAssets": 1,
                 "noCoreFallbacks": 1, "fallbackDraws": 0}
    or (party.get("mapIndex"), party.get("mapX"), party.get("mapY"),
        party.get("direction"), party.get("championCount")) != (0, 1, 7, 1, 1)
    or script != {"waitFramesRemaining": 0, "pending": 0}
    or output.get("valid") != 1
    or (output.get("windowWidth"), output.get("windowHeight"),
        output.get("drawableWidth"), output.get("drawableHeight")) !=
       (1920, 1080, 1920, 1080)
):
    raise SystemExit(f"FAIL: DM2 Macintosh no-game picker missed authentic runtime: {probe}")
print("PASS: no-game M12 picker reached the authentic DM2 Macintosh dungeon runtime")
PY
while read -r name expected_hash; do
    if [ "$expected_hash" != "$(firestaff_sha256_file "$data_dir/$name")" ]; then
        printf 'FAIL: original DM2 Macintosh file changed during no-game launch: %s\n' \
            "$name" >&2
        exit 1
    fi
done <"$source_hashes"

[ "$graphics_before" = "$(firestaff_sha256_file "$data_dir/Graphics.dat")" ]
[ "$dungeon_before" = "$(firestaff_sha256_file "$data_dir/Dungeon.dat")" ]
[ "$movie_before" = "$(firestaff_sha256_file "$data_dir/Title.MooV")" ]
echo 'PASS: original DM2 Macintosh files and ZIP media reach runtime through CLI, selected-game menu, and no-game picker'
