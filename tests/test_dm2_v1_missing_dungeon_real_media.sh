#!/usr/bin/env bash
set -euo pipefail
. "$(dirname "$0")/lib/portable_sha256.sh"

app=${1:?usage: test_dm2_v1_missing_dungeon_real_media.sh <firestaff> <data-root>}
data_root=${2:?usage: test_dm2_v1_missing_dungeon_real_media.sh <firestaff> <data-root>}
dos_archive=${FIRESTAFF_DM2_DOS_ARCHIVE:-"$data_root/dm2/Dungeon-Master-II-Skullkeep_DOS_EN.zip"}
mac_archive=${FIRESTAFF_DM2_MAC_ARCHIVE:-"$data_root/dm2/Dungeon-Master-II-Skullkeep_Mac_EN.zip"}

if [[ ! -x "$app" || ! -f "$dos_archive" || ! -f "$mac_archive" ]]; then
    echo 'SKIP: authentic DM2 DOS English and Macintosh English archives are required'
    exit 77
fi

scratch_root=${FIRESTAFF_TEST_SCRATCH:-"$PWD/.codex-scratch"}
mkdir -p "$scratch_root"
scratch=$(mktemp -d "$scratch_root/dm2-missing-dungeon-real.XXXXXX")
cleanup() {
    if [[ ${FIRESTAFF_KEEP_TEST_SCRATCH:-0} == 1 ]]; then
        echo "TEST SCRATCH PRESERVED: $scratch"
    else
        python3 - "$scratch" <<'PY'
import pathlib
import shutil
import sys

shutil.rmtree(pathlib.Path(sys.argv[1]), ignore_errors=True)
PY
    fi
}
trap cleanup EXIT HUP INT TERM

dos_archive_hash=$(firestaff_sha256_file "$dos_archive")
mac_archive_hash=$(firestaff_sha256_file "$mac_archive")

python3 - "$dos_archive" "$mac_archive" "$scratch" <<'PY'
import hashlib
import pathlib
import sys
import zipfile

dos_archive, mac_archive, scratch = map(pathlib.Path, sys.argv[1:])
scratch = pathlib.Path(scratch)

def original_member(archive, wanted):
    with zipfile.ZipFile(archive) as source:
        names = [name for name in source.namelist()
                 if pathlib.PurePosixPath(name).name.lower() == wanted.lower()]
        if len(names) != 1:
            raise SystemExit(
                f"FAIL: expected one original {wanted} in {archive.name}, got {names}")
        return source.read(names[0])

graphics = original_member(dos_archive, "GRAPHICS.DAT")
mac_dungeon = original_member(mac_archive, "DUNGEON.DAT")
identities = {
    "GRAPHICS.DAT": "25247ede4dabb6a71e5dabdfbcd5907d",
    "Macintosh DUNGEON.DAT": "719ae78bc124027806c65491a256827d",
}
for label, payload in (("GRAPHICS.DAT", graphics),
                       ("Macintosh DUNGEON.DAT", mac_dungeon)):
    actual = hashlib.md5(payload).hexdigest()
    if actual != identities[label]:
        raise SystemExit(
            f"SKIP: supplied {label} is not the authenticated English original ({actual})")

for case, include_mac_dungeon in (("graphics-only", False),
                                  ("foreign-mac-dungeon", True)):
    dm2_root = scratch / case / "data" / "dm2"
    dm2_root.mkdir(parents=True)
    (dm2_root / "GRAPHICS.DAT").write_bytes(graphics)
    if include_mac_dungeon:
        (dm2_root / "DUNGEON.DAT").write_bytes(mac_dungeon)
    print(f"staged authentic {case}: graphics={identities['GRAPHICS.DAT']}"
          + (f" dungeon={identities['Macintosh DUNGEON.DAT']}"
             if include_mac_dungeon else " dungeon=absent"))
PY

run_case() {
    local case_id=$1
    local case_root="$scratch/$case_id/data"
    local home="$scratch/$case_id/home"
    local direct_log="$scratch/$case_id/direct-cli.log"
    local menu_log="$scratch/$case_id/menu.log"
    mkdir -p "$home"

    if FIRESTAFF_CONFIG_PATH="$home/direct-config.toml" \
       FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
       HOME="$home" XDG_CONFIG_HOME="$home" APPDATA="$home" \
       SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
       "$app" --debug --game dm2 --platform pc --data-dir "$case_root" \
           --boot-probe --duration 0 >"$direct_log" 2>&1; then
        echo "FAIL: direct DM2 CLI accepted $case_id media" >&2
        cat "$direct_log" >&2
        return 1
    fi

    FIRESTAFF_CONFIG_PATH="$home/menu-config.toml" \
    HOME="$home" XDG_CONFIG_HOME="$home" APPDATA="$home" \
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
        "$app" --debug --data-dir "$case_root" \
        --script 'wait-scan-complete,wait20,key:down,wait20,key:down,wait20,key:enter' \
        --duration 10000 >"$menu_log" 2>&1 || {
            cat "$menu_log" >&2
            return 1
        }

    for log in "$direct_log" "$menu_log"; do
        for required in \
            'dm2 available=no' \
            'dm2 inventory-file=graphics matched' \
            'dm2 inventory-file=dungeon missing'; do
            if ! grep -Fq "$required" "$log"; then
                echo "FAIL: $case_id log omits '$required'" >&2
                cat "$log" >&2
                return 1
            fi
        done
        if grep -Fq 'launch phase=game-handoff' "$log" ||
           grep -Fq 'phase=dm2-runtime' "$log"; then
            echo "FAIL: $case_id DM2 media reached runtime" >&2
            cat "$log" >&2
            return 1
        fi
    done
    for required in \
        'startup game=dm2 mode=direct platform=PC' \
        'game unavailable for --game: dm2'; do
        if ! grep -Fq "$required" "$direct_log"; then
            echo "FAIL: $case_id direct CLI did not report '$required'" >&2
            cat "$direct_log" >&2
            return 1
        fi
    done
    for required in \
        'startup game=none mode=menu' \
        'game=dm2 available=0'; do
        if ! grep -Fq "$required" "$menu_log"; then
            echo "FAIL: $case_id menu did not report '$required'" >&2
            cat "$menu_log" >&2
            return 1
        fi
    done
    echo "PASS: $case_id keeps DM2 unavailable in the menu and rejects direct CLI launch"
}

run_case graphics-only
run_case foreign-mac-dungeon

if [[ $(firestaff_sha256_file "$dos_archive") != "$dos_archive_hash" ||
      $(firestaff_sha256_file "$mac_archive") != "$mac_archive_hash" ]]; then
    echo 'FAIL: an original DM2 archive changed during the test' >&2
    exit 1
fi

echo 'PASS: original DM2 DOS and Macintosh archives remain unchanged'
