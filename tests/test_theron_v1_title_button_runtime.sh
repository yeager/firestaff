#!/usr/bin/env bash
set -euo pipefail
app=${1:?Firestaff executable required}
cue=${FIRESTAFF_THERON_JP_CUE:-}
if [[ ! -f "$cue" ]]; then
    echo "SKIP: authentic Theron JP CUE is not staged"
    exit 77
fi
for input in 'click:0:12' 'click:10:30' 'click:319:211' 'enter'; do
    output=$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
        --width 320 --height 224 --scale-mode 0 --presentation-mode v1 \
        --game theron --data-dir "$cue" --boot-probe --boot-probe-frames 0 \
        --debug --script "$input" --boot-probe-expect-phase theron-startup-1 \
        --boot-probe-expect-startup-active 1 --duration 0 2>&1) || {
        printf '%s\n' "$output" >&2
        echo "FAIL: title Button I input $input" >&2
        exit 1
    }
    grep -Fq 'phase=theron-startup-1' <<<"$output" || exit 1
done
echo 'PASS: authentic Theron title accepts Button I throughout the display'
