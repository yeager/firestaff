#!/bin/sh
# Keep pasted macOS rich-text commands and conventional --option=value
# invocations on the same parser path as --game <id>. Reject missing option
# values before they can consume another switch, and guard the ordinary
# no-game app start against accidentally entering a DM1 direct launch.

set -eu

firestaff_bin=${FIRESTAFF_BIN:?FIRESTAFF_BIN must name the firestaff executable}

check_form() {
    output=$("$firestaff_bin" "$@" 2>&1) || {
        printf '%s\n' "$output" >&2
        exit 1
    }
    case "$output" in
        'Firestaff v'*) ;;
        *)
            printf 'fail: game option form was not accepted:' >&2
            printf ' %s' "$@" >&2
            printf '\n%s\n' "$output" >&2
            exit 1
            ;;
    esac
}

check_form --game dm1 --version
check_form --game=dm1 --version
check_form --game dm1 --platform st --version
check_form --game dm1 --platform fm_towns --version
check_form '—game' dm1 --version
check_form '–game=dm1' --version
check_form --width 1 --height 4096 --version
check_form --duration -1 --version
check_form --duration 0 --version
check_form --boot-probe-frames 0 --version
check_form --data-dir -relative-data --version
check_form --script -script-sequence --version

help_stderr=$(mktemp)
help_output=$("$firestaff_bin" --help 2>"$help_stderr")
if [ -s "$help_stderr" ]; then
    printf 'fail: --help wrote diagnostics to stderr\n' >&2
    rm -f "$help_stderr"
    exit 1
fi
rm -f "$help_stderr"
case "$help_output" in
    *'--game <dm1|csb|dm2|nexus|theron>'*'--help-dev'*) ;;
    *) printf 'fail: --help omitted common launcher options\n%s\n' "$help_output" >&2; exit 1 ;;
esac
case "$help_output" in
    *'--boot-probe-expect-phase'*) printf 'fail: --help includes developer-only probe options\n' >&2; exit 1 ;;
esac
dev_help=$("$firestaff_bin" --help-dev)
case "$dev_help" in
    *'--boot-probe-expect-phase'*) ;;
    *) printf 'fail: --help-dev omitted probe options\n%s\n' "$dev_help" >&2; exit 1 ;;
esac
version_stderr=$(mktemp)
version_output=$("$firestaff_bin" --version 2>"$version_stderr")
if [ -s "$version_stderr" ]; then
    printf 'fail: --version wrote output to stderr\n' >&2
    rm -f "$version_stderr"
    exit 1
fi
rm -f "$version_stderr"
case "$version_output" in 'Firestaff v'*) ;; *) printf 'fail: --version omitted version on stdout\n%s\n' "$version_output" >&2; exit 1 ;; esac

check_default_startup_stays_in_menu() {
    repo_root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
    scratch_root="$repo_root/.codex-scratch"
    mkdir -p "$scratch_root"
    scratch=$(mktemp -d "$scratch_root/default-startup.XXXXXX") || exit 1
    mkdir -p "$scratch/data"
    set +e
    output=$(HOME="$scratch" \
        FIRESTAFF_CONFIG_PATH="$scratch/startup-menu.toml" \
        FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
        FIRESTAFF_SKIP_INTRO=1 \
        SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
        "$firestaff_bin" --verbose --debug --width 1200 --height 800 \
        --duration 0 --data-dir "$scratch/data" 2>&1)
    status=$?
    set -e
    if [ "$status" -ne 1 ]; then
        printf 'fail: starting without --game should stay in the menu (expected the no-launch exit, got status %s)\n%s\n' \
            "$status" "$output" >&2
        rm -rf "$scratch"
        exit 1
    fi
    case "$output" in
        *'startup game=none mode=menu'*) ;;
        *)
            printf 'fail: no-game startup did not select the launcher menu\n%s\n' "$output" >&2
            rm -rf "$scratch"
            exit 1
            ;;
    esac
    if ! printf '%s\n' "$output" | grep -Fq \
        'renderer ready video-driver=dummy window=1200x800' ||
       ! printf '%s\n' "$output" | grep -Fq 'window-mode=windowed'; then
        printf 'fail: explicit --width/--height did not produce the requested windowed launcher geometry\n%s\n' "$output" >&2
        rm -rf "$scratch"
        exit 1
    fi
    case "$output" in
        *'launch phase=game-handoff'*)
            printf 'fail: no-game startup entered a game handoff\n%s\n' "$output" >&2
            rm -rf "$scratch"
            exit 1
            ;;
    esac
    case "$output" in
        *'launch smoke failed: no launch reached before exit'*) ;;
        *)
            printf 'fail: no-game startup did not reach the expected menu-only exit\n%s\n' "$output" >&2
            rm -rf "$scratch"
            exit 1
            ;;
    esac
    rm -rf "$scratch"
}

check_default_startup_stays_in_menu

check_invalid_integer_value() {
    option=$1
    value=$2
    diagnostic=$3
    output=$("$firestaff_bin" "$option" "$value" --version 2>&1) && {
        printf 'fail: invalid %s value was accepted: %s\n%s\n' "$option" "$value" "$output" >&2
        exit 1
    }
    case "$output" in
        *"$diagnostic"*) ;;
        *)
            printf 'fail: invalid %s value did not produce the expected diagnostic: %s\n%s\n' "$option" "$value" "$output" >&2
            exit 1
            ;;
    esac
}

check_missing_integer_option() {
    option=$1
    diagnostic=$2
    output=$("$firestaff_bin" "$option" --version 2>&1) && {
        printf 'fail: missing %s value was accepted\n%s\n' "$option" "$output" >&2
        exit 1
    }
    case "$output" in
        *"$diagnostic"*) ;;
        *)
            printf 'fail: missing %s value did not produce the expected diagnostic\n%s\n' "$option" "$output" >&2
            exit 1
            ;;
    esac
}

for value in '' abc 1.5 2147483648; do
    check_invalid_integer_value --duration "$value" '--duration must be an integer'
    check_invalid_integer_value --boot-probe-frames "$value" '--boot-probe-frames must be an integer'
done
check_invalid_integer_value --duration -2 '--duration must be an integer'
check_invalid_integer_value --boot-probe-frames -1 '--boot-probe-frames must be an integer'
check_missing_integer_option --duration '--duration requires an integer'
check_missing_integer_option --boot-probe-frames '--boot-probe-frames requires an integer'

for option in \
    --boot-probe-expect-champions \
    --boot-probe-expect-level-loaded \
    --boot-probe-expect-map \
    --boot-probe-expect-runtime-tick-min \
    --boot-probe-expect-runtime-tick-max \
    --boot-probe-expect-startup-active \
    --boot-probe-expect-startup-frame-min \
    --boot-probe-expect-startup-frame-max \
    --boot-probe-expect-startup-animation-active \
    --boot-probe-expect-title-frame-min \
    --boot-probe-expect-title-frame-max \
    --boot-probe-expect-title-frame-boundary \
    --boot-probe-expect-title-ready \
    --ra-hardcore; do
    case "$option" in
        --boot-probe-expect-level-loaded|--boot-probe-expect-startup-active|\
        --boot-probe-expect-startup-animation-active|\
        --boot-probe-expect-title-ready|--ra-hardcore)
            check_invalid_integer_value "$option" 2 'requires an integer from 0 through 1'
            check_invalid_integer_value "$option" abc 'requires an integer from 0 through 1'
            check_form "$option" 1 --version
            ;;
        *)
            check_invalid_integer_value "$option" abc 'requires an integer from 0 through'
            check_invalid_integer_value "$option" 2147483648 'requires an integer from 0 through'
            ;;
    esac
    check_missing_integer_option "$option" 'requires an integer from 0 through'
done
check_invalid_integer_value --boot-probe-expect-champions -1 'requires an integer from 0 through'
check_invalid_integer_value --boot-probe-expect-map -1 'requires an integer from 0 through'
check_invalid_integer_value --duration --version '--duration requires an integer'
check_invalid_integer_value --boot-probe-frames --version '--boot-probe-frames requires an integer'

check_invalid_game() {
    output=$("$firestaff_bin" "$@" --version 2>&1) && {
        printf 'fail: invalid --game value was accepted:' >&2
        printf ' %s' "$@" >&2
        printf '\n%s\n' "$output" >&2
        exit 1
    }
    case "$output" in
        *'--game requires dm1, csb, dm2, nexus, or theron'*) ;;
        *)
            printf 'fail: invalid --game value did not produce the documented diagnostic:' >&2
            printf ' %s' "$@" >&2
            printf '\n%s\n' "$output" >&2
            exit 1
            ;;
    esac
}

check_invalid_game --game nonsense
check_invalid_game --game=unknown
check_invalid_game --game --version

check_invalid_platform() {
    platform=$1
    output=$("$firestaff_bin" --game dm1 --platform "$platform" --version 2>&1) && {
        printf 'fail: invalid --platform value was accepted: %s\n%s\n' \
            "$platform" "$output" >&2
        exit 1
    }
    case "$output" in
        *'firestaff: --platform must be auto, pc (dos), amiga, atari-st (atari, st), fm-towns (fmtowns, fm_towns), mac, pce (pc-engine), saturn, or apple-iigs (iigs)'*) ;;
        *)
            printf 'fail: invalid --platform value did not produce the documented diagnostic: %s\n%s\n' \
                "$platform" "$output" >&2
            exit 1
            ;;
    esac
}

check_invalid_platform unknown

check_missing_value() {
    option=$1
    diagnostic=$2
    output=$("$firestaff_bin" "$option" 2>&1) && {
        printf 'fail: missing %s value was accepted\n%s\n' "$option" "$output" >&2
        exit 1
    }
    case "$output" in
        *"$diagnostic"*) ;;
        *)
            printf 'fail: missing %s value did not produce the documented diagnostic\n%s\n' \
                "$option" "$output" >&2
            exit 1
            ;;
    esac
}

check_missing_value --game '--game requires dm1, csb, dm2, nexus, or theron'
check_missing_value --platform '--platform requires a value:'

check_missing_value_before_option() {
    option=$1
    output=$("$firestaff_bin" "$option" --debug --version 2>&1) && {
        printf 'fail: %s consumed --debug as its value\n%s\n' "$option" "$output" >&2
        exit 1
    }
    case "$output" in
        *"$option requires a value"*) ;;
        *)
            printf 'fail: %s did not reject a following option as a missing value\n%s\n' \
                "$option" "$output" >&2
            exit 1
            ;;
    esac
}

check_missing_value_before_option --script
check_missing_value_before_option --platform
check_missing_value_before_option --data-dir
check_missing_value_before_option --theron-native
check_missing_value_before_option --save
check_missing_value_before_option --boot-probe-expect-startup-animation

for scale in 0 1 2 3 4 5 1x 2x 3x 4x fit stretch; do
    check_form --scale-mode "$scale" --version
done

check_invalid_scale() {
    scale=$1
    output=$("$firestaff_bin" --scale-mode "$scale" --version 2>&1) && {
        printf 'fail: invalid scale mode was accepted: %s\n%s\n' "$scale" "$output" >&2
        exit 1
    }
    case "$output" in
        *'--scale-mode must be 0..5'*) ;;
        *)
            printf 'fail: invalid scale mode did not produce the documented diagnostic: %s\n%s\n' "$scale" "$output" >&2
            exit 1
            ;;
    esac
}

check_invalid_scale ''
check_invalid_scale abc
check_invalid_scale 6
check_invalid_scale -1
check_invalid_scale 2X
check_invalid_scale +2
check_invalid_scale ' 2'
check_invalid_scale '2 '

check_invalid_dimension() {
    option=$1
    value=$2
    output=$("$firestaff_bin" "$option" "$value" --version 2>&1) && {
        printf 'fail: invalid %s was accepted: %s\n%s\n' "$option" "$value" "$output" >&2
        exit 1
    }
    case "$output" in
        *"$option must be an integer from 1 through $limit"*) ;;
        *)
            printf 'fail: invalid %s did not produce the documented diagnostic: %s\n%s\n' "$option" "$value" "$output" >&2
            exit 1
            ;;
    esac
}

check_missing_dimension() {
    option=$1
    output=$("$firestaff_bin" "$option" --version 2>&1) && {
        printf 'fail: missing %s value was accepted\n%s\n' "$option" "$output" >&2
        exit 1
    }
    case "$output" in
        *"$option must be an integer from 1 through $limit"*) ;;
        *)
            printf 'fail: missing %s value did not produce the documented diagnostic\n%s\n' "$option" "$output" >&2
            exit 1
            ;;
    esac
}

for option in --width --height; do
    # Ultra-wide windows may be 8192 pixels wide, but only 4096 high.
    limit=4096
    [ "$option" = --width ] && limit=8192
    for dimension in '' abc 0 -1 "$((limit + 1))" 2147483648 ' 960' '960x'; do
        check_invalid_dimension "$option" "$dimension"
    done
    check_missing_dimension "$option"
done

printf '%s\n' 'test_firestaff_cli_game_option_forms: PASS'
