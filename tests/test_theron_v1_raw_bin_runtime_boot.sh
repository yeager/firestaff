#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 1 ]]; then
    printf 'usage: %s <firestaff-binary>\n' "$0" >&2
    exit 2
fi

app=$1
data_root=${FIRESTAFF_THERON_RAW_BIN_ROOT:-"$HOME/.firestaff/data/theron"}
track02="$data_root/TQUS02.bin"
expected_md5=f23601102138f87c33025877767ebf76

# Track 02 alone boots the native runtime. Track 19 tables are bound only
# when the matching, separately authenticated companion is present.
track19_ready=0
track19_variant=0
if [[ -f "$data_root/TQUS19.iso" ||
      -f "$data_root/Dungeon Master - Theron's Quest (USA) (Track 19).bin" ]]; then
    track19_ready=1
    track19_variant=2
fi

if [[ ! -x "$app" ]]; then
    printf 'FAIL: Firestaff executable is unavailable: %s\n' "$app" >&2
    exit 1
fi
if [[ ! -f "$track02" ]]; then
    printf 'SKIP: authentic Theron USA raw Track 02 BIN is not staged\n'
    exit 77
fi

scratch_root=${FIRESTAFF_TEST_SCRATCH_ROOT:-"$PWD/build/test-scratch"}
mkdir -p "$scratch_root"
output=$(mktemp "$scratch_root/firestaff-theron-raw-bin.XXXXXX")
us_only_root=$(mktemp -d "$scratch_root/firestaff-theron-us-only.XXXXXX")
trap 'rm -f "$output"; rm -rf "$us_only_root"' EXIT
ln -s "$track02" "$us_only_root/TQUS02.bin"

SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
    --game theron \
    --theron-native us \
    --data-dir "$data_root" \
    --boot-probe \
    --boot-probe-frames 0 \
    --script 'enter,enter,down,down,down,down,down,down,enter,down,enter,tab' \
    --debug \
    --boot-probe-expect-runtime \
    --boot-probe-expect-level-loaded 1 \
    --boot-probe-expect-party 2,3,1 \
    --boot-probe-expect-champions 2 \
    --boot-probe-expect-asset-md5 "$expected_md5" \
    --boot-probe-expect-startup-active 0 \
    --duration 0 >"$output" 2>&1

if ! grep -Fq 'FIRESTAFF BOOT PROBE READY: gameId=theron' "$output" ||
   ! grep -Fq "assetMd5=$expected_md5" "$output" ||
   ! grep -Fq 'phase=theron-runtime' "$output" ||
   ! grep -Fq 'levelLoaded=1' "$output" ||
   ! grep -Fq 'party=2,3,1 champions=2' "$output" ||
   grep -Fq 'theronSourceObjects=0' "$output" ||
   ! grep -Eq 'theronSourceObjects=[1-9][0-9]*' "$output" ||
   ! grep -Fq 'theronDungeonLevelsLoaded=4' "$output" ||
   ! grep -Fq 'theronDungeonSourceHeaders=4' "$output" ||
   ! grep -Eq 'theronDungeonSourceNonzeroTiles=[1-9][0-9]*' "$output" ||
   ! grep -Fq 'theronActiveChampion=1' "$output" ||
   ! grep -Fq 'theronTrack01CddaReady=0' "$output" ||
   ! grep -Fq 'theronSpawnSourceAuthenticated=1' "$output" ||
   ! grep -Fq 'theronSpawnSourceVariant=2' "$output" ||
   ! grep -Fq 'theronTrack02ItemNameBanks=7' "$output" ||
   ! grep -Fq 'theronTrack02ItemNameVariant=2' "$output" ||
   ! grep -Fq "theronTrack19NameBankReady=$track19_ready" "$output" ||
   ! grep -Fq "theronTrack19NameVariant=$track19_variant" "$output" ||
   ! grep -Fq "theronTrack19ItemMappingProven=$track19_ready" "$output" ||
   grep -Eiq 'System Card|PCE Fast|Mednafen' "$output" ||
   grep -Fq 'deterministic fallback assets' "$output"; then
    cat "$output" >&2
    printf '%s\n' 'FAIL: authentic Theron USA raw BIN did not reach the native source-backed runtime route' >&2
    exit 1
fi

startup_script='enter,enter,down,down,down,down,down,down,enter,down,enter,tab'
run_pose_probe() {
    local destination=$1
    local script=$2
    local expected_party=$3
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
        --width 320 --height 224 \
        --game theron \
        --theron-native us \
        --data-dir "$data_root" \
        --boot-probe \
        --boot-probe-frames 0 \
        --script "$script" \
        --debug \
        --boot-probe-expect-runtime \
        --boot-probe-expect-level-loaded 1 \
        --boot-probe-expect-party "$expected_party" \
        --boot-probe-expect-champions 2 \
        --boot-probe-expect-asset-md5 "$expected_md5" \
        --boot-probe-expect-startup-active 0 \
        --duration 0 >"$destination" 2>&1
}

baseline_output=$(mktemp "$scratch_root/firestaff-theron-us-baseline.XXXXXX")
turn_output=$(mktemp "$scratch_root/firestaff-theron-us-turn.XXXXXX")
move_output=$(mktemp "$scratch_root/firestaff-theron-us-move.XXXXXX")
forward_blocked_output=$(mktemp "$scratch_root/firestaff-theron-us-forward-blocked.XXXXXX")
turn_left_output=$(mktemp "$scratch_root/firestaff-theron-us-turn-left.XXXXXX")
keyboard_right_output=$(mktemp "$scratch_root/firestaff-theron-us-keyboard-right.XXXXXX")
keyboard_left_output=$(mktemp "$scratch_root/firestaff-theron-us-keyboard-left.XXXXXX")
turn_alias_left_output=$(mktemp "$scratch_root/firestaff-theron-us-turn-alias-left.XXXXXX")
turn_alias_right_output=$(mktemp "$scratch_root/firestaff-theron-us-turn-alias-right.XXXXXX")
forward_alias_keypad_output=$(mktemp "$scratch_root/firestaff-theron-us-forward-alias-keypad.XXXXXX")
mouse_turn_left_output=$(mktemp "$scratch_root/firestaff-theron-us-mouse-turn-left.XXXXXX")
mouse_turn_right_output=$(mktemp "$scratch_root/firestaff-theron-us-mouse-turn-right.XXXXXX")
mouse_forward_output=$(mktemp "$scratch_root/firestaff-theron-us-mouse-forward.XXXXXX")
mouse_back_output=$(mktemp "$scratch_root/firestaff-theron-us-mouse-back.XXXXXX")
mouse_step_pair_output=$(mktemp "$scratch_root/firestaff-theron-us-mouse-step-pair.XXXXXX")
mouse_next_output=$(mktemp "$scratch_root/firestaff-theron-us-mouse-next.XXXXXX")
mouse_wait_output=$(mktemp "$scratch_root/firestaff-theron-us-mouse-wait.XXXXXX")
mouse_unmapped_output=$(mktemp "$scratch_root/firestaff-theron-us-mouse-unmapped.XXXXXX")
mouse_item_drop_output=$(mktemp "$scratch_root/firestaff-theron-us-mouse-item-drop.XXXXXX")
trap 'rm -f "$output" "$baseline_output" "$turn_output" "$move_output" "$forward_blocked_output" "$turn_left_output" "$keyboard_right_output" "$keyboard_left_output" "$turn_alias_left_output" "$turn_alias_right_output" "$forward_alias_keypad_output" "$mouse_turn_left_output" "$mouse_turn_right_output" "$mouse_forward_output" "$mouse_back_output" "$mouse_step_pair_output" "$mouse_next_output" "$mouse_wait_output" "$mouse_unmapped_output" "$mouse_item_drop_output"; rm -rf "$us_only_root"' EXIT
# The authenticated US initializer reaches the first pad at (0,0),
# which sends the party to (2,3) facing east. Use open source tiles.
run_pose_probe "$baseline_output" "$startup_script" '2,3,1'
run_pose_probe "$turn_output" "$startup_script,key:e" '2,3,2'
run_pose_probe "$move_output" "$startup_script,down" '1,3,1'
run_pose_probe "$forward_blocked_output"     "$startup_script,up,wait:16,up" '3,3,1'
run_pose_probe "$turn_left_output" "$startup_script,key:q" '2,3,0'
run_pose_probe "$keyboard_right_output"     "$startup_script,down,wait:16,key:right" '1,4,1'
run_pose_probe "$keyboard_left_output"     "$startup_script,down,wait:16,key:right,wait:16,key:left" '1,3,1'
run_pose_probe "$turn_alias_left_output" "$startup_script,key:home" '2,3,0'
run_pose_probe "$turn_alias_right_output" "$startup_script,key:kp6" '2,3,2'
# Turn away from the source teleporter before testing forward aliases.
# Its delayed activation has a separate source timing boundary.
run_pose_probe "$forward_alias_keypad_output"     "$startup_script,down,wait:16,key:q,wait:16,key:kp8" '1,2,0'
run_pose_probe "$mouse_turn_left_output" "$startup_script,click:204:144" '2,3,0'
run_pose_probe "$mouse_turn_right_output" "$startup_script,click:292:144" '2,3,2'
run_pose_probe "$mouse_forward_output"     "$startup_script,down,wait:16,key:q,wait:16,click:248:144" '1,2,0'
run_pose_probe "$mouse_back_output" "$startup_script,click:248:163" '1,3,1'
run_pose_probe "$mouse_step_pair_output"     "$startup_script,down,wait:16,click:292:163,wait:16,click:204:163" '1,3,1'
run_pose_probe "$mouse_next_output" "$startup_script,click:204:182" '2,3,1'
run_pose_probe "$mouse_wait_output" "$startup_script,click:292:201" '2,3,1'
run_pose_probe "$mouse_unmapped_output" "$startup_script,click:100:80" '2,3,1'
# Walk to (3,5) facing south and reach the source item at (3,6).
run_pose_probe "$mouse_item_drop_output"     "$startup_script,key:w,wait:16,key:e,wait:16,key:w,wait:16,key:w,wait:16,click:248:182,click:292:182,click:204:201"     '3,5,2'
check_receipt() {
    local output=$1
    local expected=$2
    if ! grep -Fq "$expected" "$output"; then
        printf 'FAIL: missing receipt %s\n' "$expected" >&2
        cat "$output" >&2
        exit 1
    fi
}
check_receipt "$baseline_output" 'party=2,3,1 champions=2 runtimeTick=0'
check_receipt "$turn_output" 'party=2,3,2 champions=2 runtimeTick=0'
check_receipt "$move_output" 'party=1,3,1 champions=2 runtimeTick=1'
check_receipt "$forward_blocked_output" 'input=forward result=0 action="MOVE" outcome="BLOCKED"'
check_receipt "$turn_left_output" 'party=2,3,0 champions=2 runtimeTick=0'
check_receipt "$keyboard_right_output" 'outcome="THERON STEPPED RIGHT"'
check_receipt "$keyboard_left_output" 'outcome="THERON STEPPED LEFT"'
check_receipt "$turn_alias_left_output" 'party=2,3,0 champions=2 runtimeTick=0'
check_receipt "$turn_alias_right_output" 'party=2,3,2 champions=2 runtimeTick=0'
check_receipt "$forward_alias_keypad_output" 'input=forward result=1 action="MOVE" outcome="THERON ADVANCED"'
check_receipt "$mouse_turn_left_output" 'pointer-click point=204,132'
check_receipt "$mouse_turn_right_output" 'pointer-click point=292,132'
check_receipt "$mouse_forward_output" 'pointer-click point=248,132'
check_receipt "$mouse_back_output" 'pointer-click point=248,151'
check_receipt "$mouse_step_pair_output" 'outcome="THERON STEPPED RIGHT"'
check_receipt "$mouse_step_pair_output" 'outcome="THERON STEPPED LEFT"'
check_receipt "$mouse_next_output" 'theronActiveChampion=0'
check_receipt "$mouse_wait_output" 'party=2,3,1 champions=2 runtimeTick=1'
check_receipt "$mouse_unmapped_output" 'input=pointer-click point=100,68 result=0'
check_receipt "$mouse_item_drop_output" 'outcome="ITEM PICKED UP"'
check_receipt "$mouse_item_drop_output" 'outcome="BLUE PANTS"'
check_receipt "$mouse_item_drop_output" 'outcome="ITEM DROPPED"'

# A direct native launch also accepts the authenticated raw file path.
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app"     --game theron --theron-native us --data-dir "$track02"     --boot-probe --boot-probe-frames 0 --script "$startup_script"     --boot-probe-expect-runtime --boot-probe-expect-level-loaded 1     --boot-probe-expect-party 2,3,1 --boot-probe-expect-champions 2     --boot-probe-expect-asset-md5 "$expected_md5" --duration 0 >"$output" 2>&1
check_receipt "$output" "assetMd5=$expected_md5"

set +e
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
    --game theron --theron-native jp --data-dir "$us_only_root" \
    --boot-probe --duration 0 >"$output" 2>&1
wrong_region_rc=$?
set -e
if [[ $wrong_region_rc -ne 2 ]] ||
   ! grep -Fq 'that region' "$output"; then
    cat "$output" >&2
    printf '%s\n' 'FAIL: JP native selection borrowed the available USA Track 02' >&2
    exit 1
fi

printf '%s\n' 'PASS: authentic Theron USA raw BIN reaches runtime; keyboard movement/turning and mouse movement/champion/wait/pickup/item-select/drop match source-backed state'
