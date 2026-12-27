#!/usr/bin/env bash
set -euo pipefail
. "$(dirname "$0")/lib/portable_sha256.sh"
app=${1:?usage: test_dm2_v1_loose_owner_real_media.sh <firestaff> <stage-probe> <data-root>}
stage_probe=${2:?missing native staging probe}
data_root=${3:?missing data root}
[[ -x "$app" ]] || exit 77
[[ -d "$data_root" ]] || { echo "SKIP: original game-data root is unavailable"; exit 77; }
data_root=$(cd "$data_root" && pwd)
platforms=(pc mac fm-towns amiga)
files=('Dungeon-Master-II-Skullkeep_DOS_EN.zip' 'Dungeon-Master-II-Skullkeep_Mac_EN (1).zip' 'Dungeon-Master-II-Skullkeep_FM-Towns_JA.zip' 'Dungeon-Master-II-Skullkeep_Amiga_EN.zip')
hashes=(25247ede4dabb6a71e5dabdfbcd5907d 5cab25f6b975957eae4a203174e7f2a6 027ff3b8ddc2c4c4cdda7ada0b0bc46c 1c940ea95703eaea0ecdf84d17e954b9)
source_paths=()
for i in 0 2 3; do
    source_paths[$i]="$data_root/dm2/${files[$i]}"
    [[ -f "${source_paths[$i]}" ]] || { echo "SKIP: missing original ${files[$i]}"; exit 77; }
done
mac_loose_dir="$data_root/dm2/mac-en/Dungeon Master II/DMFiles"
mac_dungeon_source=""
if [[ -f "$mac_loose_dir/Graphics.dat" && -f "$mac_loose_dir/Dungeon.dat" ]]; then
    source_paths[1]="$mac_loose_dir/Graphics.dat"
    mac_dungeon_source="$mac_loose_dir/Dungeon.dat"
else
    source_paths[1]="$data_root/dm2/${files[1]}"
    [[ -f "${source_paths[1]}" ]] || { echo "SKIP: missing original Macintosh loose pair"; exit 77; }
fi
# A BIN/CUE-only ZIP is a disc image, not a directly readable loose-pair
# fixture. Prefer authenticated extracted DMFiles when present.
if [[ -z "$mac_dungeon_source" ]] && python3 - "${source_paths[1]}" <<'PY'
import sys
import zipfile

with zipfile.ZipFile(sys.argv[1]) as archive:
    members = [entry.filename.lower() for entry in archive.infolist()
               if not entry.is_dir()]
if members and all(name.endswith((".bin", ".cue")) for name in members):
    sys.exit(0)
sys.exit(1)
PY
then
    echo "SKIP: Macintosh archive contains a BIN/CUE disc image, not a loose pair"
    exit 77
fi
scratch_root=${FIRESTAFF_TEST_SCRATCH:-"$PWD/.codex-scratch"}
mkdir -p "$scratch_root"
scratch=$(mktemp -d "$scratch_root/dm2-loose-owner.XXXXXX")
cleanup() {
    rc=$?
    if [[ $rc != 0 ]]; then
        for log in "$scratch"/*.log; do [[ ! -f "$log" ]] || cat "$log" >&2; done
    fi
    if [[ ${FIRESTAFF_KEEP_TEST_SCRATCH:-0} == 1 ]]; then
        echo "TEST SCRATCH PRESERVED: $scratch"
    else rm -rf "$scratch"; fi
}
trap cleanup EXIT
unset FIRESTAFF_ENABLE_EXTERNAL_ARCHIVE_TOOLS FIRESTAFF_EXIT_AFTER_LAUNCH FIRESTAFF_DATA FIRESTAFF_ORIGINALS_DIR
before=()
for i in 0 1 2 3; do before[$i]=$(firestaff_sha256_file "${source_paths[$i]}"); done
if [[ -n "$mac_dungeon_source" ]]; then
    mac_dungeon_before=$(firestaff_sha256_file "$mac_dungeon_source")
fi

run_route() {
    local label=$1 platform=$2 selected_root=$3 alias_path=$4 hash=$5 route=$6
    local frames inputs menu_inputs
    case "$platform" in
        pc) frames=100; inputs=key:enter,key:enter,key:enter ;;
        mac) frames=500; inputs=key:enter,key:enter,click:100:60,up ;;
        fm-towns) frames=0; inputs=wait:8000,click:115:65,click:100:60 ;;
        amiga) frames=2000; inputs=key:enter,key:enter,key:enter ;;
    esac
    local home="$scratch/$label-$route-home" log="$scratch/$label-$route.log"
    mkdir -p "$home"
    local args=(--data-dir "$selected_root" --width 320 --height 200 --debug)
    if [[ "$route" != unscoped-menu ]]; then args+=(--game dm2); fi
    if [[ "$label" != mixed && "$route" != unscoped-menu ]]; then args+=(--platform "$platform"); fi
    if [[ "$route" = cli ]]; then
        unset FIRESTAFF_EXIT_AFTER_LAUNCH
        args+=(--boot-probe --boot-probe-frames "$frames" --script "$inputs" --boot-probe-expect-runtime --boot-probe-expect-level-loaded 1 --duration 0)
    else
        export FIRESTAFF_EXIT_AFTER_LAUNCH=1
        menu_inputs=key:enter,key:enter,key:enter
        if [[ "$route" = unscoped-menu ]]; then menu_inputs=key:down,key:down,$menu_inputs; fi
        args+=(--menu --script "$menu_inputs" --duration 10000)
    fi
    if ! HOME="$home" XDG_CONFIG_HOME="$home" APPDATA="$home" \
        FIRESTAFF_CONFIG_PATH="$home/config.toml" FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
        SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" "${args[@]}" >"$log" 2>&1; then
        echo "FAIL: loose-owner $label $route" >&2; exit 1
    fi
    grep -Fq "source=$alias_path" "$log"
    grep -Fq "inventory-file=dungeon matched source=$(dirname "$alias_path")/Level-layout.dat" "$log"
    if [[ "$route" = cli ]]; then
        grep -Fq "assetMd5=$hash" "$log"
        grep -Fq 'phase=dm2-runtime' "$log"
        grep -Fq 'dm2RealAssets=1' "$log"
        grep -Fq 'dm2NoCoreFallbacks=1' "$log"
        grep -Fq 'dm2FallbackDraws=0' "$log"
    else
        grep -Fq 'launch phase=game-handoff mode=menu game=dm2' "$log"
    fi
    echo "PASS: loose owner $label $route retains authentic alias ownership"
}

for i in 0 1 2 3; do
    platform=${platforms[$i]}
    selected_root="$scratch/$platform/data"
    mkdir -p "$selected_root"
    "$stage_probe" "${source_paths[$i]}" "$selected_root" "$i"
    alias_path="$selected_root/Maze-art.dat"
    for selected in "$selected_root" "$alias_path"; do
        if [[ "$selected" = "$selected_root" ]]; then suffix=directory; else suffix=file; fi
        for route in cli menu unscoped-menu; do
            run_route "$platform-$suffix" "$platform" "$selected" "$alias_path" "${hashes[$i]}" "$route"
        done
    done
    # A genuine dungeon in a child directory is a different install owner.
    # Moving unchanged original bytes must reject, even when generic recursive
    # discovery can still find both hashes below the selected root.
    mkdir -p "$selected_root/neighbour"
    mv "$selected_root/Level-layout.dat" "$selected_root/neighbour/Level-layout.dat"
    for selected in "$selected_root" "$alias_path"; do
        home="$scratch/$platform-negative-$(basename "$selected")-home"
        mkdir -p "$home"
        log="$scratch/$platform-negative-$(basename "$selected").log"
        unset FIRESTAFF_EXIT_AFTER_LAUNCH
        if HOME="$home" XDG_CONFIG_HOME="$home" APPDATA="$home" \
            FIRESTAFF_CONFIG_PATH="$home/config.toml" \
            SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
            "$app" --game dm2 --platform "$platform" --data-dir "$selected" \
            --boot-probe --boot-probe-frames 0 --duration 0 --debug >"$log" 2>&1; then
            echo "FAIL: $platform admitted a dungeon from a child install" >&2; exit 1
        fi
        if grep -Fq 'phase=dm2-runtime' "$log"; then
            echo "FAIL: $platform mixed loose owners" >&2; exit 1
        fi
    done
    cp -p "$selected_root/neighbour/Level-layout.dat" "$selected_root/Level-layout.dat"
    # The child directory was created before this restored parent payload.
    # Generic recursive inventory can prime the child's hash first; a depth0
    # companion lookup must bypass that cache hit and find the actual sibling.
    run_route "$platform-cache-recovery" "$platform" "$selected_root" \
        "$alias_path" "${hashes[$i]}" cli
done
# Choose the orphan using the production finder's actual encounter order,
# rather than relying on filesystem insertion order or lexicographic names.
for i in 0 1 2 3; do
    platform=${platforms[$i]}
    collection="$scratch/$platform-two-copy/data"
    mkdir -p "$collection/copy-a" "$collection/copy-b"
    for copy in copy-a copy-b; do
        cp -p "$scratch/$platform/data/Maze-art.dat" "$collection/$copy/Maze-art.dat"
    done
    owners=$("$stage_probe" --orphan-order "$collection" "$i")
    orphan=${owners%%$'\n'*}
    complete=${owners#*$'\n'}
    cp -p "$scratch/$platform/data/Level-layout.dat" "$(dirname "$complete")/Level-layout.dat"
    for route in cli menu unscoped-menu; do
        run_route "$platform-orphan-first" "$platform" "$collection" \
            "$complete" "${hashes[$i]}" "$route"
    done
    # Native archive publishers must not override the selected loose orphan.
    # Add the unchanged canonical original only after collection positives.
    ln -s "$data_root/dm2/${files[$i]}" "$(dirname "$orphan")/${files[$i]}"
    for route in cli menu unscoped-menu; do
        home="$scratch/$platform-selected-orphan-$route-home"
        mkdir -p "$home"
        log="$scratch/$platform-selected-orphan-$route.log"
        args=(--data-dir "$orphan" --width 320 --height 200 --debug --duration 10000)
        if [[ "$route" != unscoped-menu ]]; then args+=(--game dm2 --platform "$platform"); fi
        if [[ "$route" = cli ]]; then
            unset FIRESTAFF_EXIT_AFTER_LAUNCH
            args+=(--boot-probe --boot-probe-frames 0)
        else
            export FIRESTAFF_EXIT_AFTER_LAUNCH=1
            inputs=key:enter,key:enter,key:enter
            if [[ "$route" = unscoped-menu ]]; then inputs=key:down,key:down,$inputs; fi
            args+=(--menu --script "$inputs")
        fi
        if HOME="$home" XDG_CONFIG_HOME="$home" APPDATA="$home" \
            FIRESTAFF_CONFIG_PATH="$home/config.toml" FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
            SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
            "$app" "${args[@]}" >"$log" 2>&1; then
            echo "FAIL: $platform $route selected orphan borrowed a complete sibling" >&2; exit 1
        else
            rc=$?
            if [[ "$rc" != 1 ]]; then
                echo "FAIL: $platform $route unexpected rejection status $rc" >&2; exit 1
            fi
        fi
        if [[ "$route" = cli ]]; then
            grep -Fq 'game unavailable for --game: dm2' "$log"
        else
            grep -Fq 'launch smoke failed: no launch reached before exit' "$log"
        fi
        if grep -Eq 'launch phase=game-handoff.*game=dm2|phase=dm2-runtime' "$log"; then
            echo "FAIL: $platform $route selected orphan changed owner" >&2; exit 1
        fi
    done
    # Genuine, byte-identical path copies exercise the bounded overflow gate.
    capacity_root="$scratch/$platform-capacity"
    mkdir -p "$capacity_root"
    for ((copy=0; copy<257; ++copy)); do
        ln "$scratch/$platform/data/Maze-art.dat" "$capacity_root/Copy-$copy.dat"
    done
    cp -p "$scratch/$platform/data/Level-layout.dat" "$capacity_root/Level-layout.dat"
    "$stage_probe" --capacity "$capacity_root" "$i"
    echo "PASS: $platform orphan-first recovery, selected orphan rejection and capacity boundary"
done
# A mixed collection still defaults to Towns, while an explicitly selected
# graphics payload retains its own edition despite the neighboring installs.
mkdir -p "$scratch/mixed/data"
for i in 0 1 2 3; do
    platform=${platforms[$i]}
    mkdir -p "$scratch/mixed/data/$platform"
    cp -p "$scratch/$platform/data/Maze-art.dat" "$scratch/mixed/data/$platform/Maze-art.dat"
    cp -p "$scratch/$platform/data/Level-layout.dat" "$scratch/mixed/data/$platform/Level-layout.dat"
done
for route in cli menu unscoped-menu; do
    run_route mixed fm-towns "$scratch/mixed/data" \
        "$scratch/mixed/data/fm-towns/Maze-art.dat" "${hashes[2]}" "$route"
done
for i in 1 3; do
    platform=${platforms[$i]}
    alias_path="$scratch/mixed/data/$platform/Maze-art.dat"
    for route in cli menu unscoped-menu; do
        run_route "$platform-selected-mixed" "$platform" "$alias_path" \
            "$alias_path" "${hashes[$i]}" "$route"
    done
done

# The English and French PC releases share DUNGEON.DAT but have distinct
# GRAPHICS.DAT identities. Keep both authentic loose graphics files beside
# each other, select the French version through the no-game launcher, and
# require M11's runtime receipt to retain that exact selected owner.
selected_language_root="$scratch/pc-two-languages/data"
selected_language_home="$scratch/pc-two-languages/home"
mkdir -p "$selected_language_root" "$selected_language_home"
python3 - "$data_root/dm2/${files[0]}" \
    "$data_root/dm2/Dungeon-Master-II-Skullkeep_DOS_FR.zip" \
    "$selected_language_root" <<'PY'
import pathlib
import sys
import zipfile

english, french, output = sys.argv[1:]
with zipfile.ZipFile(english) as archive:
    pathlib.Path(output, "GRAPHICS-EN.DAT").write_bytes(
        archive.read("data/graphics.dat"))
    english_dungeon = archive.read("data/dungeon.dat")
with zipfile.ZipFile(french) as archive:
    pathlib.Path(output, "GRAPHICS-FR.DAT").write_bytes(
        archive.read("data/graphics.dat"))
    if archive.read("data/dungeon.dat") != english_dungeon:
        raise SystemExit("FAIL: original PC EN/FR dungeon payloads differ")
pathlib.Path(output, "DUNGEON.DAT").write_bytes(english_dungeon)
PY
cat > "$selected_language_home/config.toml" <<'EOF'
game_2_architecture_index = 1
game_2_version_index = 2
EOF
selected_language_probe="$scratch/pc-two-languages/runtime.json"
selected_language_log="$scratch/pc-two-languages/menu.log"
unset FIRESTAFF_EXIT_AFTER_LAUNCH
if ! FIRESTAFF_CONFIG_PATH="$selected_language_home/config.toml" \
    FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$selected_language_probe" \
    FIRESTAFF_FAIL_IF_NO_LAUNCH=1 \
    HOME="$selected_language_home" XDG_CONFIG_HOME="$selected_language_home" \
    APPDATA="$selected_language_home" \
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
    --debug --data-dir "$selected_language_root" \
    --script 'wait-scan-complete,wait20,key:down,wait20,key:down,wait20,key:enter,wait20,key:enter,wait20,key:enter,wait:1000,key:enter,key:enter' \
    --duration 30000 >"$selected_language_log" 2>&1; then
    cat "$selected_language_log" >&2
    exit 1
fi
if ! grep -Fq \
    "launch phase=game-handoff mode=menu game=dm2 platform=PC edition=pc-fr source=$selected_language_root/GRAPHICS-FR.DAT" \
    "$selected_language_log"; then
    echo 'FAIL: launcher did not select the authentic PC French loose graphics file' >&2
    cat "$selected_language_log" >&2
    exit 1
fi
python3 - "$selected_language_probe" <<'PY'
import json
import sys

with open(sys.argv[1], encoding="utf-8") as probe_file:
    probe = json.load(probe_file)
if (probe.get("sourceId") != "dm2" or
        probe.get("bootAssetMd5") != "b4d733576ea60c41737f79f212faf528" or
        probe.get("startup", {}).get("phase") != "dm2-runtime" or
        probe.get("startup", {}).get("levelLoaded") != 1):
    raise SystemExit(
        "FAIL: selected PC French media did not own the loaded DM2 runtime: "
        + json.dumps(probe, sort_keys=True))
print("PASS: DM2 menu-selected PC French loose media owns the runtime beside PC English")
PY

for i in 0 1 2 3; do
    [[ "${before[$i]}" = "$(firestaff_sha256_file "${source_paths[$i]}")" ]]
done
if [[ -n "$mac_dungeon_source" ]]; then
    [[ "$mac_dungeon_before" = "$(firestaff_sha256_file "$mac_dungeon_source")" ]]
fi
unset FIRESTAFF_EXIT_AFTER_LAUNCH
echo 'PASS: original DM2 loose pair directory/file ownership across four platforms'
