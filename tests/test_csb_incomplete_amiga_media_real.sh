#!/usr/bin/env bash
set -euo pipefail
. "$(dirname "$0")/lib/portable_sha256.sh"

firestaff_md5_file() {
    if command -v md5sum >/dev/null 2>&1; then
        md5sum "$1" | awk '{print $1}'
    elif command -v md5 >/dev/null 2>&1; then
        md5 -q "$1"
    else
        python3 - "$1" <<'PY'
import hashlib
import sys

digest = hashlib.md5()
with open(sys.argv[1], "rb") as source:
    for block in iter(lambda: source.read(1024 * 1024), b""):
        digest.update(block)
print(digest.hexdigest())
PY
    fi
}

app=${1:?usage: test_csb_incomplete_amiga_media_real.sh <firestaff> <data-root>}
data_root=${2:?usage: test_csb_incomplete_amiga_media_real.sh <firestaff> <data-root>}
source_dir=${FIRESTAFF_CSB_AMIGA33_DIR:-"$data_root/csb/amiga33-original"}
towns_dungeon=${FIRESTAFF_CSB_TOWNS_DUNGEON:-"$data_root/csb/fmtowns_iso/CDATA/DUNGEON.DAT"}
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
if [[ ! -f "$towns_dungeon" ]]; then
    echo 'SKIP: authentic CSB FM Towns English DUNGEON.DAT is unavailable'
    exit 77
fi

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
towns_dungeon_hash=$(firestaff_sha256_file "$towns_dungeon")
towns_dungeon_md5=$(firestaff_md5_file "$towns_dungeon")
if [[ "$towns_dungeon_md5" != 83c56cf1b779e7460a55c9299ebeb04b ]]; then
    echo 'SKIP: supplied CSB Towns dungeon is not the authenticated English original'
    exit 77
fi

run_case() {
    local case_id=$1
    local include_foreign_dungeon=$2
    local data="$scratch/$case_id/data"
    local csb_root="$data/csb"
    local name index direct_home menu_home direct_log menu_log
    mkdir -p "$csb_root"
    for name in "${files[@]}"; do
        cp "$source_dir/$name" "$csb_root/$name"
        local staged_hash original_hash
        staged_hash=$(firestaff_sha256_file "$csb_root/$name")
        original_hash=$(firestaff_sha256_file "$source_dir/$name")
        if [[ "$staged_hash" != "$original_hash" ]]; then
            echo "FAIL: staged CSB original differs from source: $name" >&2
            return 1
        fi
    done
    if [[ "$include_foreign_dungeon" == 1 ]]; then
        cp "$towns_dungeon" "$csb_root/DUNGEON.DAT"
        if [[ $(firestaff_sha256_file "$csb_root/DUNGEON.DAT") != "$towns_dungeon_hash" ]]; then
            echo 'FAIL: staged FM Towns dungeon differs from the original' >&2
            return 1
        fi
    elif [[ -e "$csb_root/Dungeon.DAT" || -e "$csb_root/DUNGEON.DAT" ]]; then
        echo 'FAIL: absent-dungeon fixture unexpectedly contains DUNGEON.DAT' >&2
        return 1
    fi

    direct_home="$scratch/$case_id/direct-home"
    mkdir -p "$direct_home"
    direct_log="$scratch/$case_id/direct-cli.log"
    if FIRESTAFF_CONFIG_PATH="$direct_home/config.toml" \
       FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
       HOME="$direct_home" XDG_CONFIG_HOME="$direct_home" APPDATA="$direct_home" \
       SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
       "$app" --debug --game csb --platform amiga --data-dir "$data" \
           --boot-probe --duration 0 >"$direct_log" 2>&1; then
        echo "FAIL: direct CSB CLI accepted $case_id media" >&2
        cat "$direct_log" >&2
        return 1
    fi

    menu_home="$scratch/$case_id/menu-home"
    mkdir -p "$menu_home"
    menu_log="$scratch/$case_id/menu.log"
    FIRESTAFF_CONFIG_PATH="$menu_home/config.toml" \
    HOME="$menu_home" XDG_CONFIG_HOME="$menu_home" APPDATA="$menu_home" \
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
        "$app" --debug --data-dir "$data" \
        --script 'wait-scan-complete,wait20,key:down,wait20,key:enter,wait20,key:enter' \
        --duration 5000 >"$menu_log" 2>&1 || {
            cat "$menu_log" >&2
            return 1
        }

    for log in "$direct_log" "$menu_log"; do
        for required in \
            'csb available=no' \
            'csb inventory-file=graphics matched' \
            'csb inventory-file=dungeon missing'; do
            if ! grep -Fq "$required" "$log"; then
                echo "FAIL: $case_id log omits '$required'" >&2
                cat "$log" >&2
                return 1
            fi
        done
        if grep -Fq 'launch phase=game-handoff' "$log" ||
           grep -Fq 'phase=csb-runtime' "$log"; then
            echo "FAIL: $case_id CSB Amiga media reached game runtime" >&2
            cat "$log" >&2
            return 1
        fi
    done
    grep -Fq 'startup game=csb mode=direct platform=Amiga' "$direct_log" || {
        echo "FAIL: $case_id did not exercise direct CSB Amiga startup" >&2
        cat "$direct_log" >&2
        return 1
    }
    grep -Fq 'startup game=none mode=menu' "$menu_log" || {
        echo "FAIL: $case_id did not exercise the no-game menu" >&2
        cat "$menu_log" >&2
        return 1
    }
    grep -Fq 'game=csb available=0' "$menu_log" || {
        echo "FAIL: menu did not keep $case_id CSB media unavailable" >&2
        cat "$menu_log" >&2
        return 1
    }
    echo "PASS: $case_id CSB media reports the missing Amiga dungeon and blocks CLI/menu launch"
}

run_case absent-dungeon 0
run_case foreign-fmtowns-dungeon 1

for index in "${!files[@]}"; do
    name=${files[$index]}
    if [[ $(firestaff_sha256_file "$source_dir/$name") != "${source_hashes[$index]}" ]]; then
        echo "FAIL: original CSB Amiga media changed during test: $name" >&2
        exit 1
    fi
done
if [[ $(firestaff_sha256_file "$towns_dungeon") != "$towns_dungeon_hash" ]]; then
    echo 'FAIL: original CSB FM Towns dungeon changed during test' >&2
    exit 1
fi

echo 'PASS: authentic CSB Amiga media is identified without borrowing another edition dungeon'
