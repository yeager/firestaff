#!/usr/bin/env bash
# Run a GNU ld --wrap instrumented CSB GL probe with model failures injected.
# Arguments are probe, DUNGEON.DAT, GRAPHICS.DAT, executable and log directory.
set -euo pipefail
if [ "$#" -ne 5 ]; then
    echo "Usage: $0 PROBE DUNGEON GRAPHICS GAME_EXE LOG_DIR" >&2
    exit 2
fi
probe=$1
dungeon=$2
graphics=$3
game=$4
logs=$5
mkdir -p "$logs"
for model in key coin waterskin scroll shield helmet boots mail plate gauntlets greaves jerkin closed-helmet robe crown sandals upright-boots halter boulder compass firestaff torch lit-torch; do
    set +e
    CSB_FAIL_TEMPLATE="$model" "$probe" "$dungeon" "$graphics" "$game" \
        --all-floor >"$logs/$model.log" 2>&1
    result=$?
    set -e
    if [ "$result" -ne 1 ] ||
       ! grep -q "Injected CSB $model model failure" "$logs/$model.log" ||
       grep -q 'ERROR: AddressSanitizer' "$logs/$model.log"; then
        echo "Unexpected result for $model, exit $result" >&2
        exit 1
    fi
    echo "$model failure rejected cleanly"
done
