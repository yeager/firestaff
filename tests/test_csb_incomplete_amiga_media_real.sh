#!/usr/bin/env bash
set -euo pipefail
. "$(dirname "$0")/lib/portable_sha256.sh"

app=${1:?usage: test_csb_incomplete_amiga_media_real.sh <firestaff> <data-root>}
data_root=${2:?usage: test_csb_incomplete_amiga_media_real.sh <firestaff> <data-root>}
source_dir=${FIRESTAFF_CSB_AMIGA33_DIR:-"$data_root/csb/amiga33-original"}
files=(Graphics.DAT TITL.DAT APPA.FTL ANIM.FTL APPB.FTL KAOS.FTL)

if [[ ! -x "$app" ]]; then
    echo 'SKIP: Firestaff executable is unavailable'
    exit 77
fi
for name in "${files[@]}"; do
    if [[ ! -f "$source_dir/$name" ]]; then
        echo "SKIP: authentic CSB Amiga 3.3 $name is unavailable"
        exit 77
    fi
done

scratch_root=${FIRESTAFF_TEST_SCRATCH:-"$PWD/.codex-scratch"}
mkdir -p "$scratch_root"
scratch=$(mktemp -d "$scratch_root/csb-incomplete-amiga-real.XXXXXX")
cleanup() {
    if [[ ${FIRESTAFF_KEEP_TEST_SCRATCH:-0} == 1 ]]; then
        echo "TEST SCRATCH PRESERVED: $scratch"
    else
        python3 - "$scratch" <<'PY'
import pathlib, shutil, sys
shutil.rmtree(pathlib.Path(sys.argv[1]), ignore_errors=True)
PY
    fi
}
trap cleanup EXIT HUP INT TERM

source_hashes=()
for name in "${files[@]}"; do
    source_hashes+=("$(firestaff_sha256_file "$source_dir/$name")")
done

csb_root="$scratch/data/csb"
mkdir -p "$csb_root"
for name in "${files[@]}"; do
    cp "$source_dir/$name" "$csb_root/$name"
    staged_hash=$(firestaff_sha256_file "$csb_root/$name")
    original_hash=$(firestaff_sha256_file "$source_dir/$name")
    if [[ "$staged_hash" != "$original_hash" ]]; then
        echo "FAIL: staged CSB original differs from source: $name" >&2
        exit 1
    fi
done
if [[ -e "$csb_root/Dungeon.DAT" || -e "$csb_root/DUNGEON.DAT" ]]; then
    echo 'FAIL: incomplete-media fixture unexpectedly contains DUNGEON.DAT' >&2
    exit 1
fi

direct_home="$scratch/direct-home"
mkdir -p "$direct_home"
direct_log="$scratch/direct-cli.log"
if FIRESTAFF_CONFIG_PATH="$direct_home/config.toml" \
   FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
   HOME="$direct_home" XDG_CONFIG_HOME="$direct_home" APPDATA="$direct_home" \
   SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
   "$app" --debug --game csb --platform amiga --data-dir "$scratch/data" \
       --boot-probe --duration 0 >"$direct_log" 2>&1; then
    echo 'FAIL: direct CSB CLI accepted an Amiga package without DUNGEON.DAT' >&2
    cat "$direct_log" >&2
    exit 1
fi

menu_home="$scratch/menu-home"
mkdir -p "$menu_home"
menu_log="$scratch/menu.log"
FIRESTAFF_CONFIG_PATH="$menu_home/config.toml" \
HOME="$menu_home" XDG_CONFIG_HOME="$menu_home" APPDATA="$menu_home" \
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
    "$app" --debug --data-dir "$scratch/data" \
    --script 'wait-scan-complete,wait20,key:down,wait20,key:enter,wait20,key:enter' \
    --duration 5000 >"$menu_log" 2>&1 || {
        cat "$menu_log" >&2
        exit 1
    }

for log in "$direct_log" "$menu_log"; do
    for required in \
        'csb available=no' \
        'csb inventory-file=graphics matched' \
        'csb inventory-file=dungeon missing'; do
        if ! grep -Fq "$required" "$log"; then
            echo "FAIL: CSB admission log omits '$required'" >&2
            cat "$log" >&2
            exit 1
        fi
    done
    if grep -Fq 'launch phase=game-handoff' "$log" ||
       grep -Fq 'phase=csb-runtime' "$log"; then
        echo 'FAIL: incomplete CSB Amiga media reached game runtime' >&2
        cat "$log" >&2
        exit 1
    fi
done

grep -Fq 'startup game=csb mode=direct platform=Amiga' "$direct_log" || {
    echo 'FAIL: direct admission route did not exercise CSB Amiga' >&2
    cat "$direct_log" >&2
    exit 1
}
grep -Fq 'startup game=none mode=menu' "$menu_log" || {
    echo 'FAIL: no-game route did not exercise the startup menu' >&2
    cat "$menu_log" >&2
    exit 1
}
grep -Fq 'game=csb available=0' "$menu_log" || {
    echo 'FAIL: startup menu did not keep incomplete CSB unavailable' >&2
    cat "$menu_log" >&2
    exit 1
}

for index in "${!files[@]}"; do
    name=${files[$index]}
    if [[ $(firestaff_sha256_file "$source_dir/$name") != "${source_hashes[$index]}" ]]; then
        echo "FAIL: original CSB Amiga media changed during test: $name" >&2
        exit 1
    fi
done

echo 'PASS: authentic CSB Amiga graphics and startup package are identified, missing DUNGEON.DAT is reported, and CLI/menu both block launch'
