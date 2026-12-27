#!/bin/sh
set -eu

firestaff_cli=${1:?Firestaff executable is required}
script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
mac_archive=${FIRESTAFF_DM2_MAC_ARCHIVE:-"$HOME/.firestaff/data/dm2/Dungeon-Master-II-Skullkeep_Mac_EN (1).zip"}
mac_diagnostics_source=$mac_archive
towns_archive=${FIRESTAFF_DM2_FMTOWNS_ARCHIVE:-"$HOME/.firestaff/data/dm2/Dungeon-Master-II-Skullkeep_FM-Towns_JA.zip"}
dos_archive=${FIRESTAFF_DM2_DOS_ARCHIVE:-"$HOME/.firestaff/data/dm2/Dungeon-Master-II-Skullkeep_DOS_EN.zip"}
amiga_archive=${FIRESTAFF_DM2_AMIGA_ARCHIVE:-"$HOME/.firestaff/data/dm2/Dungeon-Master-II-Skullkeep_Amiga_EN.zip"}
dm1_towns_archive=${FIRESTAFF_DM1_FMTOWNS_ARCHIVE:-"$HOME/.firestaff/data/dm1/Dungeon-Master_FM-Towns_JA-EN.zip"}
dm1_pc_archive=${FIRESTAFF_DM1_PC_ARCHIVE:-"$HOME/.firestaff/data/dm1/Dungeon-Master_DOS_EN.zip"}
dm1_pc98_archive=${FIRESTAFF_DM1_PC98_ARCHIVE:-"$HOME/.firestaff/data/dm1/Dungeon-Master_PC-98_EN.zip"}
csb_towns_archive=${FIRESTAFF_CSB_FMTOWNS_ARCHIVE:-"$HOME/.firestaff/data/csb/Dungeon-Master-Chaos-Strikes-Back-Expansion-Set-1_FM-Towns_JA-EN.zip"}
csb_amiga_archive=${FIRESTAFF_CSB_AMIGA_ARCHIVE:-"$HOME/.firestaff/data/csb/Dungeon-Master-Chaos-Strikes-Back---Expansion-Set-1_Amiga_EN.zip"}
csb_atari_archive=${FIRESTAFF_CSB_ATARI_ARCHIVE:-"$HOME/.firestaff/data/csb/chaos_strikes_back_ftl.zip"}
csb_towns_loose_root=${FIRESTAFF_CSB_FMTOWNS_LOOSE_ROOT:-"$HOME/.firestaff/data/csb/fmtowns_iso"}
csb_amiga33_loose_root=${FIRESTAFF_CSB_AMIGA33_LOOSE_ROOT:-"$HOME/.firestaff/data/csb/amiga33-original"}
nexus_iso=${FIRESTAFF_NEXUS_ISO:-"$HOME/.firestaff/data/nexus/Dungeon Master Nexus (English).iso"}
nexus_cue=${FIRESTAFF_NEXUS_CUE:-"$HOME/.firestaff/data/nexus/Dungeon Master Nexus (Japan).cue"}
theron_track02=${FIRESTAFF_THERON_TRACK02:-"$HOME/.firestaff/data/theron/TQUS02.bin"}

is_media_source() {
    [ -f "$1" ] || [ -d "$1" ]
}

# A retail Macintosh installation can be present as the original StuffIt
# archive plus its already extracted, authentic DMFiles tree.  The archive
# reader does not accept .sit directly, so use the extracted originals for
# this source-selection diagnostic when the optional ZIP is absent.
if [ "${FIRESTAFF_DM2_MAC_ARCHIVE+x}" != x ] &&
   ! is_media_source "$mac_diagnostics_source"; then
    extracted_mac="$HOME/.firestaff/data/dm2/mac-en/Dungeon Master II/DMFiles"
    if [ -f "$extracted_mac/Graphics.dat" ] &&
       [ -f "$extracted_mac/Dungeon.dat" ] &&
       [ -f "$extracted_mac/Title.MooV" ]; then
        mac_diagnostics_source=$extracted_mac
    fi
fi

if [ ! -x "$firestaff_cli" ] || [ ! -f "$towns_archive" ]; then
    echo "SKIP: Firestaff executable and original DM2 FM Towns archive are required"
    exit 77
fi

if is_media_source "$mac_diagnostics_source"; then
    mac_debug=$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
        --game dm2 --platform auto --data-dir "$mac_diagnostics_source" \
        --debug --boot-probe --boot-probe-frames 0 2>&1) || {
        printf '%s\n' "$mac_debug" >&2
        exit 1
    }
    if ! printf '%s\n' "$mac_debug" | \
            grep -F 'task=search root' | grep -F "path=$mac_diagnostics_source" >/dev/null; then
        echo "FAIL: Mac debug trace omitted the searched archive path on its task record" >&2
        exit 1
    fi
    case "$mac_debug" in
        *"candidate-file=GRAPHICS.DAT"*) ;;
        *) echo "FAIL: Mac debug trace omitted the catalogued graphics candidate" >&2; exit 1 ;;
    esac
    case "$mac_debug" in
        *"launch phase=game-handoff mode=direct game=dm2 platform=Macintosh edition=mac-en-retail source="*) ;;
        *) echo "FAIL: Mac debug trace omitted the selected edition" >&2; exit 1 ;;
    esac
    echo 'PASS: DM2 Macintosh English direct CLI identifies the authentic retail source'
else
    echo 'SKIP: DM2 Macintosh debug diagnostics (authentic Mac archive unavailable)'
fi

towns_verbose=$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
    --game dm2 --platform auto --data-dir "$towns_archive" \
    --verbose --boot-probe --boot-probe-frames 0 2>&1) || {
    printf '%s\n' "$towns_verbose" >&2
    exit 1
}
case "$towns_verbose" in
    *"selected game=dm2 platform=FM Towns edition=fmtowns-ja source="*) ;;
    *) echo "FAIL: FM Towns verbose trace omitted selected edition" >&2; exit 1 ;;
esac
case "$towns_verbose" in
    *"candidate-file="*"edition-result="*) ;;
    *) echo "FAIL: verbose omitted catalogued candidate filenames" >&2; exit 1 ;;
esac

combined_root=$(mktemp -d "${PWD}/.firestaff-cli-diagnostics.XXXXXX")
csb_mixed_root=
csb_combined_root=
dm1_combined_root=
default_home=
uppercase_game_root=
offline_home=
cache_replacement_root=
quick_home=
trap 'rm -rf "$combined_root" "$csb_mixed_root" "$csb_combined_root" "$dm1_combined_root" "$default_home" "$quick_home" "$uppercase_game_root" "$offline_home" "$cache_replacement_root"' EXIT

if [ -f "$nexus_cue" ]; then
    nexus_quiet_output=$(FIRESTAFF_CONFIG_PATH="$combined_root/nexus-quiet.toml" \
        SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
        --game nexus --data-dir "$nexus_cue" --retroachievements \
        --boot-probe --boot-probe-frames 0 --duration 0 2>&1) || {
        printf '%s\n' "$nexus_quiet_output" >&2
        exit 1
    }
    case "$nexus_quiet_output" in
        *'RetroAchievements:'*|*'Nexus UI:'*|*'Nexus sound:'*|*'Nexus font:'*|*'Nexus launcher:'*|*'Nexus V1 engine initialized'*|*'NEXUS STARTUP RECEIPT:'*)
            printf '%s\n' "$nexus_quiet_output" >&2
            printf '%s\n' 'FAIL: authentic Nexus startup diagnostics were emitted without --debug' >&2
            exit 1
            ;;
    esac
    case "$nexus_quiet_output" in
        *'FIRESTAFF BOOT PROBE READY: gameId=nexus '*"dataDir=$nexus_cue"*'phase=nexus-title '*"levelLoaded=0"*) ;;
        *)
            printf '%s\n' "$nexus_quiet_output" >&2
            printf '%s\n' 'FAIL: quiet Nexus check did not reach the authentic title startup receipt' >&2
            exit 1
            ;;
    esac
    echo 'PASS: authentic Nexus CUE startup keeps debug and RetroAchievements diagnostics quiet without --debug'
else
    echo 'SKIP: Nexus quiet-startup diagnostic check (authentic Japanese CUE unavailable)'
fi

# Nexus does not yet have an admitted V2.2 compositor. The CLI must report
# that explicitly and use the implemented V2.1 EPX path, rather than retaining
# V2.2 while the renderer silently presents the ordinary V2.0 framebuffer.
nexus_presentation_source=
if [ -f "$nexus_iso" ]; then
    nexus_presentation_source=$nexus_iso
elif [ -f "$nexus_cue" ]; then
    nexus_presentation_source=$nexus_cue
fi
if [ -n "$nexus_presentation_source" ]; then
    nexus_v22_output=$(FIRESTAFF_CONFIG_PATH="$combined_root/nexus-v22.toml" \
        SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
        --game nexus --platform saturn --data-dir "$nexus_presentation_source" \
        --presentation-mode v22 --debug --boot-probe \
        --boot-probe-frames 0 --duration 0 2>&1) || {
        printf '%s\n' "$nexus_v22_output" >&2
        exit 1
    }
    case "$nexus_v22_output" in
        *'presentation phase=game-handoff game=nexus requested=v22 resolved=v21 framebuffer='*' fallback=1'*) ;;
        *)
            printf '%s\n' "$nexus_v22_output" >&2
            echo 'FAIL: Nexus V2.2 request did not report its V2.1 renderer fallback' >&2
            exit 1
            ;;
    esac
    echo 'PASS: authentic Nexus V2.2 CLI request reports its V2.1 rendering fallback'
else
    echo 'SKIP: Nexus presentation fallback check (authentic ISO/CUE unavailable)'
fi

# A cached physical-file hash must not survive replacing an authentic game
# file with another original edition of the same size while preserving its
# modification timestamp. CSB's Towns and Amiga 3.3 DUNGEON.DAT files are both
# 2098 bytes but have distinct known hashes. Keep the source archives pristine
# and put the two original files at one temporary path to exercise the real
# persistent scanner cache.
csb_towns_graphics="$csb_towns_loose_root/CDATA/GRAPHICS.DAT"
csb_towns_dungeon="$csb_towns_loose_root/CDATA/DUNGEON.DAT"
csb_amiga33_dungeon="$csb_amiga33_loose_root/Dungeon.DAT"
if [ -f "$csb_towns_graphics" ] && [ -f "$csb_towns_dungeon" ] &&
   [ -f "$csb_amiga33_dungeon" ] &&
   [ "$(wc -c < "$csb_towns_dungeon" | tr -d ' ')" = \
     "$(wc -c < "$csb_amiga33_dungeon" | tr -d ' ')" ]; then
    cache_replacement_root=$(mktemp -d "${PWD}/.firestaff-cache-replacement.XXXXXX")
    cache_replacement_data="$cache_replacement_root/data"
    cache_replacement_home="$cache_replacement_root/home"
    mkdir -p "$cache_replacement_data" "$cache_replacement_home"
    cp "$csb_towns_graphics" "$cache_replacement_data/GRAPHICS.DAT"
    cp "$csb_towns_dungeon" "$cache_replacement_data/DUNGEON.DAT"
    replacement_scan=$(HOME="$cache_replacement_home" \
        FIRESTAFF_CONFIG_PATH="$cache_replacement_home/config.toml" \
        "$firestaff_cli" --scan-data --data-dir "$cache_replacement_data" \
        --verbose 2>&1) || {
        printf '%s\n' "$replacement_scan" >&2
        exit 1
    }
    printf '%s\n' "$replacement_scan" | python3 -c '
import re
import sys
trace = sys.stdin.read()
summary = trace.split("Data dir:", 1)[1]
block = summary.split("Chaos Strikes Back", 1)[1].split("Dungeon Master II", 1)[0]
match = re.search(r"DUNGEON\.DAT\s+FOUND[^\n]*\n\s+md5: ([0-9a-f]{32})", block)
if match is None or match.group(1) != "83c56cf1b779e7460a55c9299ebeb04b":
    raise SystemExit("FAIL: authentic CSB FM Towns dungeon hash was not scanned")
'
    replacement_scan=$(HOME="$cache_replacement_home" \
        FIRESTAFF_CONFIG_PATH="$cache_replacement_home/config.toml" \
        "$firestaff_cli" --scan-data --data-dir "$cache_replacement_data" \
        --verbose 2>&1) || {
        printf '%s\n' "$replacement_scan" >&2
        exit 1
    }
    printf '%s\n' "$replacement_scan" | python3 -c '
import re
import sys
trace = sys.stdin.read()
summary = trace.split("Data dir:", 1)[1]
block = summary.split("Chaos Strikes Back", 1)[1].split("Dungeon Master II", 1)[0]
match = re.search(r"DUNGEON\.DAT\s+FOUND[^\n]*\n\s+md5: ([0-9a-f]{32})", block)
if match is None or match.group(1) != "83c56cf1b779e7460a55c9299ebeb04b":
    raise SystemExit("FAIL: authentic CSB hash changed after loading a persisted scan cache")
'
    cat "$csb_amiga33_dungeon" > "$cache_replacement_data/DUNGEON.DAT"
    touch -r "$csb_towns_dungeon" "$cache_replacement_data/DUNGEON.DAT"
    replacement_scan=$(HOME="$cache_replacement_home" \
        FIRESTAFF_CONFIG_PATH="$cache_replacement_home/config.toml" \
        "$firestaff_cli" --scan-data --data-dir "$cache_replacement_data" \
        --verbose 2>&1) || {
        printf '%s\n' "$replacement_scan" >&2
        exit 1
    }
    printf '%s\n' "$replacement_scan" | python3 -c '
import re
import sys
trace = sys.stdin.read()
summary = trace.split("Data dir:", 1)[1]
block = summary.split("Chaos Strikes Back", 1)[1].split("Dungeon Master II", 1)[0]
match = re.search(r"DUNGEON\.DAT\s+FOUND[^\n]*\n\s+md5: ([0-9a-f]{32})", block)
if match is None or match.group(1) != "6695d2acebce49f95db1d8f3a5c733de":
    raise SystemExit(
        "FAIL: scanner reused the old CSB Towns dungeon digest after authentic same-size replacement"
    )
'
    echo 'PASS: authentic CSB scan cache invalidates same-size replacement with preserved mtime'
fi

# Exercise the real default path layout without --data-dir and without
# inheriting a developer's saved config. Stage only links to the original
# archives already selected above; no game data is copied or synthesized.
default_home=$(mktemp -d "${PWD}/.firestaff-default-data-home.XXXXXX")
default_data_root="$default_home/.firestaff/data"
link_default_game_media() {
    game_id=$1
    archive_path=$2
    media_root=${3:-$default_data_root}
    if is_media_source "$archive_path"; then
        mkdir -p "$media_root/$game_id"
        ln -s "$archive_path" \
            "$media_root/$game_id/$(basename "$archive_path")"
    fi
}
link_nexus_cue_media() {
    cue_file=$1
    media_root=$2
    python3 - "$cue_file" "$media_root/nexus" <<'PY'
import pathlib
import re
import sys

cue = pathlib.Path(sys.argv[1])
destination = pathlib.Path(sys.argv[2])
destination.mkdir(parents=True, exist_ok=True)
for line in cue.read_text(errors="strict").splitlines():
    match = re.match(r'\s*FILE\s+(?:"([^"]+)"|([^\s]+))', line, re.IGNORECASE)
    if not match:
        continue
    source = cue.parent / (match.group(1) or match.group(2))
    if not source.is_file():
        raise SystemExit(f"Missing authentic Nexus CUE payload: {source}")
    target = destination / source.name
    if not target.exists():
        target.symlink_to(source)
target = destination / cue.name
if not target.exists():
    target.symlink_to(cue)
PY
}
link_default_game_media dm2 "$mac_archive"
link_default_game_media dm2 "$towns_archive"
link_default_game_media dm1 "$dm1_towns_archive"
link_default_game_media csb "$csb_towns_archive"
if is_media_source "$nexus_iso"; then
    link_default_game_media nexus "$nexus_iso"
    nexus_expected=yes
    nexus_source=iso
elif [ -f "$nexus_cue" ]; then
    # If the English ISO is absent, exercise the installed Japanese retail
    # disc in its authentic CUE/BIN layout. Link the original cue members into
    # this isolated default root; do not extract or synthesize game data.
    link_nexus_cue_media "$nexus_cue" "$default_data_root"
    nexus_expected=yes
    nexus_source=cue
else
    nexus_expected=no
    nexus_source=missing
fi
link_default_game_media theron "$theron_track02"

# Use smaller authentic originals for the all-game default-root CLI checks.
# The preceding scan-cancellation cases intentionally retain the larger Towns
# images, but repeating those archives for every direct launch adds minutes and
# obscures whether each game resolves from ~/.firestaff/data/<game>.
quick_home=$(mktemp -d "${PWD}/.firestaff-quick-default-home.XXXXXX")
quick_data_root="$quick_home/.firestaff/data"
if is_media_source "$dm1_pc_archive"; then
    quick_dm1_media=$dm1_pc_archive
    quick_dm1_platform=PC
else
    quick_dm1_media=$dm1_towns_archive
    quick_dm1_platform='FM Towns'
fi
if is_media_source "$csb_amiga_archive"; then
    quick_csb_media=$csb_amiga_archive
    quick_csb_platform=Amiga
else
    quick_csb_media=$csb_towns_archive
    quick_csb_platform='FM Towns'
fi
if is_media_source "$dos_archive"; then
    quick_dm2_media=$dos_archive
    quick_dm2_platform=PC
else
    quick_dm2_media=$towns_archive
    quick_dm2_platform='FM Towns'
fi
link_default_game_media dm1 "$quick_dm1_media" "$quick_data_root"
link_default_game_media csb "$quick_csb_media" "$quick_data_root"
link_default_game_media dm2 "$quick_dm2_media" "$quick_data_root"
if is_media_source "$nexus_iso"; then
    link_default_game_media nexus "$nexus_iso" "$quick_data_root"
elif [ "$nexus_expected" = yes ]; then
    link_nexus_cue_media "$nexus_cue" "$quick_data_root"
fi
link_default_game_media theron "$theron_track02" "$quick_data_root"

# The default no-game start now overlaps collection discovery with the branded
# intro. Close during the real scan to prove that the window remains responsive
# and that the worker observes cancellation before the launcher can publish
# unauthenticated availability or enter a game.
if [ -f "$dm1_towns_archive" ] && [ -f "$csb_towns_archive" ] &&
   [ -f "$towns_archive" ]; then
    set +e
    intro_scan_output=$(python3 - "$firestaff_cli" "$default_home" \
        "$default_data_root" <<'PYINTRO'
import os, subprocess, sys
app, home, data_root = sys.argv[1:]
env = os.environ.copy()
env.update({
    'HOME': home,
    'USERPROFILE': home,
    'XDG_CONFIG_HOME': os.path.join(home, '.config'),
    'APPDATA': os.path.join(home, 'AppData'),
    'FIRESTAFF_CONFIG_PATH': os.path.join(home, 'intro-scan-config.toml'),
    'FIRESTAFF_DATA': data_root,
    'FIRESTAFF_AUTOTEST': '1',
    'FIRESTAFF_AUTOTEST_QUIT_DURING_SCAN': '1',
    'SDL_VIDEODRIVER': 'dummy',
    'SDL_AUDIODRIVER': 'dummy',
})
try:
    result = subprocess.run([app, '--debug'], env=env, capture_output=True,
                            text=True, timeout=90)
except subprocess.TimeoutExpired as error:
    for chunk in (error.stdout, error.stderr):
        if chunk:
            sys.stdout.write(chunk.decode(errors='replace') if isinstance(chunk, bytes)
                             else chunk)
    sys.exit(124)
sys.stdout.write(result.stdout)
sys.stdout.write(result.stderr)
sys.exit(result.returncode)
PYINTRO
    ) || intro_scan_status=$?
    set -e
    if [ "${intro_scan_status:-0}" -ne 0 ] ||
       ! printf '%s\n' "$intro_scan_output" | \
            grep -Fq 'autotest injected window-close during startup intro asset scan' ||
       ! printf '%s\n' "$intro_scan_output" | \
            grep -Fq 'firestaff: scan elapsed-ms=' ||
       printf '%s\n' "$intro_scan_output" | \
            grep -Fq 'launch phase=game-handoff'; then
        printf 'FAIL: no-game intro scan did not remain cancellable and game-free (status %s)\n%s\n' \
            "${intro_scan_status:-0}" "$intro_scan_output" >&2
        exit 1
    fi
    echo 'PASS: no-game startup scans during the intro and cancels cleanly on window close'
fi

# Make sure a close event is still serviced while the large original DM2 CUE
# image is inflating, not only between archive candidates. The image scan runs
# on the intro worker while the renderer keeps pumping native window events.
if [ -f "$dm1_towns_archive" ] && [ -f "$csb_towns_archive" ] &&
   [ -f "$towns_archive" ] && [ -f "$mac_archive" ]; then
    set +e
    dm2_inflate_close_output=$(python3 - "$firestaff_cli" "$default_home" \
        "$default_data_root" <<'PYDM2INFLATE'
import os, subprocess, sys
app, home, data_root = sys.argv[1:]
env = os.environ.copy()
env.update({
    'HOME': home,
    'USERPROFILE': home,
    'XDG_CONFIG_HOME': os.path.join(home, '.config'),
    'APPDATA': os.path.join(home, 'AppData'),
    'FIRESTAFF_CONFIG_PATH': os.path.join(home, 'dm2-inflate-close.toml'),
    'FIRESTAFF_DATA': data_root,
    'FIRESTAFF_AUTOTEST': '1',
    'FIRESTAFF_AUTOTEST_QUIT_DURING_DM2_IMAGE_INFLATE': '1',
    'SDL_VIDEODRIVER': 'dummy',
    'SDL_AUDIODRIVER': 'dummy',
})
try:
    result = subprocess.run([app, '--debug'], env=env, capture_output=True,
                            text=True, timeout=90)
except subprocess.TimeoutExpired as error:
    for chunk in (error.stdout, error.stderr):
        if chunk:
            sys.stdout.write(chunk.decode(errors='replace') if isinstance(chunk, bytes)
                             else chunk)
    sys.exit(124)
sys.stdout.write(result.stdout)
sys.stdout.write(result.stderr)
sys.exit(result.returncode)
PYDM2INFLATE
    ) || dm2_inflate_close_status=$?
    set -e
    if [ "${dm2_inflate_close_status:-0}" -ne 0 ] ||
       ! printf '%s\n' "$dm2_inflate_close_output" | \
            grep -F 'task=reading original DM2 disc image' | \
            grep -F "path=$default_data_root/dm2/" >/dev/null ||
       ! printf '%s\n' "$dm2_inflate_close_output" | \
            grep -Fq 'autotest injected window-close during DM2 disc image inflate' ||
       printf '%s\n' "$dm2_inflate_close_output" | \
            grep -Fq 'launch phase=game-handoff'; then
        printf 'FAIL: DM2 image-inflate window close did not cancel startup (status %s)\n%s\n' \
            "${dm2_inflate_close_status:-0}" "$dm2_inflate_close_output" >&2
        exit 1
    fi
    echo 'PASS: no-game startup cancels DM2 disc-image inflation on window close'
fi

# A normal app start with no game selection must open the launcher and discover
# every installed game from the default ~/.firestaff/data tree. Use only links
# to authentic archives and an isolated home/config root.
if [ -f "$dm1_towns_archive" ] && [ -f "$csb_towns_archive" ] &&
   [ -f "$towns_archive" ]; then
    set +e
    no_game_output=$(HOME="$quick_home" USERPROFILE="$quick_home" \
        XDG_CONFIG_HOME="$quick_home/.config" \
        APPDATA="$quick_home/AppData" \
        FIRESTAFF_CONFIG_PATH="$quick_home/no-game-config.toml" \
        FIRESTAFF_LOCALE_DIR="$script_dir/../po" \
        FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
        SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
        --lang sv --verbose --debug --script wait-scan-complete,escape --duration 120000 2>&1) || {
        no_game_status=$?
    }
    set -e
    if [ "${no_game_status:-0}" -ne 1 ]; then
        printf 'FAIL: no-game startup did not run the launcher without launching a game (status %s)\n%s\n' \
            "${no_game_status:-0}" "$no_game_output" >&2
        exit 1
    fi
    printf '%s\n' "$no_game_output" | grep -Fq 'startup game=none mode=menu' || {
        printf 'FAIL: no-game startup did not stay in the launcher\n%s\n' \
            "$no_game_output" >&2
        exit 1
    }
    for game_id in dm1 csb dm2; do
        printf '%s\n' "$no_game_output" | grep -Fq "firestaff: $game_id available=yes" || {
            printf 'FAIL: no-game startup did not discover authentic %s media\n%s\n' \
                "$game_id" "$no_game_output" >&2
            exit 1
        }
    done
    printf '%s\n' "$no_game_output" | \
        grep -Fq 'firestaff: scan complete elapsed-ms=' || {
        printf 'FAIL: --debug did not report the deferred startup scan completion\n%s\n' \
            "$no_game_output" >&2
        exit 1
    }
    printf '%s\n' "$no_game_output" | \
        grep -Fq 'firestaff: scan partial-ready games=dm1:yes,csb:yes,dm2:' || {
        printf 'FAIL: deferred scan did not publish the authenticated DM1/CSB snapshot before completion\n%s\n' \
            "$no_game_output" >&2
        exit 1
    }
    if [ "$nexus_expected" = yes ] && [ -f "$theron_track02" ]; then
        printf '%s\n' "$no_game_output" | \
            grep -Fq 'firestaff: scan partial-ready games=dm1:yes,csb:yes,dm2:yes,nexus:yes,theron:no' || {
            printf 'FAIL: deferred scan did not publish authentic Nexus before the final Theron scan\n%s\n' \
                "$no_game_output" >&2
            exit 1
        }
    fi
    expected_scan_games="dm1:yes,csb:yes,dm2:yes,nexus:$nexus_expected"
    if [ -f "$theron_track02" ]; then
        theron_expected=yes
    else
        theron_expected=no
    fi
    expected_scan_games="$expected_scan_games,theron:$theron_expected"
    printf '%s\n' "$no_game_output" | \
        grep -Fq "result=completed games=$expected_scan_games" || {
        printf 'FAIL: deferred startup scan summary did not report original game availability\n%s\n' \
            "$no_game_output" >&2
        exit 1
    }
    for game_id in dm1 csb dm2 nexus theron; do
        case "$game_id" in
            dm1|csb|dm2) expected_available=yes ;;
            nexus) expected_available=$nexus_expected ;;
            theron) expected_available=$theron_expected ;;
        esac
        printf '%s\n' "$no_game_output" | \
            grep -Fq "firestaff: $game_id available=$expected_available" || {
            printf 'FAIL: no-game startup reported the wrong authentic %s availability\n%s\n' \
                "$game_id" "$no_game_output" >&2
            exit 1
        }
        if [ "$expected_available" = yes ]; then
            printf '%s\n' "$no_game_output" | \
                grep -F "game=$game_id " | \
                grep -Fq 'task-label="MATCHAR SPELVERSIONER"' || {
                printf 'FAIL: Swedish no-game startup did not localize %s edition scanning\n%s\n' \
                    "$game_id" "$no_game_output" >&2
                exit 1
            }
        fi
    done
    if [ "$nexus_source" = cue ]; then
        expected_nexus_scan_owner="$quick_data_root/nexus/$(basename "$nexus_cue")"
    else
        expected_nexus_scan_owner=
    fi
    if [ -n "$expected_nexus_scan_owner" ] && ! printf '%s\n' "$no_game_output" | \
        grep -Fq "firestaff: nexus available=yes scan-owner=$expected_nexus_scan_owner"; then
        printf 'FAIL: no-game startup did not retain the authentic Japanese Nexus CUE as scan owner\n%s\n' \
            "$no_game_output" >&2
        exit 1
    fi
    if printf '%s\n' "$no_game_output" | grep -Fq 'launch phase=game-handoff'; then
        printf 'FAIL: no-game startup entered a game handoff\n%s\n' \
            "$no_game_output" >&2
        exit 1
    fi
    printf '%s\n' "$no_game_output" | \
        grep -Fq 'launch smoke failed: no launch reached before exit' || {
        printf 'FAIL: no-game startup did not finish the menu loop\n%s\n' \
            "$no_game_output" >&2
        exit 1
    }
    echo 'PASS: no-game startup opens the launcher and discovers authentic DM1, CSB, DM2, Nexus and Theron media when installed'

    # A single-file preference must be promoted to its shared collection root
    # by the ordinary no-game launcher. This uses an actual original archive;
    # explicit --data-dir file requests remain scoped to their selected source.
    single_file_config="$quick_home/single-file-menu-config.toml"
    single_file_collection_root=$(dirname "$(dirname "$quick_dm1_media")")
    printf 'data_dir = "%s"\n' "$quick_dm1_media" > "$single_file_config"
    set +e
    single_file_output=$(HOME="$quick_home" USERPROFILE="$quick_home" \
        XDG_CONFIG_HOME="$quick_home/.config" \
        APPDATA="$quick_home/AppData" \
        FIRESTAFF_CONFIG_PATH="$single_file_config" \
        FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
        SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
        --verbose --debug --script wait-scan-complete,escape --duration 120000 2>&1) || {
        single_file_status=$?
    }
    set -e
    if [ "${single_file_status:-0}" -ne 1 ]; then
        printf 'FAIL: persisted single-file startup did not remain in the launcher (status %s)\n%s\n' \
            "${single_file_status:-0}" "$single_file_output" >&2
        exit 1
    fi
    printf '%s\n' "$single_file_output" | grep -Fq 'startup game=none mode=menu' || {
        printf 'FAIL: persisted single-file startup did not stay in the launcher\n%s\n' \
            "$single_file_output" >&2
        exit 1
    }
    for game_id in dm1 csb dm2; do
        printf '%s\n' "$single_file_output" | \
            grep -Fq "firestaff: $game_id available=yes" || {
            printf 'FAIL: persisted single-file startup did not discover authentic %s media\n%s\n' \
                "$game_id" "$single_file_output" >&2
            exit 1
        }
    done
    printf '%s\n' "$single_file_output" | \
        grep -Fq 'result=completed games=' || {
        printf 'FAIL: persisted single-file startup did not complete collection discovery\n%s\n' \
            "$single_file_output" >&2
        exit 1
    }
    printf '%s\n' "$single_file_output" | \
        grep -Fq "data=$single_file_collection_root" || {
        printf 'FAIL: persisted single-file startup did not scan the original archive collection root (%s)\n%s\n' \
            "$single_file_collection_root" \
            "$single_file_output" >&2
        exit 1
    }
    if printf '%s\n' "$single_file_output" | \
        grep -Fq 'launch phase=game-handoff'; then
        printf 'FAIL: persisted single-file startup entered a game handoff\n%s\n' \
            "$single_file_output" >&2
        exit 1
    fi
    printf 'PASS: persisted original media file still discovers DM1, CSB and DM2 from the collection menu\n'
fi

for game_id in dm1 csb dm2 nexus theron; do
    if [ -d "$quick_data_root/$game_id" ]; then
        expected_launch_phase='runtime-entered'
        case "$game_id" in
            dm1)
                expected_platform=$quick_dm1_platform
                expected_v22_fallback_reason='approved-dm1-modern-art-unavailable'
                ;;
            csb)
                expected_platform=$quick_csb_platform
                expected_v22_fallback_reason='approved-csb-modern-art-unavailable'
                ;;
            dm2)
                expected_platform=$quick_dm2_platform
                expected_v22_fallback_reason='dm2-modern-art-runtime-unavailable'
                ;;
            nexus)
                expected_platform='Saturn'
                expected_launch_phase='title-entered'
                expected_v22_fallback_reason='nexus-modern-presentation-unavailable'
                ;;
            theron)
                expected_platform='PC Engine'
                expected_v22_fallback_reason='theron-modern-art-runtime-unavailable'
                ;;
        esac
        default_output=$(HOME="$quick_home" USERPROFILE="$quick_home" \
            XDG_CONFIG_HOME="$quick_home/.config" \
            APPDATA="$quick_home/AppData" \
            FIRESTAFF_CONFIG_PATH="$quick_home/config.toml" \
            SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
            --game "$game_id" --verbose --debug --boot-probe \
            --boot-probe-frames 0 2>&1) || {
            printf '%s\n' "$default_output" >&2
            exit 1
        }
        if ! printf '%s\n' "$default_output" | \
                grep -Fq "startup game=$game_id mode=direct platform=auto data=default search roots" ||
           ! printf '%s\n' "$default_output" | \
                grep -Fq "launch phase=game-handoff mode=direct game=$game_id platform=$expected_platform edition=" ||
           ! printf '%s\n' "$default_output" | \
                grep -Fq "$quick_data_root/$game_id/" ||
           ! printf '%s\n' "$default_output" | \
                grep -Fq "launch phase=$expected_launch_phase game=$game_id" ||
           ! printf '%s\n' "$default_output" | \
                grep -Fq "startup-frame game=$game_id " ||
           ! printf '%s\n' "$default_output" | \
                grep -Fq "FIRESTAFF BOOT PROBE READY: gameId=$game_id "; then
            printf '%s\n' "$default_output" >&2
            printf 'FAIL: bare --game %s did not report the selected original media and reach its runtime handoff from the default per-game data directory\n' \
                "$game_id" >&2
            exit 1
        fi
        if [ "$game_id" = nexus ] && [ "$nexus_source" = cue ] && {
            ! printf '%s\n' "$default_output" | \
                grep -Fq 'Nexus V1 engine initialized (source: ISO)' ||
            ! printf '%s\n' "$default_output" | \
                grep -Fq 'edition=nexus-saturn-jp-cue';
        }; then
            printf 'FAIL: direct default-root Nexus launch did not bind the authentic Japanese CUE owner\n%s\n' \
                "$default_output" >&2
            exit 1
        fi
        if [ "$game_id" = nexus ] && {
            ! printf '%s\n' "$default_output" | \
                grep -Fq 'NEXUS STARTUP RECEIPT: status=blocked gameId=nexus';
            ! printf '%s\n' "$default_output" | \
                grep -Fq 'title=1 levelLoaded=0 menu=0 blocker=title-vdp-owner-compositor-capture-required';
            printf '%s\n' "$default_output" | \
                grep -Fq 'launch phase=runtime-entered game=nexus';
        }; then
            printf '%s\n' "$default_output" >&2
            printf 'FAIL: bare --game nexus reported playable runtime without a loaded level or admitted menu\n' >&2
            exit 1
        fi
        v22_output=$(HOME="$quick_home" USERPROFILE="$quick_home" \
            XDG_CONFIG_HOME="$quick_home/.config" \
            APPDATA="$quick_home/AppData" \
            FIRESTAFF_CONFIG_PATH="$quick_home/v22-$game_id.toml" \
            SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
            --game "$game_id" --presentation-mode v22 --verbose --debug \
            --boot-probe --boot-probe-frames 0 2>&1) || {
            printf '%s\n' "$v22_output" >&2
            exit 1
        }
        if [ "$game_id" = dm1 ] && printf '%s\n' "$v22_output" | \
                grep -Fq 'edition=pc34-en'; then
            if ! printf '%s\n' "$v22_output" | \
                    grep -Fq 'presentation phase=game-handoff game=dm1 requested=v22 resolved=v22 framebuffer='; then
                printf 'FAIL: authenticated I34E source did not admit Modern\n%s\n' "$v22_output" >&2
                exit 1
            fi
        elif ! printf '%s\n' "$v22_output" | \
                grep -Fq "presentation phase=game-handoff game=$game_id requested=v22 resolved=v21 framebuffer=" ||
             ! printf '%s\n' "$v22_output" | \
                grep -Fq " fallback=1 fallback_reason=$expected_v22_fallback_reason"; then
            printf '%s\n' "$v22_output" >&2
            printf 'FAIL: authentic %s V2.2 request did not report its V2.1 renderer fallback\n' \
                "$game_id" >&2
            exit 1
        fi
        printf 'PASS: bare --game %s resolves original %s media and reports its source-bound startup trace from ~/.firestaff/data/%s\n' \
            "$game_id" "$expected_platform" "$game_id"
        printf 'PASS: authentic %s V2.2 request reports its source-bound resolution\n' \
            "$game_id"
    fi
done

if is_media_source "$mac_diagnostics_source"; then
    ln -s "$mac_diagnostics_source" \
        "$combined_root/$(basename "$mac_diagnostics_source")"
fi
ln -s "$towns_archive" "$combined_root/$(basename "$towns_archive")"
if [ -f "$dos_archive" ]; then
    ln -s "$dos_archive" "$combined_root/$(basename "$dos_archive")"
fi
if [ -f "$amiga_archive" ]; then
    ln -s "$amiga_archive" "$combined_root/$(basename "$amiga_archive")"
fi
combined_auto=$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
    --game dm2 --data-dir "$combined_root" \
    --verbose --boot-probe --boot-probe-frames 0 2>&1) || {
    printf '%s\n' "$combined_auto" >&2
    exit 1
}
if is_media_source "$mac_diagnostics_source"; then
    case "$combined_auto" in
        *"startup game=dm2 mode=direct platform=auto"*"selected game=dm2 platform=FM Towns edition=fmtowns-ja source="*"platform=FM Towns edition=fmtowns-ja matched source="*"platform=Macintosh edition=mac-en-retail matched source="*) ;;
        *) echo "FAIL: DM2 AUTO did not prefer FM Towns when Mac retail was also present" >&2; exit 1 ;;
    esac
    combined_mac=$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
        --game dm2 --platform mac --data-dir "$combined_root" \
        --verbose --boot-probe --boot-probe-frames 0 2>&1) || {
        printf '%s\n' "$combined_mac" >&2
        exit 1
    }
    case "$combined_mac" in
        *"selected game=dm2 platform=Macintosh edition=mac-en-retail source="*) ;;
        *) echo "FAIL: explicit DM2 Macintosh choice was overridden by FM Towns default" >&2; exit 1 ;;
    esac
    echo 'PASS: DM2 AUTO prefers FM Towns while explicit selection boots Macintosh English'
else
    case "$combined_auto" in
        *"startup game=dm2 mode=direct platform=auto"*"selected game=dm2 platform=FM Towns edition=fmtowns-ja source="*) ;;
        *) echo "FAIL: DM2 AUTO did not select FM Towns without Mac retail installed" >&2; exit 1 ;;
    esac
fi

verify_mixed_dm2_cli_platform() {
    platform_arg=$1
    platform_name=$2
    edition_id=$3
    output=$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
        --game dm2 --platform "$platform_arg" --data-dir "$combined_root" \
        --verbose --boot-probe --boot-probe-frames 0 2>&1) || {
        printf '%s\n' "$output" >&2
        exit 1
    }
    case "$output" in
        *"selected game=dm2 platform=$platform_name edition=$edition_id source=$combined_root/"*) ;;
        *)
            printf 'FAIL: explicit DM2 %s choice was not retained from mixed media root\n' \
                "$platform_name" >&2
            printf '%s\n' "$output" >&2
            exit 1
            ;;
    esac
    printf 'PASS: mixed-root direct CLI selects DM2 %s %s\n' \
        "$platform_name" "$edition_id"
}

if [ -f "$dos_archive" ]; then
    verify_mixed_dm2_cli_platform pc PC pc-en
fi
verify_mixed_dm2_cli_platform fm-towns 'FM Towns' fmtowns-ja
if [ -f "$amiga_archive" ]; then
    verify_mixed_dm2_cli_platform amiga Amiga amiga-en
fi

# A bare game selection must not inherit an obsolete platform from saved
# launcher settings. Check the other two original FM Towns archives when
# they are staged, using the same direct CLI path as the DM2 check above.
if [ -f "$dm1_towns_archive" ]; then
    dm1_auto=$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
        --game dm1 --data-dir "$dm1_towns_archive" \
        --verbose --boot-probe --boot-probe-frames 0 2>&1) || {
        printf '%s\n' "$dm1_auto" >&2
        exit 1
    }
    case "$dm1_auto" in
        *"startup game=dm1 mode=direct platform=auto"*"selected game=dm1 platform=FM Towns edition="*) ;;
        *) echo "FAIL: bare DM1 did not select original FM Towns media" >&2; exit 1 ;;
    esac
    dm1_japanese_verbose=$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
        --game dm1 --platform fm-towns --dm1-fmtowns-ja \
        --data-dir "$dm1_towns_archive" --verbose \
        --boot-probe --boot-probe-frames 0 2>&1) || {
        printf '%s\n' "$dm1_japanese_verbose" >&2
        exit 1
    }
    case "$dm1_japanese_verbose" in
        *"selected game=dm1 platform=FM Towns edition=fmtowns-ja source="*) ;;
        *) echo "FAIL: DM1 Japanese verbose diagnostics did not report the overridden edition" >&2; exit 1 ;;
    esac
    dm1_natural_debug=$(FIRESTAFF_CONFIG_PATH="$combined_root/dm1-towns-debug.toml" \
        SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
        --game dm1 --data-dir "$dm1_towns_archive" --debug --duration 30000 2>&1) || {
        printf '%s\n' "$dm1_natural_debug" >&2
        exit 1
    }
    printf '%s\n' "$dm1_natural_debug" | python3 -c '
import re
import sys

trace = sys.stdin.read()
frames = [
    (int(step), int(elapsed), int(vblanks))
    for step, elapsed, vblanks in re.findall(
        r"startup-source-frame game=dm1 (?:platform=fm-towns )?phase=title "
        r"frame=(\d+)/20 (?:palette=[^ ]+ )?elapsed-ms=(\d+) "
        r"source-wait-vblanks=(\d+)",
        trace,
    )
]
complete = re.search(
    r"startup-source-complete game=dm1 (?:platform=fm-towns )?phase=title "
    r"frames=20 source-vblanks=21 .*?elapsed-ms=(\d+)",
    trace,
)
swsh = re.search(
    r"startup-source-complete game=dm1 (?:platform=[^ ]+ )?phase=swsh-intro "
    r"frames=(\d+) source-vblanks=(\d+) elapsed-ms=(\d+)",
    trace,
)
if ([step for step, _, _ in frames] != list(range(20)) or
        sum(vblanks for _, _, vblanks in frames) != 18 or
        complete is None or int(complete.group(1)) < 350 or
        (swsh is not None and
         (int(swsh.group(1)) != 17 or int(swsh.group(2)) != 30 or
          int(swsh.group(3)) < 3000))):
    raise SystemExit("FAIL: DM1 debug trace did not preserve FM Towns title cadence")
print("PASS: DM1 debug trace records the FM Towns title source cadence")
if swsh is not None:
    print("PASS: DM1 debug trace records the SWSH source intro cadence")
' || {
        printf '%s\n' "$dm1_natural_debug" >&2
        exit 1
    }
fi
if [ -f "$dm1_pc_archive" ]; then
    dm1_pc_debug=$(FIRESTAFF_CONFIG_PATH="$combined_root/dm1-pc-debug.toml" \
        SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
        --game dm1 --platform pc --data-dir "$dm1_pc_archive" \
        --debug --duration 8000 2>&1) || {
        printf '%s\n' "$dm1_pc_debug" >&2
        exit 1
    }
    printf '%s\n' "$dm1_pc_debug" | python3 -c '
import re
import sys

trace = sys.stdin.read()
if not re.search(
    r"renderer backend=(software|unavailable) vsync=(-?\d+|unavailable) "
    r"drawable-scale=1\.000x1\.000", trace
):
    raise SystemExit("FAIL: DM1 PC debug omitted actual renderer, VSync or drawable scale")
swsh = re.search(
    r"startup-source-complete game=dm1 phase=swsh-intro "
    r"frames=(\d+) source-vblanks=(\d+) source-vblank-hz=(\d+) "
    r"initial-hold-vblanks=(\d+) final-hold-vblanks=(\d+) elapsed-ms=(\d+)",
    trace,
)
audio = re.search(
    r"startup-source-audio game=dm1 platform=pc34 phase=swsh-intro "
    r"source-event=START_SOUND after-initial-hold-vblanks=(\d+) "
    r"source=original-u8-sample sample-rate-hz=(\d+) source-bytes=(\d+) "
    r"source-hash=[0-9a-f]{8} queued=(\d+)",
    trace,
)
if swsh is None or int(swsh.group(1)) != 17 or int(swsh.group(2)) != 30:
    raise SystemExit("FAIL: DM1 PC original-media debug trace omitted SWSH source frames/waits")
if audio is None:
    raise SystemExit("FAIL: DM1 PC original-media debug trace omitted authenticated SWSH audio")
frames, source_vblanks, vblank_hz, initial_hold, final_hold, elapsed = map(
    int, swsh.groups())
audio_initial_hold, sample_rate, sample_bytes, queued = map(int, audio.groups())
if (vblank_hz != 70 or initial_hold != 20 or final_hold != 120 or
        audio_initial_hold != initial_hold or sample_rate != 6000 or
        sample_bytes != 4232 or queued != 1):
    raise SystemExit(
        "FAIL: DM1 PC SWSH timing/audio receipt differs from the original edition: "
        f"timing={swsh.groups()} audio={audio.groups()}")
# ReDMCSB SWSH.C holds the logo for 20 VBlanks, starts the authentic PCM,
# applies 30 source VBlanks while that sample plays, waits for the longer of
# those two intervals, then holds 120 VBlanks before START.PRG. The SDL dummy
# audio clock can add scheduling jitter, so compare against that source-derived
# schedule instead of a fixed 3-second threshold.
expected_ms = ((initial_hold + final_hold) * 1000 / vblank_hz +
               max(source_vblanks * 1000 / vblank_hz,
                   sample_bytes * 1000 / sample_rate))
if elapsed + 30 < expected_ms:
    raise SystemExit(
        "FAIL: DM1 PC SWSH intro completed before its source waits/audio: "
        f"elapsed={elapsed}ms expected-at-least={expected_ms:.1f}ms "
        f"frames={frames}")
print(
    f"PASS: DM1 PC original-media debug trace records {frames} SWSH frames, "
    f"{source_vblanks} source VBlanks and {elapsed}ms of source-paced startup")
' || {
        printf '%s\n' "$dm1_pc_debug" >&2
        exit 1
    }
fi
if [ -f "$csb_towns_archive" ]; then
    csb_auto=$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
        --game csb --data-dir "$csb_towns_archive" \
        --verbose --boot-probe --boot-probe-frames 0 2>&1) || {
        printf '%s\n' "$csb_auto" >&2
        exit 1
    }
    case "$csb_auto" in
        *"startup game=csb mode=direct platform=auto"*"selected game=csb platform=FM Towns edition="*) ;;
        *) echo "FAIL: bare CSB did not select original FM Towns media" >&2; exit 1 ;;
    esac
    csb_japanese_verbose=$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
        --game csb --platform fm-towns --csb-fmtowns-ja \
        --data-dir "$csb_towns_archive" --verbose \
        --boot-probe --boot-probe-frames 0 2>&1) || {
        printf '%s\n' "$csb_japanese_verbose" >&2
        exit 1
    }
    case "$csb_japanese_verbose" in
        *"selected game=csb platform=FM Towns edition=fmtowns-ja source="*) ;;
        *) echo "FAIL: CSB Japanese verbose diagnostics did not report the overridden edition" >&2; exit 1 ;;
    esac
    if [ -d "$csb_towns_loose_root/CDATA" ] &&
       [ -d "$csb_towns_loose_root/CJDATA" ]; then
        csb_mixed_root=$(mktemp -d "${PWD}/.firestaff-csb-mixed-media.XXXXXX")
        mkdir "$csb_mixed_root/csb"
        ln -s "$csb_towns_archive" "$csb_mixed_root/csb/$(basename "$csb_towns_archive")"
        ln -s "$csb_towns_loose_root" "$csb_mixed_root/csb/fmtowns_iso"
        csb_mixed=$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
            --game csb --data-dir "$csb_mixed_root" \
            --verbose --boot-probe --boot-probe-frames 0 2>&1) || {
            printf '%s\n' "$csb_mixed" >&2
            exit 1
        }
        case "$csb_mixed" in
            *"selected game=csb platform=FM Towns edition=fmtowns-en source="*"$(basename "$csb_towns_archive")::CDATA/GRAPHICS.DAT"*) ;;
            *) echo "FAIL: CSB selected the loose tree over its complete original CD image" >&2; exit 1 ;;
        esac
        rm -rf "$csb_mixed_root"
    fi
fi

# When both original CSB FM Towns and Amiga packages are installed, AUTO must
# retain the FM Towns default independently of catalogue order. Both archives
# remain at their authentic filenames because CD admission also validates the
# documented original package path; the links keep this check read-only.
if [ -f "$csb_towns_archive" ] && [ -f "$csb_amiga_archive" ]; then
    csb_combined_root=$(mktemp -d "${PWD}/.firestaff-csb-platforms.XXXXXX")
    ln -s "$csb_towns_archive" \
        "$csb_combined_root/$(basename "$csb_towns_archive")"
    ln -s "$csb_amiga_archive" \
        "$csb_combined_root/$(basename "$csb_amiga_archive")"
    if [ -f "$csb_atari_archive" ]; then
        ln -s "$csb_atari_archive" \
            "$csb_combined_root/$(basename "$csb_atari_archive")"
    fi
    csb_auto_multi=$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
        --game csb --data-dir "$csb_combined_root" \
        --debug --boot-probe --boot-probe-frames 0 2>&1) || {
        printf '%s\n' "$csb_auto_multi" >&2
        exit 1
    }
    case "$csb_auto_multi" in
        *"csb platform=FM Towns edition=fmtowns-en matched source=$csb_combined_root/$(basename "$csb_towns_archive")::CDATA/GRAPHICS.DAT"*"csb platform=Amiga edition=amiga31-multi matched source="*"launch phase=game-handoff mode=direct game=csb platform=FM Towns edition=fmtowns-en source=$csb_combined_root/$(basename "$csb_towns_archive")::CDATA/GRAPHICS.DAT"*) ;;
        *)
            echo "FAIL: CSB AUTO did not prefer FM Towns with authentic Amiga media also installed" >&2
            printf '%s\n' "$csb_auto_multi" >&2
            exit 1
            ;;
    esac
    echo "PASS: CSB AUTO prefers FM Towns when original Amiga media is also installed"

    csb_explicit_amiga=$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
        --game csb --platform amiga --data-dir "$csb_combined_root" \
        --verbose --boot-probe --boot-probe-frames 0 2>&1) || {
        printf '%s\n' "$csb_explicit_amiga" >&2
        exit 1
    }
    case "$csb_explicit_amiga" in
        *"selected game=csb platform=Amiga edition=amiga31-multi source=$csb_combined_root/$(basename "$csb_amiga_archive")"*) ;;
        *) echo "FAIL: explicit CSB Amiga selection was not retained with FM Towns installed" >&2; exit 1 ;;
    esac

    csb_explicit_towns=$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
        --game csb --platform fm-towns --data-dir "$csb_combined_root" \
        --verbose --boot-probe --boot-probe-frames 0 2>&1) || {
        printf '%s\n' "$csb_explicit_towns" >&2
        exit 1
    }
    case "$csb_explicit_towns" in
        *"selected game=csb platform=FM Towns edition=fmtowns-en source=$csb_combined_root/$(basename "$csb_towns_archive")::CDATA/GRAPHICS.DAT"*) ;;
        *) echo "FAIL: explicit CSB FM Towns selection was not retained with Amiga installed" >&2; exit 1 ;;
    esac

    if [ -f "$csb_atari_archive" ]; then
        csb_explicit_atari=$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
            --game csb --platform atari-st --data-dir "$csb_combined_root" \
            --verbose --boot-probe --boot-probe-frames 0 2>&1) || {
            printf '%s\n' "$csb_explicit_atari" >&2
            exit 1
        }
        case "$csb_explicit_atari" in
            *"selected game=csb platform=Atari ST edition=st20-21-en source=$csb_combined_root/$(basename "$csb_atari_archive")::"*) ;;
            *) echo "FAIL: explicit CSB Atari ST selection was not retained with FM Towns and Amiga installed" >&2; exit 1 ;;
        esac
    fi
fi

# When both authentic DM1 PC and FM Towns releases are installed, a bare
# --game request must retain FM Towns as the default. Keep the unsupported
# PC-98 archive in the same root when available to ensure discovery never
# promotes it into a selectable or launchable platform.
if [ -f "$dm1_towns_archive" ] && [ -f "$dm1_pc_archive" ]; then
    dm1_combined_root=$(mktemp -d "${PWD}/.firestaff-dm1-platforms.XXXXXX")
    ln -s "$dm1_towns_archive" "$dm1_combined_root/$(basename "$dm1_towns_archive")"
    ln -s "$dm1_pc_archive" "$dm1_combined_root/$(basename "$dm1_pc_archive")"
    if [ -f "$dm1_pc98_archive" ]; then
        ln -s "$dm1_pc98_archive" "$dm1_combined_root/$(basename "$dm1_pc98_archive")"
    fi
    dm1_auto_multi=$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
        --game dm1 --data-dir "$dm1_combined_root" \
        --verbose --boot-probe --boot-probe-frames 0 2>&1) || {
        printf '%s\n' "$dm1_auto_multi" >&2
        exit 1
    }
    case "$dm1_auto_multi" in
        *"selected game=dm1 platform=FM Towns edition="*) ;;
        *) echo "FAIL: DM1 AUTO did not prefer FM Towns when PC media was also present" >&2; exit 1 ;;
    esac
    case "$dm1_auto_multi" in
        *"platform=PC-98"*|*"PC-98 edition="*)
            echo "FAIL: unsupported DM1 PC-98 media was surfaced by the launcher" >&2
            exit 1
            ;;
    esac
    dm1_pc_multi=$(SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
        --game dm1 --platform pc --data-dir "$dm1_combined_root" \
        --verbose --boot-probe --boot-probe-frames 0 2>&1) || {
        printf '%s\n' "$dm1_pc_multi" >&2
        exit 1
    }
    case "$dm1_pc_multi" in
        *"selected game=dm1 platform=PC edition="*) ;;
        *) echo "FAIL: explicit DM1 PC selection was overridden by FM Towns AUTO" >&2; exit 1 ;;
    esac
    echo "PASS: DM1 AUTO prefers FM Towns over PC and ignores unsupported PC-98 media"
fi

# macOS data folders selected in Finder may use an uppercase game name even
# though Firestaff's installed folders are documented in lowercase. When an
# interactive menu starts from that selected leaf, it must scan the parent
# collection so sibling games remain available. Stage only the selected
# authentic archives: scanning unrelated installed editions makes this path
# regression depend on the size of a developer's complete media collection.
# No game data is copied or synthesized.
uppercase_game_root=$(mktemp -d "${PWD}/.firestaff-uppercase-game-leaf.XXXXXX")
uppercase_data_root="$uppercase_game_root/data"
mkdir -p "$uppercase_data_root/DM1"
uppercase_expected_games=
for game_id in dm1 csb dm2; do
    case "$game_id" in
        dm1) leaf_name=DM1; selected_archive=$dm1_towns_archive ;;
        csb) leaf_name=csb; selected_archive=$csb_towns_archive ;;
        dm2) leaf_name=dm2; selected_archive=$towns_archive ;;
    esac
    if [ -f "$selected_archive" ]; then
        mkdir -p "$uppercase_data_root/$leaf_name"
        ln -s "$selected_archive" \
            "$uppercase_data_root/$leaf_name/$(basename "$selected_archive")"
        uppercase_expected_games="$uppercase_expected_games $game_id"
    fi
done
uppercase_leaf_menu=$(FIRESTAFF_CONFIG_PATH="$uppercase_game_root/menu.toml" \
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$firestaff_cli" \
    --menu --game dm1 --data-dir "$uppercase_data_root/DM1/" --debug --verbose \
    --duration 1000 2>&1) || {
    printf '%s\n' "$uppercase_leaf_menu" >&2
    exit 1
}
for game_id in $uppercase_expected_games; do
    if ! printf '%s\n' "$uppercase_leaf_menu" | \
           grep -Fq "firestaff: $game_id available=yes"; then
        printf '%s\n' "$uppercase_leaf_menu" >&2
        printf 'FAIL: uppercase DM1 data leaf hid sibling %s media from the start menu\n' \
            "$game_id" >&2
        exit 1
    fi
done
echo "PASS: uppercase DM1 menu selection reports authentic availability:$uppercase_expected_games"

# An offline remembered root must not block authenticated fallback media or
# be replaced by that fallback in the user's saved selection.
if [ -f "$dm1_pc_archive" ]; then
    for offline_leaf in external-originals collection/dm1; do
        offline_home=$(mktemp -d "${PWD}/.firestaff-offline-root.XXXXXX")
        offline_default="$offline_home/.firestaff/data"
        offline_selected="$offline_home/$offline_leaf"
        mkdir -p "$offline_default/dm1" "$offline_selected"
        ln -s "$dm1_pc_archive" "$offline_default/dm1/$(basename "$dm1_pc_archive")"
        run_offline_profile() {
            HOME="$offline_home" USERPROFILE="$offline_home" \
            XDG_CONFIG_HOME="$offline_home" APPDATA="$offline_home" \
            FIRESTAFF_CONFIG_PATH="$offline_home/config.toml" \
            FIRESTAFF_ORIGINALS_DIR="$offline_default" FIRESTAFF_DATA= \
            FIRESTAFF_AUTOTEST_ENTRANCE_INPUT=key:return \
            FIRESTAFF_AUTOTEST_SELECTOR_INPUT=key:return \
            FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$offline_home/runtime.json" \
            SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
                "$firestaff_cli" "$@"
        }
        run_offline_profile --menu --game dm1 --data-dir "$offline_selected" \
            --duration 1000 --verbose >"$offline_home/selected.log" 2>&1
        offline_selection=$(grep '^data_dir = ' "$offline_home/config.toml")
        case "$offline_selection" in
            *"$offline_leaf"*) ;;
            *) echo "FAIL: original fallback setup lost selected root" >&2; exit 1 ;;
        esac
        rmdir "$offline_selected"
        run_offline_profile --menu --duration 1000 --verbose \
            >"$offline_home/offline-menu.log" 2>&1
        grep -Fq 'firestaff: dm1 available=yes' "$offline_home/offline-menu.log" || {
            cat "$offline_home/offline-menu.log" >&2
            echo "FAIL: offline remembered root hid authentic default DM1 media" >&2
            exit 1
        }
        # Diagnostic startup must admit the same authenticated ZIP fallback
        # as ordinary startup, even without an explicit --data-dir.
        run_offline_profile --game dm1 --presentation-mode v1 --verbose --debug \
            --boot-probe --boot-probe-frames 0 \
            >"$offline_home/offline-probe.log" 2>&1 || {
            cat "$offline_home/offline-probe.log" >&2
            echo "FAIL: diagnostic startup rejected authentic fallback ZIP media" >&2
            exit 1
        }
        grep -F 'FIRESTAFF BOOT PROBE READY: gameId=dm1 ' "$offline_home/offline-probe.log" |
            grep -F 'assetMd5=fa6b1aa29e191418713bf2cda93d962e ' |
            grep -F "dataDir=$offline_default/dm1/$(basename "$dm1_pc_archive")::" |
            grep -E '(::|/)DATA/GRAPHICS[.]DAT ' |
            grep -Fq 'levelLoaded=1 ' || {
            cat "$offline_home/offline-probe.log" >&2
            echo "FAIL: diagnostic startup selected a different DM1 source" >&2
            exit 1
        }
        run_offline_profile --game dm1 --presentation-mode v1 --verbose --debug --duration 20000 \
            --script wait-game-runtime,up \
            >"$offline_home/offline-runtime.log" 2>&1 || {
            cat "$offline_home/offline-runtime.log" >&2
            exit 1
        }
        grep -Fq 'startup-source-frame game=dm1 platform=pc34' "$offline_home/offline-runtime.log" || {
            cat "$offline_home/offline-runtime.log" >&2
            echo "FAIL: authentic fallback did not select PC media" >&2
            exit 1
        }
        grep -Eq 'dm1-motion-present .*moved=1' "$offline_home/offline-runtime.log" || {
            cat "$offline_home/offline-runtime.log" >&2
            if [ -f "$offline_home/runtime.json" ]; then cat "$offline_home/runtime.json" >&2; fi
            echo "FAIL: authentic fallback did not present an accepted DM1 movement" >&2
            exit 1
        }
        if [ "$offline_selection" != "$(grep '^data_dir = ' "$offline_home/config.toml")" ] ||
           [ -e "$offline_selected" ]; then
            echo "FAIL: authentic default fallback forgot or recreated the offline selection" >&2
            exit 1
        fi
        echo "PASS: authentic DM1 PC menu/CLI fallback preserves offline selection ($offline_leaf)"
        rm -rf "$offline_home"
        offline_home=
    done
fi

echo "PASS: original-media startup diagnostics and FM Towns defaults"
