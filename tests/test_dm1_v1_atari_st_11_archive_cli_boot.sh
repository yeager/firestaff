#!/usr/bin/env bash
set -euo pipefail

unset FIRESTAFF_ENABLE_EXTERNAL_ARCHIVE_TOOLS
unset FIRESTAFF_EXIT_AFTER_LAUNCH

if [[ $# -ne 1 ]]; then
    printf 'usage: %s <firestaff-binary>\n' "$0" >&2
    exit 2
fi

app=$1
source_archive=${FIRESTAFF_DM1_ATARI_ST_SOURCE:-"$HOME/.firestaff/data/dm1/Game,Dungeon_Master,Atari_ST,Software.7z"}
extractor=${FIRESTAFF_7ZZ:-7zz}
member=${FIRESTAFF_DM1_ATARI_ST_MEMBER:-'Floppy Disks STX/Dungeon Master for Atati ST v1.1 (English).stx'}
expected_graphics_md5=${FIRESTAFF_DM1_ATARI_ST_GRAPHICS_MD5:-5095a13692702235d2e74f6b2b1367a9}
edition=${FIRESTAFF_DM1_ATARI_ST_EDITION:-'1.1'}
if [[ ! -x "$app" || ! -f "$source_archive" ]] || ! command -v "$extractor" >/dev/null 2>&1; then
    printf '%s\n' 'SKIP: authentic DM1 Atari ST 1.1 STX source or 7zz is not staged'
    exit 77
fi

scratch=${FIRESTAFF_TEST_SCRATCH:-"$PWD/.codex-scratch"}
mkdir -p "$scratch"

# The complete DMWeb preservation archive also contains earlier Atari images.
# The direct archive launch must select the original v1.1 STX, rather than the
# neighboring cracked MSA image that happens to appear first in catalogue
# order. Keep this check on the v1.1 selection used by the archive package;
# the two edition-specific tests below deliberately stage their requested
# member into a one-edition fixture before launch.
if [[ "$edition" == '1.1' ]]; then
    direct_probe=$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
        --game dm1 --data-dir "$source_archive" \
        --boot-probe --boot-probe-frames 2 --duration 0 2>&1) || {
        printf '%s\n' "$direct_probe" >&2
        exit 1
    }
    if ! grep -Fq 'FIRESTAFF BOOT PROBE READY: gameId=dm1' <<<"$direct_probe" ||
       ! grep -Fq "assetMd5=$expected_graphics_md5" <<<"$direct_probe" ||
       ! grep -Fq 'phase=dm1-runtime' <<<"$direct_probe" ||
       ! grep -Fq 'levelLoaded=1' <<<"$direct_probe"; then
        printf '%s\n' "$direct_probe" >&2
        echo 'FAIL: authentic Atari ST 1.1 7z CLI launch selected another edition' >&2
        exit 1
    fi

    direct_menu=$(FIRESTAFF_FAIL_IF_NO_LAUNCH=1 FIRESTAFF_EXIT_AFTER_LAUNCH=1 \
        SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" --debug --menu \
        --game dm1 --data-dir "$source_archive" \
        --script enter,enter,enter --duration 1000 2>&1) || {
        printf '%s\n' "$direct_menu" >&2
        exit 1
    }
    if ! grep -Fq 'DM1 READY: gameId=dm1' <<<"$direct_menu" ||
       ! grep -Fq 'handoff=atari-st-dmcsb1' <<<"$direct_menu" ||
       ! grep -Fq "$source_archive::" <<<"$direct_menu"; then
        printf '%s\n' "$direct_menu" >&2
        echo 'FAIL: authentic Atari ST 1.1 7z did not reach the start-menu handoff' >&2
        exit 1
    fi
fi

stage=$(mktemp -d "$scratch/dm1-atari-st-11.XXXXXX")
trap 'rm -rf "$stage"' EXIT
inner="$stage/Dungeon Master (1987)(FTL)[!].zip"
outer="$stage/Dungeon-Master_Atari-ST_EN.zip"
stx="$stage/Dungeon Master (1987)(FTL)[!].stx"
"$extractor" e -so "$source_archive" "$member" >"$stx" 2>/dev/null
[[ -s "$stx" ]] || { echo 'FAIL: extracted authentic Atari ST 1.1 STX is empty' >&2; exit 1; }
(
    cd "$stage"
    zip -q "$inner" "$(basename "$stx")"
    zip -q "$outer" "$(basename "$inner")"
)

probe=$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
    --game dm1 --platform atari-st --data-dir "$outer" \
    --boot-probe --boot-probe-frames 2 --duration 0 2>&1) || {
    printf '%s\n' "$probe" >&2
    exit 1
}
if ! grep -Fq 'FIRESTAFF BOOT PROBE READY: gameId=dm1' <<<"$probe" ||
   ! grep -Fq "assetMd5=$expected_graphics_md5" <<<"$probe" ||
   ! grep -Fq 'phase=dm1-runtime' <<<"$probe" ||
   ! grep -Fq 'levelLoaded=1' <<<"$probe"; then
    printf '%s\n' "$probe" >&2
    echo "FAIL: authentic Atari ST $edition CLI boot did not select its authenticated graphics" >&2
    exit 1
fi

bash "$(dirname "${BASH_SOURCE[0]}")/lib/test_dm1_source_mouse_direct_cli_route.sh" \
    "$app" atari-st "$outer" "$expected_graphics_md5" \
    "Atari ST v$edition English"

menu=$(FIRESTAFF_FAIL_IF_NO_LAUNCH=1 FIRESTAFF_EXIT_AFTER_LAUNCH=1 \
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" --debug --menu --game dm1 \
    --platform atari-st --data-dir "$outer" \
    --script enter,enter,enter --duration 1000 2>&1) || {
    printf '%s\n' "$menu" >&2
    exit 1
}
if ! grep -Fq 'DM1 READY: gameId=dm1' <<<"$menu" ||
   ! grep -Fq 'handoff=atari-st-dmcsb1' <<<"$menu" ||
   ! grep -Fq 'GRAPHICS.DAT' <<<"$menu"; then
    printf '%s\n' "$menu" >&2
    echo "FAIL: authentic Atari ST $edition media did not reach the M12 start-menu handoff" >&2
    exit 1
fi

# Select an unwrapped original disk explicitly, with an independent identical
# copy and the already staged archive beside it. Both entry points must retain
# the selected physical owner rather than a hash-equivalent neighbouring file.
selected_stx="$stage/selected.STX"
cp "$stx" "$selected_stx"
cp "$stx" "$stage/000-duplicate.stx"
for entry_point in cli menu; do
    direct_args=(--boot-probe --boot-probe-frames 2 --duration 0)
    if [[ "$entry_point" == menu ]]; then
        direct_args=(--menu --script enter,enter,enter --duration 1000)
    fi
    direct_disk=$(FIRESTAFF_CONFIG_PATH="$stage/direct-$entry_point.toml" \
        FIRESTAFF_FAIL_IF_NO_LAUNCH=1 FIRESTAFF_EXIT_AFTER_LAUNCH=1 \
        SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
        --game dm1 --platform atari-st --data-dir "$selected_stx" --debug \
        "${direct_args[@]}" 2>&1) || {
        printf '%s\n' "$direct_disk" >&2
        exit 1
    }
    if ! grep -Fq 'DM1 READY: gameId=dm1' <<<"$direct_disk" ||
       ! grep -Fq 'handoff=atari-st-dmcsb1' <<<"$direct_disk" ||
       ! grep -Fq "graphicsPath=$selected_stx::GRAPHICS.DAT" <<<"$direct_disk" ||
       ! grep -Fq "dungeonPath=$selected_stx::DUNGEON.DAT" <<<"$direct_disk"; then
        printf '%s\n' "$direct_disk" >&2
        echo "FAIL: Atari ST $edition $entry_point lost the explicitly selected STX owner" >&2
        exit 1
    fi
    if [[ "$entry_point" == cli ]] &&
       { ! grep -Fq 'FIRESTAFF BOOT PROBE READY: gameId=dm1' <<<"$direct_disk" ||
         ! grep -Fq 'phase=dm1-runtime' <<<"$direct_disk" ||
         ! grep -Fq "assetMd5=$expected_graphics_md5" <<<"$direct_disk" ||
         ! grep -Fq 'levelLoaded=1' <<<"$direct_disk"; }; then
        printf '%s\n' "$direct_disk" >&2
        echo "FAIL: Atari ST $edition direct STX did not load its original world" >&2
        exit 1
    fi
done
echo "PASS: authentic Atari ST $edition direct STX retains its owner through CLI and M12 loading"

bash "$(dirname "${BASH_SOURCE[0]}")/verify_dm1_atari_first_hall_handoff.sh" \
    "$app" "$outer" "English v$edition"

# The default 960x540 host view presents a centered 640x400 game image. This
# point maps to the source C127 portrait hit point (112,83).
m12_hoc_route='enter,enter,enter,wait30,enter,wait60,enter'
for token in up up up up turn-left up up up turn-left \
    up up up up up turn-right up up turn-right up turn-left \
    up up turn-right up turn-left up up turn-left; do
    m12_hoc_route+=",wait30,$token"
done
m12_hoc_route+=',wait30,click:384:236,wait10,click:420:300,wait30,key:kp6,wait60'
# Run the same source-derived C127 choice and movement sequence through both
# physical owners. Each session starts with its own empty config and HOME.
for media_kind in archive disk; do
    media_path="$outer"
    if [[ "$media_kind" == disk ]]; then media_path="$selected_stx"; fi
    run_root="$stage/runtime-$media_kind"
    mkdir -p "$run_root/home"
    runtime_probe="$run_root/runtime.json"
    if ! HOME="$run_root/home" FIRESTAFF_CONFIG_PATH="$run_root/config.toml" \
        FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
        FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$runtime_probe" \
        SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" --menu --game dm1 \
        --platform atari-st --data-dir "$media_path" --debug \
        --script "$m12_hoc_route" --duration 45000 >"$run_root/runtime.log" 2>&1; then
        cat "$run_root/runtime.log" >&2
        exit 1
    fi
    if [[ "$media_kind" == disk ]] &&
       { ! grep -Fq "graphicsPath=$selected_stx::GRAPHICS.DAT" "$run_root/runtime.log" ||
         ! grep -Fq "dungeonPath=$selected_stx::DUNGEON.DAT" "$run_root/runtime.log"; }; then
        cat "$run_root/runtime.log" >&2
        echo "FAIL: Atari ST $edition live input lost its selected disk owner" >&2
        exit 1
    fi
python3 - "$runtime_probe" "$edition $media_kind" "$expected_graphics_md5" <<'PY'
import json
import sys

with open(sys.argv[1], encoding="utf-8") as probe_file:
    probe = json.load(probe_file)
startup = probe["startup"]
party = probe["party"]
if (probe["bootAssetMd5"] != sys.argv[3] or
        probe["launchedEver"] != 1 or probe["active"] != 1 or
        probe["sourceId"] != "dm1" or startup["receiptReady"] != 1 or
        startup["active"] != 1 or startup["startupActive"] != 0 or
        startup["dm1StartupHandoffExecuted"] != 1 or
        startup["dm1StartupHoCFirstFrameReady"] != 1 or
        startup["levelLoaded"] != 1 or startup["phase"] != "dm1-runtime" or
        (party["mapIndex"], party["mapX"], party["mapY"],
         party["direction"], party["championCount"]) != (0, 10, 4, 1, 1) or
        probe["dm1HoC"] != {"candidatePanel": 0, "candidateOrdinal": -1,
                           "candidatePartyIndex": -1}):
    raise SystemExit(f"FAIL: authentic DM1 Atari ST {sys.argv[2]} menu did not confirm C127 ordinal 14 and route input: {probe}")
print(f"PASS: authentic DM1 Atari ST {sys.argv[2]} M12 confirms C127 ordinal 14 and routes live input")
PY
done
cmp "$stx" "$selected_stx"
cmp "$stx" "$stage/000-duplicate.stx"

echo "PASS: authentic DM1 Atari ST $edition archive and direct disk confirm Hall choice and route live input through M12"
