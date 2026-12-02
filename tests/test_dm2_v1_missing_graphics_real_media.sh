#!/usr/bin/env bash
set -euo pipefail

probe=${1:?usage: test_dm2_v1_missing_graphics_real_media.sh <probe> <app> <data-root>}
app=${2:?usage: test_dm2_v1_missing_graphics_real_media.sh <probe> <app> <data-root>}
data_root=${3:?usage: test_dm2_v1_missing_graphics_real_media.sh <probe> <app> <data-root>}
archive=${FIRESTAFF_DM2_DOS_ARCHIVE:-"$data_root/dm2/Dungeon-Master-II-Skullkeep_DOS_EN.zip"}

if [[ ! -x "$probe" || ! -x "$app" || ! -f "$archive" ]]; then
    echo 'SKIP: authentic DM2 DOS English archive is required'
    exit 77
fi

scratch_root=${FIRESTAFF_TEST_SCRATCH:-"$PWD/.codex-scratch"}
mkdir -p "$scratch_root"
scratch=$(mktemp -d "$scratch_root/dm2-missing-graphics-real.XXXXXX")
archive_hash_before=$(python3 - "$archive" <<'PY'
import hashlib
import pathlib
import sys

digest = hashlib.sha256()
with pathlib.Path(sys.argv[1]).open("rb") as stream:
    for chunk in iter(lambda: stream.read(1024 * 1024), b""):
        digest.update(chunk)
print(digest.hexdigest())
PY
)
cleanup() {
    python3 - "$scratch" <<'PY'
import pathlib, shutil, sys
shutil.rmtree(pathlib.Path(sys.argv[1]), ignore_errors=True)
PY
}
trap cleanup EXIT HUP INT TERM

python3 - "$archive" "$scratch" <<'PY'
import hashlib
import pathlib
import sys
import zipfile

archive = pathlib.Path(sys.argv[1])
target = pathlib.Path(sys.argv[2]) / "dm2" / "data" / "dungeon.dat"
with zipfile.ZipFile(archive) as source:
    original = source.read("data/dungeon.dat")
target.parent.mkdir(parents=True, exist_ok=True)
target.write_bytes(original)
if target.read_bytes() != original:
    raise SystemExit("FAIL: staged DUNGEON.DAT differs from the original archive member")
print(f"staged authentic DUNGEON.DAT sha256={hashlib.sha256(original).hexdigest()}")
PY

"$probe" "$scratch"
archive_hash_after=$(python3 - "$archive" <<'PY'
import hashlib
import pathlib
import sys

digest = hashlib.sha256()
with pathlib.Path(sys.argv[1]).open("rb") as stream:
    for chunk in iter(lambda: stream.read(1024 * 1024), b""):
        digest.update(chunk)
print(digest.hexdigest())
PY
)
if [[ "$archive_hash_before" != "$archive_hash_after" ]]; then
    echo 'FAIL: original DM2 DOS archive changed during the test' >&2
    exit 1
fi
echo 'PASS: original DM2 archive hash is unchanged'

direct_log="$scratch/direct-cli.log"
if FIRESTAFF_CONFIG_PATH="$scratch/firestaff.toml" \
   FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
   SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
   "$app" --debug --game dm2 --platform pc --data-dir "$scratch" \
       --boot-probe --duration 0 >"$direct_log" 2>&1; then
    echo 'FAIL: direct DM2 CLI accepted authentic DUNGEON.DAT without GRAPHICS.DAT' >&2
    cat "$direct_log" >&2
    exit 1
fi
for diagnostic in \
    'dm2 available=no' \
    'inventory-file=graphics missing' \
    'inventory-file=dungeon matched' \
    'game unavailable for --game: dm2'; do
    if ! grep -Fq "$diagnostic" "$direct_log"; then
        echo "FAIL: direct DM2 CLI did not report '$diagnostic'" >&2
        cat "$direct_log" >&2
        exit 1
    fi
done
if grep -Eq 'launch phase=game-handoff|phase=dm2-runtime' "$direct_log"; then
    echo 'FAIL: direct DM2 CLI entered runtime with missing GRAPHICS.DAT' >&2
    cat "$direct_log" >&2
    exit 1
fi
echo 'PASS: direct DM2 CLI rejects the authentic incomplete edition before runtime'
