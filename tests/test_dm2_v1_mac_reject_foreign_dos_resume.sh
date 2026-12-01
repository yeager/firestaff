#!/usr/bin/env sh
set -eu

app=${1:?usage: test_dm2_v1_mac_reject_foreign_dos_resume.sh <firestaff>}
mac_archive=${FIRESTAFF_DM2_MAC_ARCHIVE:-}
dos_archive=${FIRESTAFF_DM2_DOS_ARCHIVE:-}
amiga_archive=${FIRESTAFF_DM2_AMIGA_ARCHIVE:-}
fmtowns_archive=${FIRESTAFF_DM2_FMTOWNS_ARCHIVE:-}
scratch=${FIRESTAFF_TEST_SCRATCH:-"$PWD/.codex-scratch"}

if [ ! -x "$app" ] || [ ! -f "$mac_archive" ] || [ ! -f "$dos_archive" ]; then
    echo 'SKIP: authentic DM2 Macintosh and DOS archives are required'
    exit 77
fi

unset FIRESTAFF_ENABLE_EXTERNAL_ARCHIVE_TOOLS
mkdir -p "$scratch"
config_path="$scratch/dm2-non-pc-resume-rejection-$$.cfg"
trap 'rm -f "$config_path" "$config_path.tmp"' EXIT HUP INT TERM

check_platform_rejection() {
    platform=$1
    archive=$2
    label=$3
    [ -f "$archive" ] || return 0
    if output=$(FIRESTAFF_CONFIG_PATH="$config_path" \
        SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
        --menu --game dm2 --platform "$platform" --data-dir "$archive" \
        --save "$dos_archive::data/sksave1.dat" --script enter --duration 3000 2>&1); then
        printf '%s\n' "$output" >&2
        echo "FAIL: DM2 $label accepted a save through an unsupported platform loader" >&2
        return 1
    fi
    case "$output" in
        *'DM2 Resume is unavailable on the selected platform; no compatible original save loader is implemented'*) ;;
        *)
            printf '%s\n' "$output" >&2
            echo "FAIL: DM2 $label Resume rejection did not identify the unsupported load path" >&2
            return 1
            ;;
    esac
    echo "PASS: authentic DM2 $label launch rejects Resume with a clear platform error"
}

check_platform_rejection mac "$mac_archive" Macintosh
check_platform_rejection amiga "$amiga_archive" Amiga
check_platform_rejection fm-towns "$fmtowns_archive" 'FM Towns'
