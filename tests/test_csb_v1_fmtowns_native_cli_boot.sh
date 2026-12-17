#!/bin/sh
set -eu
. "$(dirname "$0")/lib/portable_sha256.sh"

firestaff_cli="${1:?Firestaff executable is required}"
data_dir="${FIRESTAFF_CSB_FMTOWNS_GAME_DATA_DIR:-$HOME/.firestaff/data/csb/Dungeon-Master-Chaos-Strikes-Back-Expansion-Set-1_FM-Towns_JA-EN.zip}"
language="${FIRESTAFF_CSB_FMTOWNS_GAME_LANGUAGE:-en}"
user_save="${FIRESTAFF_CSB_FMTOWNS_USER_SAVE:-}"
loose_data_root="${FIRESTAFF_CSB_FMTOWNS_LOOSE_DATA_ROOT:-$HOME/.firestaff/data/csb/fmtowns_iso}"
edition_arg=""
expected_media="$data_dir"
scratch_root=${FIRESTAFF_TEST_SCRATCH:-"$PWD/.codex-scratch"}
entrance_capture_dir=""
isolated_home=""
root_selected_fixture=""

cleanup_entrance_capture() {
    if [ -n "$entrance_capture_dir" ] && [ -d "$entrance_capture_dir" ]; then
        find "$entrance_capture_dir" -depth -delete
    fi
    entrance_capture_dir=""
}
cleanup_test_artifacts() {
    cleanup_entrance_capture
    if [ -n "$root_selected_fixture" ] && [ -d "$root_selected_fixture" ]; then
        find "$root_selected_fixture" -depth -delete
    fi
    root_selected_fixture=""
    if [ -n "$isolated_home" ] && [ -d "$isolated_home" ]; then
        find "$isolated_home" -depth -delete
    fi
    isolated_home=""
}

run_firestaff() {
    HOME="$isolated_home" "$firestaff_cli" "$@"
}

# The F31 package is admitted by Firestaff's native ZIP/CD readers.  This
# regression must not inherit the optional external archive scan facility.
unset FIRESTAFF_ENABLE_EXTERNAL_ARCHIVE_TOOLS

# This remains opt-in because the F31 CD image is licensed game material.
# Do not infer a FM Towns package from a generic CSB root: the scanner must
# authenticate the selected original media itself.
if [ ! -x "$firestaff_cli" ]; then
    echo "SKIP: Firestaff executable is unavailable"
    exit 77
fi
if [ ! -e "$data_dir" ]; then
    echo "SKIP: local CSB FM Towns data is unavailable: $data_dir"
    exit 77
fi
mkdir -p "$scratch_root"
isolated_home=$(mktemp -d "$scratch_root/csb-fmtowns-home.XXXXXX")
trap cleanup_test_artifacts EXIT HUP INT TERM
if [ -f "$data_dir" ]; then
    # The F31 title/game package is consumed directly from this archive.  Do
    # not let a native start, input, or menu route rewrite supplied media.
    media_hash_before=$(firestaff_sha256_file "$data_dir")
else
    media_hash_before=""
fi
if [ "$language" = "ja" ]; then
    edition_arg="--csb-fmtowns-ja"
elif [ "$language" != "en" ]; then
    echo "SKIP: FIRESTAFF_CSB_FMTOWNS_GAME_LANGUAGE must be en or ja"
    exit 77
fi

# F31's AUTOEXEC route owns TITLE.ANM, SWITCHTW and the Game selection before
# CHTWE enters the original MINI.DAT campaign.  The first receipt proves the
# direct CLI route did not fall back to a PC/Amiga title; the second advances
# the real native sequence without injecting a synthetic save or input.
title_output="$(SDL_VIDEODRIVER=dummy run_firestaff \
    --game csb --data-dir "$data_dir" --platform fm-towns $edition_arg --boot-probe \
    --boot-probe-frames 2 --boot-probe-expect-startup-active 1 \
    --boot-probe-expect-runtime-tick-max 0 --duration 0 2>&1)" || {
    printf '%s\n' "$title_output" >&2
    exit 1
}

case "$title_output" in
    *"dataDir="*"$expected_media"*"phase=csb-fmtowns-swoosh"*"startupActive=1"*"startupAnimation=ftl-swoosh"*"levelLoaded=0"*) ;;
    *)
        echo "FAIL: native FM Towns CSB CLI boot did not reach TITLE.ANM" >&2
        printf '%s\n' "$title_output" >&2
        exit 1
        ;;
esac

# The ordinary --game csb route must preserve the F31 source owner when the
# supplied media authenticates a single FM Towns edition.  ReDMCSB ANIM.C
# F2275 runs TITLE.ANM before AUTOEXEC transfers to SWITCHTW; a generic CSB
# bootstrap receipt here would conceal a wrong automatic platform choice.
auto_title_output="$(SDL_VIDEODRIVER=dummy run_firestaff \
    --game csb --data-dir "$data_dir" $edition_arg --boot-probe \
    --boot-probe-frames 2 --boot-probe-expect-startup-active 1 \
    --boot-probe-expect-runtime-tick-max 0 --duration 0 2>&1)" || {
    printf '%s\n' "$auto_title_output" >&2
    exit 1
}
case "$auto_title_output" in
    *"variant=csb-fmtowns-"*"handoff=f31-ftl-swoosh"*"phase=csb-fmtowns-swoosh"*"startupAnimation=ftl-swoosh"*"levelLoaded=0"*) ;;
    *)
        echo "FAIL: automatic CSB platform selection did not retain the original F31 title" >&2
        printf '%s\n' "$auto_title_output" >&2
        exit 1
        ;;
esac

# A selected ZIP's basename is only a locator.  Verify the same unmodified
# retail archive still authenticates when the user has given it a neutral
# local name; edition identity comes from the CUE, CD layout and file hashes.
renamed_archive="$isolated_home/renamed-csb-retail.zip"
if ! ln -s "$data_dir" "$renamed_archive" 2>/dev/null; then
    ln "$data_dir" "$renamed_archive"
fi
renamed_title_output="$(SDL_VIDEODRIVER=dummy run_firestaff \
    --game csb --data-dir "$renamed_archive" --platform fm-towns $edition_arg \
    --boot-probe --boot-probe-frames 2 --boot-probe-expect-startup-active 1 \
    --boot-probe-expect-runtime-tick-max 0 --duration 0 2>&1)" || {
    printf '%s\n' "$renamed_title_output" >&2
    exit 1
}
if ! printf '%s\n' "$renamed_title_output" | grep -Fq \
    "CSB READY: gameId=csb dataDir=$renamed_archive variant=csb-fmtowns-$language" ||
   ! printf '%s\n' "$renamed_title_output" | grep -Fq \
    'phase=csb-fmtowns-swoosh' ||
   ! printf '%s\n' "$renamed_title_output" | grep -Fq \
    'handoff=f31-ftl-swoosh'; then
    echo 'FAIL: explicit renamed CSB FM Towns ZIP did not retain its authentic source owner' >&2
    printf '%s\n' "$renamed_title_output" >&2
    exit 1
fi
echo 'PASS: explicit renamed CSB FM Towns ZIP authenticates from its contents'

switch_output="$(SDL_VIDEODRIVER=dummy run_firestaff \
    --game csb --data-dir "$data_dir" --platform fm-towns $edition_arg --boot-probe \
    --boot-probe-frames 896 --boot-probe-expect-phase csb-fmtowns-switch \
    --boot-probe-expect-startup-active 1 \
    --duration 0 2>&1)" || {
    printf '%s\n' "$switch_output" >&2
    exit 1
}

case "$switch_output" in
    *"phase=csb-fmtowns-switch"*"startupActive=1"*"levelLoaded=0"*"party=-1,-1,-1"*"champions=-1"*) ;;
    *)
        echo "FAIL: native FM Towns CSB CLI mislabeled modal SWITCHTW as a dungeon" >&2
        printf '%s\n' "$switch_output" >&2
        exit 1
        ;;
esac

# Drive the actual 320x200 SWITCHTW Game rectangle and C004 Enter rectangle.
# Only that source path may promote the checksum-verified MINI.DAT state to a
# live dungeon.  The retail seed is HALK at map 4/(22,18), not the map-0
# bootstrap dungeon which used to leak through the CLI receipt.
for mode in v1 v20 v21; do
case "$mode" in v1) expected_mode=0;; v20) expected_mode=1;; v21) expected_mode=2;; esac
runtime_output="$(SDL_VIDEODRIVER=dummy run_firestaff \
    --presentation-mode "$mode" \
    --width 320 --height 200 --scale-mode 4 --game csb --data-dir "$data_dir" --platform fm-towns $edition_arg --debug \
    --boot-probe --boot-probe-frames 1396 \
    --script 'wait896,click:52:110,wait10,click:250:50,wait240' \
    --boot-probe-expect-phase inactive --boot-probe-expect-runtime \
    --boot-probe-expect-level-loaded 1 --boot-probe-expect-map 4 \
    --boot-probe-expect-party 22,18,2 --duration 0 2>&1)" || {
    printf '%s\n' "$runtime_output" >&2
    exit 1
}

case "$runtime_output" in
    *"phase=inactive"*"levelLoaded=1"*"map=4"*"party=22,18,2"*"champions=1"*"csbViewportHash="*) ;;
    *)
        echo "FAIL: native FM Towns CSB CLI did not retain authentic MINI.DAT state" >&2
        printf '%s\n' "$runtime_output" >&2
        exit 1
        ;;
esac

case "$runtime_output" in
    *"presentationMode=$expected_mode "*) ;;
    *)
        printf '%s\n' "$runtime_output" >&2
        exit 1
        ;;
esac
for required_debug_line in \
    'game-debug-capabilities game=csb source=csb-runtime' \
    'player-attack=melee-and-projectile-launch monster-health=melee-only-receipt' \
    'champion-health=source-party-state'; do
    case "$runtime_output" in
        *"$required_debug_line"*) ;;
        *)
            printf '%s\n' "$runtime_output" >&2
            echo 'FAIL: CSB --debug omitted authoritative runtime/health coverage' >&2
            exit 1
            ;;
    esac
done
done

# CHTWE/CHTWJ has now reached the real C03_GAME owner.  Its C28 palette
# replaces the prior SWITCHTW palette before F0807 composes C002/C003 over
# C004.  A raw boot receipt can still pass when that presentation transaction
# regresses: drawing only C004 produces the well-known large red field rather
# than the closed Prison doors.  Capture the actual indexed presentation from
# the user-owned ZIP, without materialising any member, and bind it to the
# executable's authenticated C28 six-bit palette.
entrance_capture_dir=$(mktemp -d "$scratch_root/csb-fmtowns-entrance.XXXXXX")
env FIRESTAFF_AUTOTEST_PRESENTED_SCREENSHOT_DIR="$entrance_capture_dir" \
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy HOME="$isolated_home" \
    "$firestaff_cli" \
    --presentation-mode v1 --width 320 --height 200 \
    --game csb --data-dir "$data_dir" --platform fm-towns $edition_arg \
    --boot-probe --boot-probe-frames 916 \
    --script 'wait896,click:52:110,wait5' --duration 0 >/dev/null 2>&1
python3 - "$entrance_capture_dir" <<'PY'
import pathlib
import struct
import sys

files = list(pathlib.Path(sys.argv[1]).glob("*.bmp"))
if len(files) != 1:
    raise SystemExit("FAIL: expected exactly one CSB FM Towns Entrance frame")
blob = files[0].read_bytes()
if len(blob) < 54 or blob[:2] != b"BM":
    raise SystemExit("FAIL: CSB FM Towns Entrance capture is not a BMP")
offset = struct.unpack_from("<I", blob, 10)[0]
width, height = struct.unpack_from("<Ii", blob, 18)
height = abs(height)
bits = struct.unpack_from("<H", blob, 28)[0]
stride = ((width * bits + 31) // 32) * 4
if width != 320 or height != 200 or bits != 24 or offset + stride * height > len(blob):
    raise SystemExit("FAIL: invalid CSB FM Towns Entrance capture geometry")

# C28_ENTRANCE_CSB from authenticated F31E/F31J GAME.EXP.  BMP samples are
# BGR; six-bit DAC values are expanded by (v << 2) | (v >> 4).
rgb6 = (
    (0, 0, 0), (0x1b, 0x1b, 0x1b), (0x23, 0x23, 0x23),
    (0x23, 0x13, 0x03), (0x33, 0x2b, 0x23), (0x13, 0x0b, 0x0b),
    (0x03, 0x03, 0x23), (0x03, 0x03, 0x2b), (0x23, 0x1b, 0x13),
    (0x3f, 0x03, 0x03), (0x2b, 0x23, 0x1b), (0x1b, 0x13, 0x0b),
    (0x13, 0x13, 0x13), (0x2b, 0x2b, 0x2b), (0x1b, 0x0b, 0x03),
    (0x3f, 0x3f, 0x3f),
)
def expand(v):
    return (v << 2) | (v >> 4)
allowed = {(expand(b), expand(g), expand(r)) for r, g, b in rgb6}
pixels = []
for row in range(height):
    start = offset + row * stride
    pixels.extend(tuple(blob[start + column * 3:start + column * 3 + 3])
                  for column in range(width))
observed = set(pixels)
unexpected = observed - allowed
nonblack = sum(pixel != (0, 0, 0) for pixel in pixels)
red_background = (expand(0x03), expand(0x03), expand(0x3f))
# C28 legitimately uses palette entry 9 for a small title decoration: the
# authenticated source frame has 40 such pixels at x=224..233/y=8..21.
# The regression is C004 rendered as a broad red field, not the mere presence
# of this palette entry.
red_points = [
    (column, row)
    for row in range(height)
    for column in range(width)
    if pixels[row * width + column] == red_background
]
red_background_broad = False
if red_points:
    red_x = [point[0] for point in red_points]
    red_y = [point[1] for point in red_points]
    red_background_broad = (
        len(red_points) > 512 or
        max(red_x) - min(red_x) + 1 > 32 or
        max(red_y) - min(red_y) + 1 > 32
    )
if unexpected or nonblack < 50000 or len(observed) < 10 or red_background_broad:
    raise SystemExit(
        "FAIL: CSB FM Towns Entrance did not present C28 + closed C002/C003 "
        f"(nonblack={nonblack}, colours={len(observed)}, "
        f"unexpected={len(unexpected)}, red_pixels={len(red_points)}, "
        f"red_background_broad={red_background_broad})")
print(f"PASS: CSB FM Towns C28 closed Entrance nonblack={nonblack} colours={len(observed)}")
PY

# The source palette is proved above in Original mode.  Modern and Custom use
# the same authenticated C28/C002/C003 transaction, but take separate host
# presentation paths.  The reported broad-red-door regression could therefore
# survive an Original-only image check.  Capture both modes from the retail
# ZIP and reject a blank or broad red substitute without encoding source art.
for modern_mode in v20 v21; do
    modern_capture_dir="$entrance_capture_dir/$modern_mode"
    mkdir -p "$modern_capture_dir"
    env FIRESTAFF_AUTOTEST_PRESENTED_SCREENSHOT_DIR="$modern_capture_dir" \
        SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy HOME="$isolated_home" \
        "$firestaff_cli" \
        --presentation-mode "$modern_mode" --width 320 --height 200 \
        --game csb --data-dir "$data_dir" --platform fm-towns $edition_arg \
        --boot-probe --boot-probe-frames 916 \
        --script 'wait896,click:52:110,wait5' --duration 0 >/dev/null 2>&1
done
python3 - "$entrance_capture_dir" <<'PY'
import pathlib
import struct
import sys

root = pathlib.Path(sys.argv[1])
red_background = (12, 12, 255)  # BGR expansion of C28 entry 9.
for mode in ("v20", "v21"):
    files = list((root / mode).glob("*.bmp"))
    if len(files) != 1:
        raise SystemExit(f"FAIL: expected one CSB FM Towns {mode} Entrance frame")
    blob = files[0].read_bytes()
    if len(blob) < 54 or blob[:2] != b"BM":
        raise SystemExit(f"FAIL: CSB FM Towns {mode} Entrance capture is not a BMP")
    offset = struct.unpack_from("<I", blob, 10)[0]
    width, signed_height = struct.unpack_from("<Ii", blob, 18)
    height = abs(signed_height)
    bits = struct.unpack_from("<H", blob, 28)[0]
    stride = ((width * bits + 31) // 32) * 4
    # V20/V21 deliberately retain the original 320x200 composition at an
    # integer 2x internal presentation resolution.  The screenshot is of the
    # actual presentation buffer, so requiring 320x200 here would reject the
    # intended Modern/Custom high-resolution path rather than detect a bad
    # aspect ratio or a red C004-only fallback.
    scale = 2
    if (width != 320 * scale or height != 200 * scale or bits != 24 or
            offset + stride * height > len(blob)):
        raise SystemExit(f"FAIL: invalid CSB FM Towns {mode} Entrance geometry")
    pixels = []
    for row in range(height):
        start = offset + row * stride
        pixels.extend(tuple(blob[start + column * 3:start + column * 3 + 3])
                      for column in range(width))
    nonblack = sum(pixel != (0, 0, 0) for pixel in pixels)
    colours = len(set(pixels))
    red_points = [
        (column, row) for row in range(height) for column in range(width)
        if pixels[row * width + column] == red_background
    ]
    broad_red = False
    if red_points:
        xs, ys = zip(*red_points)
        broad_red = (len(red_points) > 512 * scale * scale or
                     max(xs) - min(xs) + 1 > 32 * scale or
                     max(ys) - min(ys) + 1 > 32 * scale)
    if nonblack < 50000 * scale * scale or colours < 10 or broad_red:
        raise SystemExit(
            f"FAIL: CSB FM Towns {mode} Entrance did not retain closed doors "
            f"(nonblack={nonblack}, colours={colours}, red_pixels={len(red_points)}, "
            f"broad_red={broad_red})")
    print(f"PASS: CSB FM Towns {mode} closed Entrance nonblack={nonblack} colours={colours}")
PY
cleanup_entrance_capture

# An explicit F31 save is a distinct C03/F0435 route.  It must not replay
# TITLE.ANM or pass the bytes to the Atari/CSBWin importer merely because the
# launcher was started from a generic --game csb invocation.  Keep this opt-in
# because a save is language-owned and the test may not manufacture one.
if [ -n "$user_save" ]; then
    if [ ! -f "$user_save" ]; then
        echo "FAIL: requested F31 user save is unavailable: $user_save" >&2
        exit 1
    fi
    resume_output="$(SDL_VIDEODRIVER=dummy run_firestaff \
        --game csb --data-dir "$data_dir" --platform fm-towns $edition_arg \
        --save "$user_save" --boot-probe --boot-probe-expect-phase inactive \
        --boot-probe-expect-runtime --boot-probe-expect-startup-active 0 \
        --boot-probe-expect-level-loaded 1 --boot-probe-expect-map 0 \
        --boot-probe-expect-party 13,13,1 --boot-probe-expect-champions 4 \
        --duration 0 2>&1)" || {
        printf '%s\n' "$resume_output" >&2
        exit 1
    }
    case "$resume_output" in
        *"phase=inactive"*"startupActive=0"*"levelLoaded=1"*) ;;
        *)
            echo "FAIL: explicit F31 save did not resume through C03/F0435" >&2
            printf '%s\n' "$resume_output" >&2
            exit 1
            ;;
    esac
    echo "PASS: native CSB FM Towns CLI resumes the selected F0435 save"
fi

# boot-probe intentionally runs the direct launch path, so it cannot prove the
# regular launcher route. Exercise that route separately: --menu retains the
# selected CSB row, and Enter must admit the source-owned F31 TITLE.ANM
# boundary. SWITCHTW/MINI.DAT is a later, separately tested input route.
menu_output="$(FIRESTAFF_FAIL_IF_NO_LAUNCH=1 FIRESTAFF_EXIT_AFTER_LAUNCH=1 \
    SDL_VIDEODRIVER=dummy run_firestaff \
    --menu --game csb --data-dir "$data_dir" --platform fm-towns $edition_arg \
    --script enter,enter,enter --duration 1000 2>&1)" || {
    printf '%s\n' "$menu_output" >&2
    exit 1
}

case "$menu_output" in
    *"CSB READY: gameId=csb"*"dataDir="*"$expected_media"*"variant=csb-fmtowns-$language"*"route=startup"*"handoff=f31-ftl-swoosh"*"handoffHash="*)
        if ! printf '%s\n' "$menu_output" | grep -Eq 'handoffHash=[0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f]'; then
            echo "FAIL: CSB FM Towns start-menu Enter did not publish TITLE.ANM source receipt" >&2
            printf '%s\n' "$menu_output" >&2
            exit 1
        fi
        ;;
    *)
        echo "FAIL: CSB FM Towns start-menu Enter did not request native launch" >&2
        printf '%s\n' "$menu_output" >&2
        exit 1
        ;;
esac

# Exercise the documented per-user data layout without --data-dir or a data
# root environment override. The symlink keeps the licensed archive in place
# while presenting it at the same path a user installs under ~/.firestaff/data.
if [ -f "$data_dir" ]; then
    default_home="$isolated_home/default-data-home"
    default_data_root="$default_home/.firestaff/data"
    default_csb_dir="$default_data_root/csb"
    default_archive="$default_csb_dir/$(basename "$data_dir")"
    default_log="$isolated_home/default-data-menu.log"
    mkdir -p "$default_csb_dir"
    if ! ln -s "$data_dir" "$default_archive" 2>/dev/null; then
        # Windows runners may not allow creating symlinks; a same-volume hard
        # link still exposes the untouched original archive without copying it.
        ln "$data_dir" "$default_archive"
    fi
    (
        unset FIRESTAFF_DATA FIRESTAFF_ORIGINALS_DIR
        HOME="$default_home" XDG_CONFIG_HOME="$default_home/.config" \
        APPDATA="$default_home" FIRESTAFF_CONFIG_PATH="$default_home/config.toml" \
        FIRESTAFF_FAIL_IF_NO_LAUNCH=1 FIRESTAFF_EXIT_AFTER_LAUNCH=1 \
        SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
            --menu --game csb $edition_arg --debug \
            --script enter,enter,enter --duration 1000
    ) >"$default_log" 2>&1 || {
        cat "$default_log" >&2
        exit 1
    }
    if ! grep -Fq "CSB READY: gameId=csb dataDir=$default_archive" "$default_log" ||
       ! grep -Fq "variant=csb-fmtowns-$language" "$default_log" ||
       ! grep -Fq 'route=startup handoff=f31-ftl-swoosh handoffHash=' "$default_log" ||
       ! grep -Eq 'handoffHash=[0-9a-f]{8}' "$default_log"; then
        echo 'FAIL: CSB M12 did not discover and launch authentic FM Towns data from ~/.firestaff/data/csb without --data-dir' >&2
        cat "$default_log" >&2
        exit 1
    fi
    case "$data_dir" in
        *FM-Towns_JA-EN*.zip)
            python3 - "$default_log" "$(basename "$default_archive")" <<'PY'
import re
import sys

log_path, archive_name = sys.argv[1:]
progress = []
with open(log_path, encoding="utf-8", errors="replace") as stream:
    for line in stream:
        match = re.search(
            r"scan elapsed-ms=\d+(?: delta-ms=\d+)? progress=(\d+)% game=csb "
            r"(?:game-label=\"[^\"]*\" )?"
            r"task=(?:authenticating ZIP candidate|"
            r"authenticating CSB FM Towns image) "
            r"(?:task-label=\"[^\"]*\" )?path=(.*)$", line.rstrip())
        if match and "/csb/" in match.group(2) and match.group(2).endswith(archive_name):
            progress.append(int(match.group(1)))
if len(set(progress)) < 2 or progress[-1] <= progress[0]:
    raise SystemExit(
        "FAIL: authentic CSB FM Towns ZIP admission did not advance the menu scan bar"
        f" (progress samples: {progress})")
if any(after < before for before, after in zip(progress, progress[1:])):
    raise SystemExit(
        "FAIL: CSB FM Towns ZIP scan progress moved backward"
        f" (progress samples: {progress})")
print("PASS: authentic CSB FM Towns ZIP extraction advanced the M12 scan progress")
PY
            ;;
    esac
    echo 'PASS: CSB start menu discovers authentic FM Towns data from ~/.firestaff/data/csb without --data-dir'

    # Follow the same per-user discovery path through the normal M12 title,
    # entrance and MINI.DAT handoff. The separate explicit --data-dir route
    # below already checks these source-owned transitions; this proves the
    # discovered default path remains attached after the menu launches CSB.
    default_runtime_probe="$isolated_home/default-data-runtime.json"
    default_runtime_log="$isolated_home/default-data-runtime.log"
    (
        unset FIRESTAFF_DATA FIRESTAFF_ORIGINALS_DIR
        HOME="$default_home" XDG_CONFIG_HOME="$default_home/.config" \
        APPDATA="$default_home" FIRESTAFF_CONFIG_PATH="$default_home/config.toml" \
        FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
        FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$default_runtime_probe" \
        SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
            --width 320 --height 200 --menu --game csb --platform fm-towns $edition_arg \
            --script 'enter,enter,enter,wait896,click:52:110,wait10,click:250:50,wait240' \
            --duration 30000
    ) >"$default_runtime_log" 2>&1 || {
        cat "$default_runtime_log" >&2
        exit 1
    }
    if ! grep -Fq "CSB READY: gameId=csb dataDir=$default_archive" "$default_runtime_log" ||
       ! grep -Fq "variant=csb-fmtowns-$language" "$default_runtime_log" ||
       ! grep -Fq 'handoff=f31-ftl-swoosh' "$default_runtime_log"; then
        echo 'FAIL: CSB default-data M12 route did not retain the discovered FM Towns edition through launch' >&2
        cat "$default_runtime_log" >&2
        exit 1
    fi
    python3 - "$default_runtime_probe" <<'PY'
import json
import sys

with open(sys.argv[1], encoding="utf-8") as probe_file:
    probe = json.load(probe_file)
startup = probe["startup"]
party = probe["party"]
if (probe["launchedEver"] != 1 or probe["sourceId"] != "csb" or
        startup["phase"] != "inactive" or startup["startupActive"] != 0 or
        startup["levelLoaded"] != 1 or probe.get("csbViewportHash", 0) == 0 or
        (party["mapIndex"], party["mapX"], party["mapY"],
         party["direction"], party["championCount"]) != (4, 22, 18, 2, 1)):
    raise SystemExit(
        f"FAIL: default-data CSB FM Towns menu did not reach the original MINI.DAT party: {probe}")
PY
    echo "PASS: CSB FM Towns $language M12 route discovers ~/.firestaff/data/csb and reaches the authentic MINI.DAT party"
else
    echo 'SKIP: per-user CSB data-root route requires an archive file'
fi

# Exercise the visible mouse-only card flow as well as the keyboard script.
# CSB's catalogue lists FM Towns before Amiga and Atari, so the first platform
# card is the authenticated F31 package.  This proves that an explicit F31J
# request survives game card -> FM Towns card -> Original card navigation;
# no keyboard token chooses the platform or presentation here.
mouse_output="$(FIRESTAFF_FAIL_IF_NO_LAUNCH=1 FIRESTAFF_EXIT_AFTER_LAUNCH=1 \
    SDL_VIDEODRIVER=dummy run_firestaff \
    --width 1920 --height 1080 --menu --game csb --data-dir "$data_dir" --platform fm-towns $edition_arg \
    --script 'click:1000:200,click:400:400,click:300:400' --duration 2000 2>&1)" || {
    printf '%s\n' "$mouse_output" >&2
    exit 1
}
case "$mouse_output" in
    *"CSB READY: gameId=csb"*"dataDir="*"$expected_media"*"variant=csb-fmtowns-$language"*"route=startup"*"handoff=f31-ftl-swoosh"*) ;;
    *)
        echo "FAIL: CSB FM Towns mouse card flow did not preserve the selected native edition" >&2
        printf '%s\n' "$mouse_output" >&2
        exit 1
        ;;
esac

# Join the normal M12 launcher route to the authenticated F31 startup chain.
# The scripted Enter inputs launch the selected game; after the source-owned
# TITLE.ANM interval, the SWITCHTW Game and C004 Prison rectangles enter the
# original MINI.DAT campaign. The expected first party is loaded from that
# real bootstrap member, not from a generated save or test fixture.
runtime_probe="$isolated_home/m12-runtime.json"
menu_runtime_output="$(FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
    FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$runtime_probe" \
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy run_firestaff \
    --width 320 --height 200 --menu --game csb --data-dir "$data_dir" \
    --platform fm-towns $edition_arg \
    --script 'enter,enter,enter,wait896,click:52:110,wait10,click:250:50,wait240' \
    --duration 30000 2>&1)" || {
    printf '%s\n' "$menu_runtime_output" >&2
    exit 1
}
case "$menu_runtime_output" in
    *"variant=csb-fmtowns-$language"*"route=startup"*"handoff=f31-ftl-swoosh"*) ;;
    *)
        echo "FAIL: CSB FM Towns M12 route did not reach the authentic MINI.DAT runtime" >&2
        printf '%s\n' "$menu_runtime_output" >&2
        exit 1
        ;;
esac
python3 - "$runtime_probe" <<'PY'
import json
import sys

with open(sys.argv[1], encoding="utf-8") as probe_file:
    probe = json.load(probe_file)
startup = probe["startup"]
party = probe["party"]
if (probe["launchedEver"] != 1 or probe["sourceId"] != "csb" or
        startup["phase"] != "inactive" or startup["startupActive"] != 0 or
        startup["levelLoaded"] != 1 or
        probe.get("csbViewportHash", 0) == 0 or
        (party["mapIndex"], party["mapX"], party["mapY"],
         party["direction"], party["championCount"]) != (4, 22, 18, 2, 1)):
    raise SystemExit(f"FAIL: CSB FM Towns M12 did not reach the original MINI.DAT party: {probe}")
PY
echo "PASS: CSB FM Towns $language M12 route reached the authentic MINI.DAT party"

# Repeat the full M12 -> TITLE.ANM -> SWITCHTW -> C004 route in a large FIT
# window. Script clicks are SDL logical-window coordinates; after FIT, the
# source C004 Enter zone (x=270,y=50) is at (1554,270) in a 1920x1080 window.
# The earlier x=1365 point maps to source x=234 and misses C407's x=244..298
# zone, leaving startup waiting correctly for another command.
scaled_runtime_probe="$isolated_home/m12-runtime-1920x1080.json"
scaled_menu_runtime_output="$(FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
    FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$scaled_runtime_probe" \
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy run_firestaff \
    --width 1920 --height 1080 --scale-mode 4 --menu --game csb \
    --data-dir "$data_dir" --platform fm-towns $edition_arg \
    --script 'enter,enter,enter,wait896,click:474:594,wait10,click:1554:270,wait240' \
    --duration 30000 2>&1)" || {
    printf '%s\n' "$scaled_menu_runtime_output" >&2
    exit 1
}
python3 - "$scaled_runtime_probe" <<'PY'
import json
import sys

with open(sys.argv[1], encoding="utf-8") as probe_file:
    probe = json.load(probe_file)
startup = probe["startup"]
party = probe["party"]
if (probe["launchedEver"] != 1 or probe["sourceId"] != "csb" or
        startup["phase"] != "inactive" or startup["startupActive"] != 0 or
        startup["levelLoaded"] != 1 or
        probe.get("csbViewportHash", 0) == 0 or
        (party["mapIndex"], party["mapX"], party["mapY"],
         party["direction"], party["championCount"]) != (4, 22, 18, 2, 1)):
    raise SystemExit(f"FAIL: scaled CSB FM Towns M12 did not reach the original MINI.DAT party: {probe}")
PY
echo "PASS: CSB FM Towns $language M12 FIT route maps the original C004 Enter button in a 1920x1080 window"

# The scanner can select a loose required file directly. Preserve the
# authenticated F31 owner when --data-dir names GRAPHICS.DAT or DUNGEON.DAT,
# including both language-private trees. This exercises the visible M12
# launch handoff, not only the direct boot API.
if [ "$language" = "ja" ]; then
    loose_selected_dir="$loose_data_root/CJDATA"
else
    loose_selected_dir="$loose_data_root/CDATA"
fi
for loose_selected_name in GRAPHICS.DAT DUNGEON.DAT; do
    loose_selected_file="$loose_selected_dir/$loose_selected_name"
    if [ ! -f "$loose_selected_file" ]; then
        continue
    fi
    loose_menu_output="$(FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
        FIRESTAFF_EXIT_AFTER_LAUNCH=1 SDL_VIDEODRIVER=dummy \
        SDL_AUDIODRIVER=dummy run_firestaff \
        --menu --game csb --data-dir "$loose_selected_file" \
        --platform fm-towns $edition_arg --debug \
        --script enter,enter,enter --duration 1000 2>&1)" || {
        printf '%s\n' "$loose_menu_output" >&2
        echo "FAIL: CSB FM Towns M12 rejected selected loose $loose_selected_name" >&2
        exit 1
    }
    case "$loose_menu_output" in
        *"variant=csb-fmtowns-$language"*"handoff=f31-ftl-swoosh"*"phase=csb-fmtowns-swoosh"*"animation=ftl-swoosh"*) ;;
        *)
            echo "FAIL: CSB FM Towns M12 lost the selected loose $loose_selected_name owner" >&2
            printf '%s\n' "$loose_menu_output" >&2
            exit 1
            ;;
    esac
    echo "PASS: CSB FM Towns $language M12 launches from selected loose $loose_selected_name"

    loose_cli_output="$(FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
        SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy run_firestaff \
        --game csb --data-dir "$loose_selected_file" \
        --platform fm-towns $edition_arg --boot-probe \
        --boot-probe-frames 2 --boot-probe-expect-startup-active 1 \
        --boot-probe-expect-runtime-tick-max 0 --duration 0 2>&1)" || {
        printf '%s\n' "$loose_cli_output" >&2
        echo "FAIL: CSB FM Towns CLI rejected selected loose $loose_selected_name" >&2
        exit 1
    }
    case "$loose_cli_output" in
        *"variant=csb-fmtowns-$language"*"phase=csb-fmtowns-swoosh"*"startupAnimation=ftl-swoosh"*) ;;
        *)
            echo "FAIL: CSB FM Towns CLI lost the selected loose $loose_selected_name owner" >&2
            printf '%s\n' "$loose_cli_output" >&2
            exit 1
            ;;
    esac
    echo "PASS: CSB FM Towns $language CLI launches from selected loose $loose_selected_name"
done

# Also exercise scanner selection when the loose image places authenticated
# GRAPHICS.DAT/DUNGEON.DAT directly at disc root. The real media remains in
# its original directory; this temporary view is made only of symlinks.
if [ -d "$loose_data_root" ] && [ -d "$loose_selected_dir" ]; then
    root_selected_fixture=$(mktemp -d "$scratch_root/csb-fmtowns-root-file.XXXXXX")
    for loose_entry in "$loose_data_root"/*; do
        [ -e "$loose_entry" ] || continue
        ln -s "$loose_entry" "$root_selected_fixture/$(basename "$loose_entry")"
    done
    for loose_selected_name in GRAPHICS.DAT DUNGEON.DAT; do
        loose_selected_file="$loose_selected_dir/$loose_selected_name"
        [ -f "$loose_selected_file" ] || continue
        rm -f "$root_selected_fixture/$loose_selected_name"
        ln -s "$loose_selected_file" "$root_selected_fixture/$loose_selected_name"
        root_file_output="$(FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
            SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy run_firestaff \
            --game csb --data-dir "$root_selected_fixture/$loose_selected_name" \
            --platform fm-towns $edition_arg --boot-probe \
            --boot-probe-frames 2 --boot-probe-expect-startup-active 1 \
            --boot-probe-expect-runtime-tick-max 0 --duration 0 2>&1)" || {
            printf '%s\n' "$root_file_output" >&2
            echo "FAIL: CSB FM Towns CLI rejected disc-root $loose_selected_name" >&2
            exit 1
        }
        case "$root_file_output" in
            *"variant=csb-fmtowns-$language"*"phase=csb-fmtowns-swoosh"*"startupAnimation=ftl-swoosh"*) ;;
            *)
                echo "FAIL: CSB FM Towns CLI lost disc-root $loose_selected_name owner" >&2
                printf '%s\n' "$root_file_output" >&2
                exit 1
                ;;
        esac
        echo "PASS: CSB FM Towns CLI launches from disc-root $loose_selected_name"
        rm -f "$root_selected_fixture/$loose_selected_name"
    done
    find "$root_selected_fixture" -depth -delete
    root_selected_fixture=""
fi

if [ -n "$user_save" ]; then
    menu_resume_probe="$isolated_home/menu-resume-runtime.json"
    menu_resume_output="$(FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
        FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$menu_resume_probe" \
        SDL_VIDEODRIVER=dummy run_firestaff \
        --menu --game csb --data-dir "$data_dir" --platform fm-towns $edition_arg \
        --save "$user_save" --script enter,enter,enter --duration 3000 2>&1)" || {
        printf '%s\n' "$menu_resume_output" >&2
        exit 1
    }
    case "$menu_resume_output" in
        *"CSB READY: gameId=csb"*"variant=csb-fmtowns-$language"*"route=f0435-resume"*"handoff=f31-f0435-resume"*"handoffHash="*)
            if ! printf '%s\n' "$menu_resume_output" | grep -Eq 'handoffHash=[0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f]'; then
                echo "FAIL: start-menu resume did not publish its F0435 source receipt" >&2
                printf '%s\n' "$menu_resume_output" >&2
                exit 1
            fi
            ;;
        *)
            echo "FAIL: start-menu launch dropped the explicit F31 save" >&2
            printf '%s\n' "$menu_resume_output" >&2
            exit 1
            ;;
    esac
    python3 - "$menu_resume_probe" <<'PY'
import json
import sys

with open(sys.argv[1], encoding="utf-8") as stream:
    probe = json.load(stream)
startup = probe.get("startup", {})
party = probe.get("party", {})
actual = (
    probe.get("launchedEver"), probe.get("sourceId"),
    startup.get("phase"), startup.get("startupActive"),
    startup.get("levelLoaded"), party.get("mapIndex"),
    party.get("mapX"), party.get("mapY"), party.get("direction"),
    party.get("championCount"),
)
expected = (1, "csb", "inactive", 0, 1, 0, 13, 13, 1, 4)
if actual != expected:
    raise SystemExit(
        f"FAIL: CSB FM Towns start-menu resume runtime state {actual!r}; "
        f"expected {expected!r}"
    )
PY
    echo "PASS: CSB FM Towns start menu resumes the selected F0435 save into its authenticated party state"
fi

if [ -n "$media_hash_before" ] && [ "$media_hash_before" != "$(firestaff_sha256_file "$data_dir")" ]; then
    echo "FAIL: native FM Towns routes modified supplied game media" >&2
    exit 1
fi

echo "PASS: native CSB FM Towns CLI title, MINI.DAT initial party state, and start-menu launch"
