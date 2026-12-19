#!/bin/sh
set -eu

# A diagnostic developer opt-in must not turn this native archive test
# into a test of external extraction tools.
unset FIRESTAFF_ENABLE_EXTERNAL_ARCHIVE_TOOLS

firestaff_cli="${1:?Firestaff executable is required}"
# A test-specific nested archive must win over a generic Atari media override;
# CTest may inherit that override from the invoking shell.
media_path="${FIRESTAFF_CSB_ATARI_NESTED_ZIP:-${FIRESTAFF_CSB_ATARI_MEDIA:-$HOME/.firestaff/data/csb/chaos_strikes_back_ftl.zip}}"

if [ ! -x "$firestaff_cli" ] || [ ! -f "$media_path" ]; then
    echo "SKIP: nested CSB Atari ST campaign archive or Firestaff executable is unavailable"
    exit 77
fi

title_output="$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
    --game csb --platform atari-st --data-dir "$media_path" \
    --debug --boot-probe --boot-probe-frames 2 --duration 0 2>&1)" || {
    printf '%s\n' "$title_output" >&2
    exit 1
}
case "$title_output" in
    # The nested ZIP preserves the same Atari ST ANIMATE.SCR title owner as
    # the loose STX dump.  It is not a generic already-loaded CSB title.
    *sourceId=csb*assetMd5=ebf6a57af3f27782e358c0490bfd2f2e*phase=csb-atari-st-animation*startupAnimation=animate-scr*titleReady=1*levelLoaded=0*) ;;
    *)
        echo "FAIL: nested CSB Atari archive did not reach the source title"
        printf '%s\n' "$title_output" >&2
        exit 1
        ;;
esac
case "$title_output" in
    *"source=$media_path::"*) ;;
    *)
        echo "FAIL: CSB Atari title resolved a different archive than the selected original" >&2
        printf '%s\n' "$title_output" >&2
        exit 1
        ;;
esac

runtime_output="$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
    --width 960 --height 600 --game csb --platform atari-st --data-dir "$media_path" \
    --boot-probe --boot-probe-frames 180 --script 'enter,click:813:156' \
    --boot-probe-expect-runtime --boot-probe-expect-level-loaded 1 --duration 0 2>&1)" || {
    printf '%s\n' "$runtime_output" >&2
    exit 1
}
case "$runtime_output" in
    *phase=inactive*startupActive=0*levelLoaded=1*map=0*party=9,0,2*runtimeTick=*csbViewportHash=*) ;;
    *)
        echo "FAIL: nested CSB Atari Prison click did not reach its original map-0 start pose"
        printf '%s\n' "$runtime_output" >&2
        exit 1
        ;;
esac
if ! printf '%s\n' "$runtime_output" | grep -Eq 'csbViewportHash=[1-9][0-9]*'; then
    echo "FAIL: nested CSB Atari runtime did not render a dungeon viewport" >&2
    printf '%s\n' "$runtime_output" >&2
    exit 1
fi

movement_output="$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
    --width 960 --height 600 --game csb --platform atari-st --data-dir "$media_path" \
    --boot-probe --boot-probe-frames 180 --script 'enter,click:813:156,wait:200,up' \
    --boot-probe-expect-runtime --boot-probe-expect-level-loaded 1 --duration 0 2>&1)" || {
    printf '%s\n' "$movement_output" >&2
    exit 1
}
case "$movement_output" in
    *phase=inactive*startupActive=0*levelLoaded=1*party=9,1,2*runtimeTick=*csbViewportHash=*) ;;
    *)
        echo "FAIL: nested CSB Atari start menu/title input did not consume first UP movement"
        printf '%s\n' "$movement_output" >&2
        exit 1
        ;;
esac
if ! printf '%s\n' "$movement_output" | grep -Eq 'csbViewportHash=[1-9][0-9]*'; then
    echo "FAIL: nested CSB Atari movement did not render a dungeon viewport" >&2
    printf '%s\n' "$movement_output" >&2
    exit 1
fi

menu_output="$(FIRESTAFF_FAIL_IF_NO_LAUNCH=1 FIRESTAFF_EXIT_AFTER_LAUNCH=1 \
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
    --width 960 --height 600 --menu --game csb --platform atari-st --data-dir "$media_path" \
    --script enter,enter,enter,wait-csb-entrance,click:813:156 --duration 2000 2>&1)" || {
    printf '%s\n' "$menu_output" >&2
    exit 1
}
case "$menu_output" in
    *"CSB READY: gameId=csb"*csb-st20-21-en*route=startup*) ;;
    *)
        echo "FAIL: nested CSB Atari start-menu launch did not retain media"
        printf '%s\n' "$menu_output" >&2
        exit 1
        ;;
esac

echo "PASS: authentic CSB Atari archive -> STX title, runtime movement, and start-menu launch"
