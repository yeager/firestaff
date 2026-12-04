#!/usr/bin/env bash
set -euo pipefail
. "$(dirname "$0")/lib/portable_sha256.sh"
if [[ $# -lt 1 || $# -gt 3 ]]; then
    printf 'usage: %s <firestaff> [original-PC34-install-directory] [original-PC34-zip]\n' "$0" >&2
    exit 2
fi
app=$1
original=${2:-${FIRESTAFF_DM1_PC34_LOOSE_INSTALL:-}}
archive=${3:-${FIRESTAFF_DM1_PC34_ARCHIVE:-}}
if [[ ! -x "$app" ]] || ! command -v python3 >/dev/null 2>&1; then
    echo 'SKIP: Firestaff or Python 3 is unavailable'
    exit 77
fi
scratch_root=${FIRESTAFF_TEST_SCRATCH:-"$PWD/.codex-scratch"}
mkdir -p "$scratch_root"
scratch=$(mktemp -d "$scratch_root/dm1-pc34-loose-startup.XXXXXX")
cleanup() {
    rc=$?
    if [[ $rc != 0 ]]; then
        for log in "$scratch"/*.log; do [[ ! -f "$log" ]] || cat "$log" >&2; done
    fi
    if [[ ${FIRESTAFF_KEEP_TEST_SCRATCH:-0} == 1 ]]; then
        echo "TEST SCRATCH PRESERVED: $scratch"
    else
        rm -rf "$scratch"
    fi
}
trap cleanup EXIT
archive_hash_before=
if [[ ! -d "$original" ]]; then
    if [[ -z "$archive" || ! -f "$archive" ]]; then
        echo 'SKIP: original PC34 loose installation or ZIP archive is unavailable'
        exit 77
    fi
    archive_hash_before=$(firestaff_sha256_file "$archive")
    mkdir -p "$scratch/extracted"
    python3 - "$archive" "$scratch/extracted" <<'PYZIP'
import pathlib
import stat
import struct
import sys
import zipfile

archive, destination = map(pathlib.Path, sys.argv[1:])
root = destination.resolve()
local_names = {}
with zipfile.ZipFile(archive) as source:
    for member in source.infolist():
        # This original DOS ZIP stores backslashes in local headers and
        # forward slashes in its central directory. Read each member by its
        # central-directory record, accepting the local spelling only after
        # verifying its normalized path is identical.
        normalized = member.filename.replace("\\", "/")
        relative = pathlib.PurePosixPath(normalized)
        if relative.is_absolute() or any(part in ("", ".", "..") for part in relative.parts):
            raise SystemExit(f"FAIL: unsafe path in original PC34 archive: {member.filename!r}")
        with open(archive, "rb") as raw:
            raw.seek(member.header_offset)
            header = raw.read(30)
            if len(header) != 30 or header[:4] != b"PK\x03\x04":
                raise SystemExit(f"FAIL: invalid local header in original PC34 archive: {member.filename!r}")
            name_length, extra_length = struct.unpack_from("<HH", header, 26)
            local_name = raw.read(name_length).decode("utf-8")
            raw.seek(extra_length, 1)
        if local_name.replace("\\", "/") != normalized:
            raise SystemExit(f"FAIL: conflicting path in original PC34 archive: {member.filename!r}")
        local_names[member.header_offset] = local_name
        target = (destination / pathlib.Path(*relative.parts)).resolve()
        if target != root and root not in target.parents:
            raise SystemExit(f"FAIL: unsafe path in original PC34 archive: {member.filename!r}")
        if stat.S_ISLNK(member.external_attr >> 16):
            raise SystemExit(f"FAIL: symlink in original PC34 archive: {member.filename!r}")
    for member in source.infolist():
        normalized = member.filename.replace("\\", "/")
        target = destination.joinpath(*pathlib.PurePosixPath(normalized).parts)
        if member.is_dir():
            target.mkdir(parents=True, exist_ok=True)
            continue
        target.parent.mkdir(parents=True, exist_ok=True)
        # zipfile normally rejects this archive's intentional DOS separator
        # difference. Point its consistency check at the verified local name.
        member.orig_filename = local_names[member.header_offset]
        with source.open(member) as data, target.open("wb") as output:
            output.write(data.read())
PYZIP
    original=$scratch/extracted
fi
if [[ ! -d "$original" ]]; then
    echo 'SKIP: original PC34 loose installation is unavailable'
    exit 77
fi
unset FIRESTAFF_DATA FIRESTAFF_ORIGINALS_DIR FIRESTAFF_EXIT_AFTER_LAUNCH FIRESTAFF_ENABLE_EXTERNAL_ARCHIVE_TOOLS
python3 - "$original" "$scratch" <<'PYDATA'
import hashlib
import json
import pathlib
import shutil
import sys

original, root = map(pathlib.Path, sys.argv[1:])
expected = {
    "DATA/GRAPHICS.DAT": (363417, "fa6b1aa29e191418713bf2cda93d962e"),
    "DATA/DUNGEON.DAT": (33357, "766450c940651fc021c92fe5d0d0b3a6"),
    "SELECTOR": (15474, "165ae5438ce2686ae62f2fbb61f3e831"),
}
for name, (size, digest) in expected.items():
    data = (original / name).read_bytes()
    if len(data) != size or hashlib.md5(data).hexdigest() != digest:
        raise SystemExit(f"FAIL: authentic PC34 identity mismatch: {name}")
title = (original / "TITLE").read_bytes()
if len(title) != 12002 or hashlib.sha256(title).hexdigest() != "adc7f1916eeef343849f23c047977d307495b29793b796a54aa427ba71dd3745":
    raise SystemExit("FAIL: authentic PC34 TITLE identity mismatch")
manifest = {str(p.relative_to(original)): hashlib.sha256(p.read_bytes()).hexdigest()
            for p in original.rglob("*") if p.is_file()}
(root / "original-hashes.json").write_text(json.dumps(manifest), encoding="utf-8")
for fixture in ("canonical", "lower", "bad-title", "neighbor-selector",
                "renamed", "renamed-neighbor", "renamed-duplicates", "wrong-native"):
    shutil.copytree(original, root / fixture)
(root / "renamed/DATA/DUNGEON.DAT").rename(root / "renamed/DATA/Maze-world.bin")
(root / "renamed-neighbor/DATA/z-neighbor").mkdir()
(root / "renamed-neighbor/DATA/DUNGEON.DAT").rename(
    root / "renamed-neighbor/DATA/z-neighbor/Maze-world.bin")
(root / "renamed-duplicates/DATA/DUNGEON.DAT").rename(
    root / "renamed-duplicates/DATA/Maze-world.bin")
shutil.copyfile(root / "renamed-duplicates/DATA/Maze-world.bin",
                root / "renamed-duplicates/DATA/Other-world.bin")
(root / "wrong-native/DATA/DUNGEON.DAT").rename(root / "wrong-native/DATA/Maze-world.bin")
shutil.copyfile(original / "DATA/GRAPHICS.DAT", root / "wrong-native/DATA/DUNGEON.DAT")
(root / "lower/DATA").rename(root / "lower/data")
(root / "lower/TITLE").rename(root / "lower/Title")
(root / "lower/SELECTOR").rename(root / "lower/selector")
# An original SELECTOR is not a TITLE: its failed fingerprint must not borrow
# the valid original TITLE one level above the selected DATA directory.
shutil.copyfile(original / "SELECTOR", root / "bad-title/DATA/TITLE")
# An arbitrary graphics folder is not a DOS DATA layout. A valid neighboring
# SELECTOR must not replace its missing local companion after TITLE succeeds.
(root / "neighbor-selector/DATA").rename(root / "neighbor-selector/assets")
shutil.copyfile(original / "TITLE", root / "neighbor-selector/assets/TITLE")
PYDATA
run_route() {
    local label=$1 media=$2 route=$3
    local home="$scratch/$label-home"
    local args=(--game dm1 --platform pc --data-dir "$media" --debug)
    mkdir -p "$home"
    if [[ "$route" = menu ]]; then
        args+=(--menu --script wait20,enter,wait20,enter,wait20,enter)
    fi
    if [[ -n ${4:-} ]]; then args+=(--width 320 --height 200 --script "$4"); fi
    HOME="$home" XDG_CONFIG_HOME="$home" APPDATA="$home" \
    FIRESTAFF_CONFIG_PATH="$home/config.toml" FIRESTAFF_AUTOTEST=1 \
    FIRESTAFF_FAIL_IF_NO_LAUNCH=1 SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
        "$app" "${args[@]}" --duration 12000 >"$scratch/$label.log" 2>&1
}
require_startup() {
    local label=$1 graphics=$2
    for expected in \
        'startup-source-complete game=dm1 platform=pc34 phase=anim-title frames=53' \
        'startup-source-complete game=dm1 platform=pc34 phase=selector ' \
        'frames=32 source-vblanks=32' 'handoff=fires command=enter' \
        'DM1 READY: gameId=dm1' 'level-loaded=1' "graphicsPath=$graphics"; do
        if ! grep -Fq "$expected" "$scratch/$label.log"; then
            printf 'FAIL: original PC34 %s lacks %s\n' "$label" "$expected" >&2
            exit 1
        fi
    done
}
if [[ ${FIRESTAFF_FOCUS_PC34_WRONG_NATIVE:-0} == 1 ]]; then
    if run_route wrong-native "$scratch/wrong-native/DATA" cli; then
        echo 'FAIL: PC34 accepted a renamed dungeon beside an invalid DUNGEON.DAT' >&2
        exit 1
    fi
    if grep -Fq 'DM1 READY:' "$scratch/wrong-native.log"; then
        echo 'FAIL: conflicting PC34 dungeon reached runtime' >&2
        exit 1
    fi
    echo 'PASS: PC34 rejects an invalid named dungeon despite a valid renamed sibling'
    exit 0
fi
for route in cli menu; do
    run_route "canonical-$route" "$scratch/canonical/DATA" "$route"
    require_startup "canonical-$route" "$scratch/canonical/DATA/GRAPHICS.DAT"
    run_route "lower-$route" "$scratch/lower/data" "$route"
    require_startup "lower-$route" "$scratch/lower/data/GRAPHICS.DAT"
    run_route "selected-file-$route" "$scratch/lower/data/GRAPHICS.DAT" "$route"
    require_startup "selected-file-$route" "$scratch/lower/data/GRAPHICS.DAT"
done
mkdir -p "$scratch/duplicates/z-complete"
cp "$scratch/canonical/DATA/GRAPHICS.DAT" "$scratch/duplicates/GRAPHICS.DAT"
cp -R "$scratch/canonical/"* "$scratch/duplicates/z-complete/"
for route in cli menu; do
    run_route "orphan-first-$route" "$scratch/duplicates" "$route"
    require_startup "orphan-first-$route" "$scratch/duplicates/z-complete/DATA/GRAPHICS.DAT"
    if run_route "selected-orphan-$route" "$scratch/duplicates/GRAPHICS.DAT" "$route"; then
        echo 'FAIL: explicit PC34 orphan borrowed neighboring dungeon' >&2; exit 1
    fi
    if grep -Fq 'DM1 READY:' "$scratch/selected-orphan-$route.log"; then exit 1; fi
done
for route in cli menu; do
    run_route "renamed-$route" "$scratch/renamed/DATA" "$route"
    require_startup "renamed-$route" "$scratch/renamed/DATA/GRAPHICS.DAT"
    if run_route "renamed-neighbor-$route" "$scratch/renamed-neighbor/DATA" "$route"; then
        echo 'FAIL: renamed PC34 dungeon borrowed from a subdirectory' >&2; exit 1
    fi
    if grep -Fq 'DM1 READY:' "$scratch/renamed-neighbor-$route.log"; then exit 1; fi
done
for fixture in renamed-duplicates wrong-native; do
    if run_route "$fixture" "$scratch/$fixture/DATA" cli; then
        echo 'FAIL: PC34 dungeon fallback accepted ambiguity or an invalid native file' >&2; exit 1
    fi
    if grep -Fq 'DM1 READY:' "$scratch/$fixture.log"; then exit 1; fi
done
run_route bad-title "$scratch/bad-title/DATA" cli
if grep -Fq 'phase=anim-title frames=53' "$scratch/bad-title.log"; then
    echo 'FAIL: invalid local TITLE borrowed a neighboring original' >&2
    exit 1
fi
grep -Fq 'reason=fingerprint-mismatch' "$scratch/bad-title.log"
run_route neighbor-selector "$scratch/neighbor-selector/assets" cli
grep -Fq 'phase=anim-title frames=53' "$scratch/neighbor-selector.log"
if grep -Fq 'startup-source-complete game=dm1 platform=pc34 phase=selector ' "$scratch/neighbor-selector.log"; then
    echo 'FAIL: missing SELECTOR borrowed outside its selected installation' >&2
    exit 1
fi
grep -Fq 'phase=selector reason=missing-or-unverified-source-media' "$scratch/neighbor-selector.log"
: >"$scratch/Case"
if [[ ! -e "$scratch/case" ]]; then
    rm "$scratch/Case"
    cp "$scratch/canonical/TITLE" "$scratch/canonical/DATA/TITLE"
    cp "$scratch/canonical/TITLE" "$scratch/canonical/DATA/title"
    run_route ambiguous-title "$scratch/canonical/DATA" cli
    grep -Eq 'startup-sibling-rejected .*wanted=TITLE .*reason=ambiguous' "$scratch/ambiguous-title.log"
    if grep -Fq 'phase=anim-title frames=53' "$scratch/ambiguous-title.log"; then
        echo 'FAIL: ambiguous TITLE borrowed its valid parent companion' >&2
        exit 1
    fi
    rm "$scratch/canonical/DATA/TITLE" "$scratch/canonical/DATA/title"
    cp "$scratch/canonical/SELECTOR" "$scratch/canonical/DATA/SELECTOR"
    cp "$scratch/canonical/SELECTOR" "$scratch/canonical/DATA/selector"
    run_route ambiguous-selector "$scratch/canonical/DATA" cli
    grep -Eq 'startup-sibling-rejected .*wanted=SELECTOR .*reason=ambiguous' "$scratch/ambiguous-selector.log"
    if grep -Fq 'startup-source-complete game=dm1 platform=pc34 phase=selector ' "$scratch/ambiguous-selector.log"; then
        echo 'FAIL: ambiguous SELECTOR borrowed its valid parent companion' >&2
        exit 1
    fi
    echo 'PASS: original PC34 ambiguous companions reject parent fallback'
else
    rm "$scratch/Case"
    echo 'SKIP: case-sensitive storage required for PC34 ambiguity subcases'
fi
# A fresh unblocked step closes the source input wait; it must not wait
# for the idle VBlank timeout after a turn. Compare keyboard and native PC
# C070 pointer routes with the same authentic initial Hall coordinates.
run_route motion-keyboard "$scratch/lower/data" cli 'wait20,left,right,up'
run_route motion-pointer "$scratch/lower/data" cli 'wait20,left,right,click:275:135'
for route in keyboard pointer; do
    require_startup "motion-$route" "$scratch/lower/data/GRAPHICS.DAT"
done
python3 - "$scratch" <<'PYMOTION'
import pathlib
import re
import sys
for route in ("keyboard", "pointer"):
    stages = []
    for line in pathlib.Path(sys.argv[1], f"motion-{route}.log").read_text().splitlines():
        if "startup-frame game=dm1" not in line or "phase=dm1-runtime " not in line:
            continue
        match = re.search(r"elapsed-ms=(\d+).*party=(\d+),(\d+) dir=(\d+)", line)
        if match:
            stages.append(tuple(map(int, match.groups())))
    turn = next((frame for frame in stages if frame[1:] == (1, 3, 1)), None)
    reset = next((frame for frame in stages if turn and frame[0] > turn[0] and frame[1:] == (1, 3, 2)), None)
    moved = next((frame for frame in stages if reset and frame[0] > reset[0] and frame[1:] == (1, 4, 2)), None)
    if not reset or not moved or moved[0] - reset[0] >= 100:
        raise SystemExit(f"FAIL: fresh original PC34 {route} step waited for idle tick: {stages}")
    print(f"PASS: original PC34 {route} turn-to-step presentation {moved[0] - reset[0]} ms")
PYMOTION
python3 - "$original" "$scratch/original-hashes.json" <<'PYHASH'
import hashlib
import json
import pathlib
import sys
original = pathlib.Path(sys.argv[1])
with open(sys.argv[2], encoding="utf-8") as stream:
    expected = json.load(stream)
actual = {str(p.relative_to(original)): hashlib.sha256(p.read_bytes()).hexdigest()
          for p in original.rglob("*") if p.is_file()}
if actual != expected:
    raise SystemExit("FAIL: original PC34 installation changed during startup checks")
PYHASH
if [[ -n "$archive_hash_before" ]]; then
    archive_hash_after=$(firestaff_sha256_file "$archive")
    if [[ "$archive_hash_before" != "$archive_hash_after" ]]; then
        echo 'FAIL: original PC34 archive changed during startup checks' >&2
        exit 1
    fi
fi
echo 'PASS: original PC34 loose startup path ownership'
