#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 1 ]]; then
    printf 'usage: %s <firestaff-binary>\n' "$0" >&2
    exit 2
fi

app=$1
cue=${FIRESTAFF_THERON_JP_CUE:-}
if [[ -z "$cue" ]]; then
    for candidate in \
        "$HOME/.firestaff/data/theron/TQJP.cue" \
        "$HOME/.firestaff/data/theron/Dungeon Master - Theron's Quest (Japan) (Rev 1).cue"; do
        if [[ -f "$candidate" ]]; then
            cue=$candidate
            break
        fi
    done
fi
expected_md5_raw=b7afb338ad31be1025b53f9aff12d73a
expected_md5_iso=62a39bbf43415c9739c41c2481080a49

if [[ ! -x "$app" ]]; then
    printf 'FAIL: Firestaff executable is unavailable: %s\n' "$app" >&2
    exit 1
fi
if [[ ! -f "$cue" ]]; then
    printf 'SKIP: authentic Theron JP CUE is not staged\n'
    exit 77
fi

output=$(FIRESTAFF_DEBUG_HUD=1 \
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
    --game theron \
    --data-dir "$cue" \
    --boot-probe \
    --boot-probe-frames 0 \
    --debug \
    --script 'enter,enter,action,right,right,up,left,down,up,right,up' \
    --boot-probe-expect-phase theron-runtime \
    --boot-probe-expect-runtime \
    --boot-probe-expect-level-loaded 1 \
    --boot-probe-expect-party 1,3,3 \
    --boot-probe-expect-champions 1 \
    --boot-probe-expect-startup-active 0 \
    --duration 0 2>&1) || {
    printf '%s\n' "$output" >&2
    exit 1
}

if ! grep -Fq 'FIRESTAFF BOOT PROBE READY: gameId=theron' <<<"$output" ||
   ! grep -Fq 'firestaff: theron-native-cold bootstrap-verified machine-unbound' <<<"$output" ||
   ! grep -Fq 'sourceKind=4 sourceId=theron ' <<<"$output" ||
   ! grep -Eq "assetMd5=($expected_md5_raw|$expected_md5_iso)" <<<"$output" ||
   ! grep -Fq 'phase=theron-runtime' <<<"$output" ||
   ! grep -Fq 'levelLoaded=1' <<<"$output" ||
   ! grep -Fq 'party=1,3,3 champions=1' <<<"$output" ||
   ! grep -Fq 'startupActive=0' <<<"$output" ||
   ! grep -Fq 'theronTrack01CddaReady=1' <<<"$output" ||
   ! grep -Fq 'theron Track 01 CDDA stream started=1' <<<"$output" ||
   ! grep -Eq 'queued-chunks=[1-9][0-9]*' <<<"$output" ||
   ! grep -Fq 'source-bytes=8263060' <<<"$output" ||
   ! grep -Fq 'theronTrack19NameBankReady=1' <<<"$output" ||
   ! grep -Fq 'theronTrack19ItemMappingProven=1' <<<"$output"; then
    printf '%s\n' "$output" >&2
    printf '%s\n' 'FAIL: authentic Theron JP CUE did not retain Track 01 CDDA and Track 19 bindings through native runtime startup' >&2
    exit 1
fi

# JP initialization crosses the open pad at (0,0) to (2,3), facing east.
# Two right turns face west, and the forward step reaches (1,3).
# The final right turn faces the wall at (0,3), blocking the last step.
# Check host receipts separately from the final pose and idle event stream.
receipt_count=$(grep -cF 'firestaff: theron-input-receipt ' <<<"$output" || true)
event_count=$(grep -cF 'firestaff: game-event-stream game=theron ' <<<"$output" || true)
if [[ "$receipt_count" != 8 || "$event_count" != 1 ]] ||
   ! grep -Eq 'game-event-stream game=theron .*native-vdc-frame-ready=[01] captured-vdc-frame=[01]' <<<"$output" ||
   ! grep -Eq 'theron-input-receipt .*scope=MOVE .*moved=1' <<<"$output" ||
   ! grep -Eq 'theron-input-receipt .*scope=TURN .*turned=1' <<<"$output" ||
   ! grep -Eq 'theron-input-receipt .*scope=MOVE .*blocked=1' <<<"$output"; then
    printf '%s\n' "$output" >&2
    printf '%s\n' 'FAIL: native Theron input receipts or event-stream diagnostics changed' >&2
    exit 1
fi

directory_output=$(FIRESTAFF_DEBUG_HUD=1 \
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
    --theron-native jp \
    --data-dir "$(dirname "$cue")" \
    --boot-probe \
    --boot-probe-frames 0 \
    --debug \
    --script 'enter,enter,action,right,right,up,left,down,up,right,up' \
    --boot-probe-expect-phase theron-runtime \
    --boot-probe-expect-runtime \
    --boot-probe-expect-level-loaded 1 \
    --boot-probe-expect-party 1,3,3 \
    --boot-probe-expect-startup-active 0 \
    --duration 0 2>&1) || {
    printf '%s\n' "$directory_output" >&2
    exit 1
}
if ! grep -Fq 'theronTrack01CddaReady=1' <<<"$directory_output" ||
   ! grep -Fq 'theron Track 01 CDDA stream started=1' <<<"$directory_output" ||
   ! grep -Eq 'queued-chunks=[1-9][0-9]*' <<<"$directory_output" ||
   ! grep -Fq 'source-bytes=8263060' <<<"$directory_output" ||
   ! grep -Fq 'theronTrack19NameBankReady=1' <<<"$directory_output" ||
   ! grep -Fq 'theronTrack19ItemMappingProven=1' <<<"$directory_output"; then
    printf '%s\n' "$directory_output" >&2
    printf '%s\n' 'FAIL: native JP directory selection did not preserve CUE sibling media' >&2
    exit 1
fi

# Exercise the normal SDL event loop after the startup script enters the
# dungeon. The explicit 1x window places the source canvas at (0,12).
sdl_output=$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
    --debug --width 320 --height 224 --scale-mode 0 --presentation-mode v1 \
    --game theron --data-dir "$cue" \
    --script 'enter,enter,action,key:q,key:w,click:204:144' \
    --duration 5000 2>&1) || {
    printf '%s\n' "$sdl_output" >&2
    exit 1
}
if ! grep -Fq 'renderer ready video-driver=dummy window=320x224 drawable=320x224 present=0,12 320x200' <<<"$sdl_output" ||
   ! grep -Eq 'theron-input-receipt .*scope=MOVE .*blocked=1' <<<"$sdl_output" ||
   ! grep -Eq 'game-action game=theron .*input=pointer-left point=204,132 .*outcome="LEFT"' <<<"$sdl_output" ||
   [[ $(grep -cF 'firestaff: theron-input-receipt ' <<<"$sdl_output" || true) != 3 ]]; then
    printf '%s\n' "$sdl_output" >&2
    printf '%s\n' 'FAIL: native Theron SDL keyboard and mouse controls changed' >&2
    exit 1
fi

printf '%s\n' 'PASS: authentic Theron JP CUE and directory routes stream Track 01 audio, bind Track 19, and accept native runtime input'
