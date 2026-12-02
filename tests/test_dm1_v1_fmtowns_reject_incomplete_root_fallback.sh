#!/usr/bin/env bash
set -euo pipefail

app=${1:?usage: test_dm1_v1_fmtowns_reject_incomplete_root_fallback.sh <firestaff>}
loose_media=${FIRESTAFF_DM1_FMTOWNS_LOOSE_DIR:-"$HOME/.firestaff/data/dm1/fmtowns_iso"}

if [[ ! -x "$app" ||
      ! -f "$loose_media/DATA/GRAPHICS.DAT" || ! -f "$loose_media/DATA/DUNGEON.DAT" ||
      ! -f "$loose_media/EDM.EXP" || ! -f "$loose_media/TMENU.EXP" ]]; then
    echo 'SKIP: authentic extracted DM1 FM Towns loose data is required'
    exit 77
fi

scratch_root=${FIRESTAFF_TEST_SCRATCH:-"$PWD/.codex-scratch"}
mkdir -p "$scratch_root"
scratch=$(mktemp -d "$scratch_root/dm1-fmtowns-root-fallback.XXXXXX")
trap 'rm -rf "$scratch"' EXIT HUP INT TERM

# Derive the rejected first-root candidate from the installed original loose
# image. Removing one required launcher file makes it incomplete without
# modifying any user media. The next root remains a byte-identical full copy.
legacy_root="$scratch/legacy"
originals_root="$scratch/originals"
mkdir -p "$legacy_root/dm1" "$originals_root/dm1" "$scratch/home"
cp -R "$loose_media/." "$legacy_root/dm1/"
rm "$legacy_root/dm1/TMENU.EXP"
cp -R "$loose_media/." "$originals_root/dm1/"

run_and_check() {
    local route=$1
    shift
    local log="$scratch/$route.log"
    local probe="$scratch/$route.json"
    local expected_route
    local route_env=(FIRESTAFF_DATA="$legacy_root"
                     FIRESTAFF_ORIGINALS_DIR="$originals_root"
                     FIRESTAFF_CONFIG_PATH="$scratch/$route.toml"
                     HOME="$scratch/home" XDG_CONFIG_HOME="$scratch/home"
                     SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy)
    if [[ $route == direct ]]; then
        if ! env "${route_env[@]}" "$app" --debug "$@" >"$log" 2>&1; then
            cat "$log" >&2
            return 1
        fi
    elif ! env "${route_env[@]}" \
         FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
         FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$probe" \
         "$app" --debug "$@" >"$log" 2>&1; then
        cat "$log" >&2
        return 1
    fi
    if [[ $route == direct ]]; then
        expected_route="selected game=dm1 platform=FM Towns edition=fmtowns-en source=$originals_root/dm1/DATA/GRAPHICS.DAT"
    else
        expected_route="launch phase=game-handoff mode=menu game=dm1 platform=FM Towns edition=fmtowns-en source=$originals_root/dm1/DATA/GRAPHICS.DAT"
    fi
    if ! grep -Fq "$expected_route" "$log"; then
        cat "$log" >&2
        echo "FAIL: $route did not bypass the incomplete first Towns root" >&2
        return 1
    fi
    if [[ $route == direct ]]; then
        for field in 'assetMd5=c10c512f63461ebe79b5ac365115b61b' \
            'platformHandoff=fmtowns-tmenu-edm' 'phase=dm1-runtime' 'levelLoaded=1'; do
            grep -Fq "$field" "$log" || { cat "$log" >&2; return 1; }
        done
    else
        python3 - "$probe" <<'PY'
import json
import sys

with open(sys.argv[1], encoding='utf-8') as stream:
    probe = json.load(stream)
startup = probe['startup']
if (probe['sourceId'] != 'dm1' or
        probe['bootAssetMd5'] != 'c10c512f63461ebe79b5ac365115b61b' or
        probe['launchedEver'] != 1 or probe['active'] != 1 or
        startup['phase'] != 'dm1-runtime' or startup['levelLoaded'] != 1):
    raise SystemExit(f'FAIL: launcher did not reach DM1 FM Towns runtime: {probe}')
PY
    fi
}

run_and_check direct --game dm1 --platform fm-towns \
    --boot-probe --boot-probe-frames 2 --duration 0
run_and_check menu --menu --width 1920 --height 1080 \
    --script 'wait-scan-complete,wait20,click:700:262,wait20,click:410:405,wait20,click:450:405,wait20' \
    --duration 12000

echo 'PASS: incomplete first-root DM1 FM Towns files do not hide the complete original in the next root (direct CLI and launcher)'
