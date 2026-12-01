#!/usr/bin/env sh
set -eu
app=${1:?usage: test_dm2_unsupported_platform_cli.sh <firestaff> [python]}
python=${2:-python3}
archive=${FIRESTAFF_DM2_DOS_ARCHIVE:-unused.zip}
repo_root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
scratch_root=${FIRESTAFF_TEST_SCRATCH:-"$PWD/build"}
priority_games_only=${FIRESTAFF_TEST_PRIORITY_GAMES_ONLY:-0}
mkdir -p "$scratch_root"
scratch=$(mktemp -d "$scratch_root/removed-platform.XXXXXX")
trap 'find "$scratch" -depth -delete' EXIT HUP INT TERM

"$python" - "$repo_root/data/asset_validator_checksums_m12.json" <<'PY'
import json
import sys

with open(sys.argv[1], encoding="utf-8") as stream:
    catalog = json.load(stream)
records = catalog["entries"]
if catalog.get("entryCount") != len(records):
    raise SystemExit("FAIL: validator catalog entryCount does not match its entries")
if any(record.get("gameId") == "dm2" and
       "PC-9821" in record.get("description", "")
       for record in records):
    raise SystemExit("FAIL: removed DM2 PC-9821 editions remain in the validator catalog")
print("PASS: removed DM2 PC-9821 editions are absent from the validator catalog")
PY

export FIRESTAFF_CONFIG_PATH="$scratch/menu.toml"
assert_rejected_before_scan() {
    scan_output=$1
    context=$2
    case "$scan_output" in
        *'asset scan:'*|*'scan complete'*|*'startup game='*|*'Firestaff game-data scan'*)
            printf 'FAIL: unsupported game/platform pair entered startup or scanning (%s)\n' \
                "$context" >&2
            printf '%s\n' "$scan_output" >&2
            exit 1
            ;;
    esac
}

if [ "$priority_games_only" = 1 ]; then
    tested_games='dm1 csb dm2'
else
    tested_games='dm1 csb dm2 nexus theron'
fi

# PC-98 is not currently a parsed launch platform. Every game must reject
# these historical aliases before touching its data directory.
for game in $tested_games; do
    for platform in pc98 pc-98 pc9821 pc-9821; do
        for route in direct menu; do
            menu_arg=
            probe_arg=--boot-probe
            if [ "$route" = menu ]; then
                menu_arg=--menu
                probe_arg=
            fi
            if output=$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
                --game "$game" --platform "$platform" --data-dir "$archive" \
                $menu_arg $probe_arg --debug --duration 0 2>&1); then
                echo "FAIL: unsupported platform $platform was accepted for $game ($route)" >&2
                exit 1
            fi
            case "$output" in
                *'firestaff: --platform must be '*) ;;
                *) printf '%s\n' "$output" >&2; exit 1 ;;
            esac
            assert_rejected_before_scan "$output" "$game/$platform/$route"
        done
    done
done
# Check every parsed platform against the launch catalogue. This table makes
# the expected supported editions explicit and ensures all other pairs fail
# before scanning, both for direct launches and game-menu launches.
expect_unsupported_pair() {
    game=$1
    platform=$2
    platform_label=$3
    for route in direct menu; do
        menu_arg=
        if [ "$route" = menu ]; then menu_arg=--menu; fi
        if output=$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
            --game "$game" --platform "$platform" --data-dir "$archive" \
            $menu_arg --debug --duration 0 2>&1); then
            echo "FAIL: unsupported platform $platform was accepted for $game ($route)" >&2
            exit 1
        fi
        if [ "$game" = csb ] && [ "$platform" = pc ]; then
            case "$output" in
                *'firestaff: CSB has no original DOS/PC release; use --platform amiga, atari-st, or fm-towns'*) ;;
                *) printf '%s\n' "$output" >&2; exit 1 ;;
            esac
        else
            case "$output" in
                *"firestaff: game '$game' has no launchable version for --platform $platform_label"*) ;;
                *) printf '%s\n' "$output" >&2; exit 1 ;;
            esac
        fi
        assert_rejected_before_scan "$output" "$game/$platform/$route"
    done
}

platforms='pc amiga atari-st fm-towns mac pce saturn apple-iigs'
for game in $tested_games; do
    for platform in $platforms; do
        case "$game:$platform" in
            dm1:pc|dm1:amiga|dm1:atari-st|dm1:fm-towns|dm1:apple-iigs|csb:amiga|csb:atari-st|csb:fm-towns|dm2:pc|dm2:amiga|dm2:fm-towns|dm2:mac|nexus:saturn|theron:pce)
                continue
                ;;
        esac
        case "$platform" in
            pc) platform_label=PC ;;
            amiga) platform_label=Amiga ;;
            atari-st) platform_label='Atari ST' ;;
            fm-towns) platform_label='FM Towns' ;;
            mac) platform_label=Macintosh ;;
            pce) platform_label='PC Engine' ;;
            saturn) platform_label=Saturn ;;
            apple-iigs) platform_label='Apple IIGS' ;;
            *) echo "FAIL: test has no label for platform $platform" >&2; exit 2 ;;
        esac
        expect_unsupported_pair "$game" "$platform" "$platform_label"
    done
done

if [ "$priority_games_only" != 1 ]; then
    echo 'PASS: unsupported platform pairs across all five games are rejected for direct and menu launches'
else
    echo 'PASS: unsupported platform pairs for DM1/CSB/DM2 are rejected for direct and menu launches'
fi

removed_archive=${FIRESTAFF_DM2_REMOVED_ARCHIVE:-}
if [ -n "$removed_archive" ] && [ -f "$removed_archive" ]; then
    check_removed_archive() {
        archive_path=$1
        if output=$(FIRESTAFF_CONFIG_PATH="$scratch/menu.toml" \
            FIRESTAFF_FAIL_IF_NO_LAUNCH=1 SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
            "$app" --game dm2 --data-dir "$archive_path" \
            --boot-probe --duration 1 2>&1); then
            echo "FAIL: removed PC-9821 archive launched without a platform flag: $archive_path" >&2
            exit 1
        fi
        case "$output" in
            *'firestaff: game unavailable for --game: dm2'*) ;;
            *) printf '%s\n' "$output" >&2; exit 1 ;;
        esac
        if output=$(FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
            SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
            "$app" --menu --game dm2 --data-dir "$archive_path" \
            --script 'key:enter,key:enter,key:enter' --duration 1000 2>&1); then
            echo "FAIL: removed PC-9821 archive launched through the menu: $archive_path" >&2
            exit 1
        fi
        case "$output" in
            *'firestaff: launch smoke failed: no launch reached before exit'*) ;;
            *) printf '%s\n' "$output" >&2; exit 1 ;;
        esac
    }

    check_removed_archive "$removed_archive"
    renamed_archive="$scratch/renamed-original.zip"
    ln -s "$removed_archive" "$renamed_archive"
    check_removed_archive "$renamed_archive"
    echo 'PASS: original and renamed PC-9821 archives cannot launch through automatic discovery or the menu'
fi
echo 'PASS: removed PC-9821 platform aliases are rejected before launch'
