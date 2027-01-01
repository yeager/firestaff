#!/bin/sh
# Continues a Backup RAM image that the original game wrote after its first
# dungeon.  Both files are the user's own and stay unchanged.
set -eu

player=$1
script=$2
data_root=${FIRESTAFF_WORKSPACE_DATA_DIR:-"$HOME/.firestaff/data"}
theron_root=${FIRESTAFF_THERON_DATA_DIR:-"$data_root/theron"}
bram=${FIRESTAFF_THERON_AUTHENTIC_PROGRESS_BRAM:-"$theron_root/theron-us-akutuba-complete-authentic.bram"}

[ -n "${FIRESTAFF_THERON_US_TRACK02:-}" ] && [ -f "$bram" ] || exit 77
sum() { cksum < "$1"; }
before=$(sum "$bram")
# The size and sum of the one capture this script was written for.
[ "$before" = "3522704272 2048" ] || {
    echo "FAIL: not the capture after Ak-Tu-Ba" >&2
    exit 1
}
save=$PWD/theron_original_save.bram
rm -f "$save"
cat "$bram" > "$save"
SAVE=$save "$player" "$script"
rm -f "$save" "$save.lock"
[ "$(sum "$bram")" = "$before" ] || {
    echo "FAIL: the capture was changed" >&2
    exit 1
}
