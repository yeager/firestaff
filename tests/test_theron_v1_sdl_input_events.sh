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
scratch_root=${FIRESTAFF_TEST_SCRATCH_ROOT:-"$PWD/build/test-scratch"}

if [[ ! -x "$app" ]]; then
    printf 'FAIL: Firestaff executable is unavailable: %s\n' "$app" >&2
    exit 1
fi
if [[ ! -f "$track02" ]]; then
    printf 'SKIP: authentic Theron USA raw Track 02 BIN is not staged\n'
    exit 77
fi

mkdir -p "$scratch_root"
held_probe=$(mktemp "$scratch_root/firestaff-theron-sdl-held.XXXXXX")
released_probe=$(mktemp "$scratch_root/firestaff-theron-sdl-released.XXXXXX")
keypad_left_probe=$(mktemp "$scratch_root/firestaff-theron-sdl-keypad-left.XXXXXX")
keypad_right_probe=$(mktemp "$scratch_root/firestaff-theron-sdl-keypad-right.XXXXXX")
panel_probe=$(mktemp "$scratch_root/firestaff-theron-sdl-panel.XXXXXX")
item_probe=$(mktemp "$scratch_root/firestaff-theron-sdl-item.XXXXXX")
side_probe=$(mktemp "$scratch_root/firestaff-theron-sdl-side-steps.XXXXXX")
action_probe=$(mktemp "$scratch_root/firestaff-theron-sdl-mouse-actions.XXXXXX")
left_turn_probe=$(mktemp "$scratch_root/firestaff-theron-sdl-left-turn.XXXXXX")
keyboard_action_probe=$(mktemp "$scratch_root/firestaff-theron-sdl-keyboard-actions.XXXXXX")
touch_forward_probe=$(mktemp "$scratch_root/firestaff-theron-sdl-touch-forward.XXXXXX")
touch_turn_probe=$(mktemp "$scratch_root/firestaff-theron-sdl-touch-turn.XXXXXX")
fractional_panel_probe=$(mktemp "$scratch_root/firestaff-theron-sdl-fractional-panel.XXXXXX")
popup_panel_probe=$(mktemp "$scratch_root/firestaff-theron-sdl-popup-panel.XXXXXX")
held_output=$(mktemp "$scratch_root/firestaff-theron-sdl-held-output.XXXXXX")
released_output=$(mktemp "$scratch_root/firestaff-theron-sdl-released-output.XXXXXX")
keypad_left_output=$(mktemp "$scratch_root/firestaff-theron-sdl-keypad-left-output.XXXXXX")
keypad_right_output=$(mktemp "$scratch_root/firestaff-theron-sdl-keypad-right-output.XXXXXX")
panel_output=$(mktemp "$scratch_root/firestaff-theron-sdl-panel-output.XXXXXX")
item_output=$(mktemp "$scratch_root/firestaff-theron-sdl-item-output.XXXXXX")
side_output=$(mktemp "$scratch_root/firestaff-theron-sdl-side-steps-output.XXXXXX")
action_output=$(mktemp "$scratch_root/firestaff-theron-sdl-mouse-actions-output.XXXXXX")
left_turn_output=$(mktemp "$scratch_root/firestaff-theron-sdl-left-turn-output.XXXXXX")
keyboard_action_output=$(mktemp "$scratch_root/firestaff-theron-sdl-keyboard-actions-output.XXXXXX")
touch_forward_output=$(mktemp "$scratch_root/firestaff-theron-sdl-touch-forward-output.XXXXXX")
touch_turn_output=$(mktemp "$scratch_root/firestaff-theron-sdl-touch-turn-output.XXXXXX")
fractional_panel_output=$(mktemp "$scratch_root/firestaff-theron-sdl-fractional-panel-output.XXXXXX")
popup_panel_output=$(mktemp "$scratch_root/firestaff-theron-sdl-popup-panel-output.XXXXXX")
touch_config=$(mktemp "$scratch_root/firestaff-theron-sdl-touch-config.XXXXXX")
fractional_config=$(mktemp "$scratch_root/firestaff-theron-sdl-fractional-config.XXXXXX")
popup_config=$(mktemp "$scratch_root/firestaff-theron-sdl-popup-config.XXXXXX")
printf 'touch_controls_index = 1\ninput_mode_index = 0\n' >"$touch_config"
printf 'touch_controls_index = 1\ninput_mode_index = 0\ngame_4_resolution = 4\n' >"$fractional_config"
printf 'touch_controls_index = 1\ninput_mode_index = 0\ngame_4_resolution = 4\n' >"$popup_config"
trap 'rm -f "$held_probe" "$released_probe" "$keypad_left_probe" "$keypad_right_probe" "$panel_probe" "$item_probe" "$side_probe" "$action_probe" "$left_turn_probe" "$keyboard_action_probe" "$touch_forward_probe" "$touch_turn_probe" "$held_output" "$released_output" "$keypad_left_output" "$keypad_right_output" "$panel_output" "$item_output" "$side_output" "$action_output" "$left_turn_output" "$keyboard_action_output" "$touch_forward_output" "$touch_turn_output" "$fractional_panel_probe" "$fractional_panel_output" "$popup_panel_probe" "$popup_panel_output" "$touch_config" "$fractional_config" "$popup_config"' EXIT

startup_script='enter,enter,down,down,down,down,down,down,enter,down,enter,tab'
run_event_route() {
    local probe=$1
    local output=$2
    local gameplay_events=$3
    local width=${4:-320}
    local height=${5:-224}
    local presentation_mode=${6:-v1}
    local config_path=${7:-$touch_config}
    local duration=${8:-2500}
    FIRESTAFF_AUTOTEST=1 \
    FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON="$probe" \
    FIRESTAFF_CONFIG_PATH="$config_path" \
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
        --width "$width" --height "$height" \
        --presentation-mode "$presentation_mode" \
        --game theron \
        --theron-native us \
        --data-dir "$data_root" \
        --debug \
        --lang en \
        --duration "$duration" \
        --script "$startup_script,wait-game-runtime,$gameplay_events" \
        >"$output" 2>&1
}

# The US initializer reaches (2,3) facing east. Exercise the normal
# SDL poll loop on the open source tiles around that arrival.
run_event_route "$held_probe" "$held_output"     'rightdown:40:40,key:right,rightup:40:40,wait:32'
run_event_route "$released_probe" "$released_output"     'key:down,wait:16,rightdown:40:40,rightup:40:40,key:right,wait:32'
run_event_route "$keypad_left_probe" "$keypad_left_output"     'key:down,wait:16,rightdown:40:40,key:kp1,wait:8'
run_event_route "$keypad_right_probe" "$keypad_right_output"     'key:down,wait:16,rightdown:40:40,key:kp3,wait:8'
run_event_route "$panel_probe" "$panel_output"     'click:204:144,click:204:144,click:248:144,wait:32'
# Walk to (3,5) facing south and reach the source item at (3,6).
# Script waits count host frames, while movement uses elapsed source time.
# Leave room for the 200 ms input cadence and for each SDL click to dispatch.
run_event_route "$item_probe" "$item_output" \
    'key:w,wait:32,key:e,wait:32,key:w,wait:32,key:w,wait:32,click:248:182,wait:4,click:292:182,wait:4,click:204:201,wait:32' \
    320 224 v1 "$touch_config" 8000
run_event_route "$side_probe" "$side_output"     'key:down,wait:16,click:292:163,wait:16,click:204:163,wait:32'
run_event_route "$action_probe" "$action_output"     'click:204:182,click:292:201,wait:8'
run_event_route "$left_turn_probe" "$left_turn_output"     'click:204:144,wait:8'
# Button I selects the hovered control. Exercise both keyboard aliases
# through the same source-backed turn controls used by mouse clicks.
run_event_route "$keyboard_action_probe" "$keyboard_action_output" \
    'key:tab,move:204:144,key:z,move:292:144,key:z,move:0:0,key:z,key:space,keydown:x,key:left,keyup:x,key:left,key:x,wait:8'
run_event_route "$touch_forward_probe" "$touch_forward_output" \
    'touch-swipe-up,wait:8'
run_event_route "$touch_turn_probe" "$touch_turn_output" \
    'touch-swipe-left,wait:8'
# Exercise both sides of the fractional first-row edge: target y=590 still
# samples source y=122, while y=591 samples the first control row at y=123.
run_event_route "$fractional_panel_probe" "$fractional_panel_output" \
    'click:729:590,click:729:591,wait:8' 1280 960 v21 "$fractional_config"
run_event_route "$popup_panel_probe" "$popup_panel_output" \
    'key:f10,click:729:591,wait:8' 1280 960 v21 "$popup_config"

python3 - "$held_probe" "$released_probe" "$keypad_left_probe" \
    "$keypad_right_probe" "$panel_probe" "$item_probe" \
    "$side_probe" "$action_probe" "$left_turn_probe" "$keyboard_action_probe" \
    "$touch_forward_probe" "$touch_turn_probe" "$fractional_panel_probe" \
    "$expected_md5" \
    "$keyboard_action_output" <<'PY'
import json
import re
import sys

held_path, released_path, keypad_left_path, keypad_right_path, panel_path, \
item_path, side_path, action_path, \
    left_turn_path, keyboard_action_path, touch_forward_path, touch_turn_path, \
    fractional_panel_path, expected_md5, keyboard_log_path = sys.argv[1:]
with open(held_path, encoding="utf-8") as stream:
    held = json.load(stream)
with open(released_path, encoding="utf-8") as stream:
    released = json.load(stream)
with open(keypad_left_path, encoding="utf-8") as stream:
    keypad_left = json.load(stream)
with open(keypad_right_path, encoding="utf-8") as stream:
    keypad_right = json.load(stream)
with open(panel_path, encoding="utf-8") as stream:
    panel = json.load(stream)
with open(item_path, encoding="utf-8") as stream:
    item = json.load(stream)
with open(side_path, encoding="utf-8") as stream:
    side = json.load(stream)
with open(action_path, encoding="utf-8") as stream:
    actions = json.load(stream)
with open(left_turn_path, encoding="utf-8") as stream:
    left_turn = json.load(stream)
with open(keyboard_action_path, encoding="utf-8") as stream:
    keyboard_actions = json.load(stream)
with open(touch_forward_path, encoding="utf-8") as stream:
    touch_forward = json.load(stream)
with open(touch_turn_path, encoding="utf-8") as stream:
    touch_turn = json.load(stream)
with open(fractional_panel_path, encoding="utf-8") as stream:
    fractional_panel = json.load(stream)

for label, probe in (("held", held), ("released", released),
                     ("keypad-left", keypad_left),
                     ("keypad-right", keypad_right), ("panel", panel),
                     ("item", item), ("side", side), ("actions", actions),
                     ("left-turn", left_turn), ("keyboard-actions", keyboard_actions),
                     ("touch-forward", touch_forward), ("touch-turn", touch_turn),
                     ("fractional-panel", fractional_panel)):
    startup = probe.get("startup", {})
    if not startup.get("levelLoaded"):
        raise SystemExit(f"FAIL: {label} SDL event route did not load a dungeon")
    if probe.get("sourceId") != "theron":
        raise SystemExit(f"FAIL: {label} SDL event route selected {probe.get('sourceId')!r}")

held_party = held["party"]
released_party = released["party"]
panel_party = panel["party"]
item_party = item["party"]
if (held_party["mapX"], held_party["mapY"], held_party["direction"]) != (2, 3, 2):
    raise SystemExit(f"FAIL: held Button II + Right did not turn in place: {held_party}")
if (released_party["mapX"], released_party["mapY"], released_party["direction"]) != (1, 4, 1):
    raise SystemExit(f"FAIL: Right after Button II release did not side-step: {released_party}")
for label, probe, expected_direction in (("keypad 1", keypad_left, 0),
                                         ("keypad 3", keypad_right, 2)):
    party = probe["party"]
    actual = (party["mapX"], party["mapY"], party["direction"])
    # Wait 16 loop frames after key:down so Theron's 200 ms input cadence can
    # apply the move before Button II plus keypad 1/3 turns in place.
    expected = (1, 3, expected_direction)
    if actual != expected:
        raise SystemExit(f"FAIL: Button II + {label} pose {actual} != {expected}")
if (panel_party["mapX"], panel_party["mapY"], panel_party["direction"]) != (1, 3, 3):
    raise SystemExit(f"FAIL: live SDL mouse-panel turn-and-forward clicks did not move: {panel_party}")
if (item_party["mapX"], item_party["mapY"], item_party["direction"]) != (3, 5, 2):
    raise SystemExit(f"FAIL: live SDL mouse-panel item actions changed the expected pose: {item_party}")
side_party = side["party"]
if (side_party["mapX"], side_party["mapY"], side_party["direction"]) != (1, 3, 1):
    raise SystemExit(f"FAIL: mouse-panel side steps did not return along the authentic open path: {side_party}")
if (left_turn["party"]["mapX"], left_turn["party"]["mapY"],
        left_turn["party"]["direction"]) != (2, 3, 0):
    raise SystemExit(f"FAIL: mouse-panel left turn did not update the source-backed pose: {left_turn['party']}")
if any(probe.get("bootAssetMd5") != expected_md5 for probe in
       (held, released, keypad_left, keypad_right, panel, item, side, actions,
        left_turn, keyboard_actions,
        touch_forward, touch_turn, fractional_panel)):
    raise SystemExit("FAIL: runtime event route did not use authenticated USA Track 02")
if touch_forward.get("lastAction") != "MOVE":
    raise SystemExit(f"FAIL: Theron swipe-up did not dispatch a movement action: {touch_forward.get('lastAction')!r}")
if (touch_turn.get("lastAction") != "TURN" or
        touch_turn["party"]["direction"] != 0):
    raise SystemExit(f"FAIL: Theron swipe-left did not turn through the native input path: {touch_turn}")
if fractional_panel["party"]["direction"] != 0:
    raise SystemExit(f"FAIL: fractional-scale panel edge did not turn left: {fractional_panel}")

with open(keyboard_log_path, encoding="utf-8", errors="replace") as stream:
    game_events = [line.strip() for line in stream
                   if "game-action game=theron " in line]
for outcome in ("LEFT", "RIGHT"):
    if not any(f'input=action result=1 action="TURN" outcome="{outcome}"' in line
               for line in game_events):
        raise SystemExit(f"FAIL: keyboard Button I did not select {outcome} turn")
if not any('input=accept result=1 action="WAIT" outcome="THERON TICK"' in line
           for line in game_events):
    raise SystemExit("FAIL: keyboard Space did not retain the host WAIT shortcut")
for command in ("turn-left", "strafe-left"):
    if not any(f"input={command} " in line for line in game_events):
        raise SystemExit(f"FAIL: keyboard Button II chord did not dispatch {command}")
if any('input=action result=1 action="WAIT"' in line for line in game_events):
    raise SystemExit("FAIL: keyboard Button I unexpectedly waited")
back_index = next((index for index, line in enumerate(game_events)
                   if ('input=back result=0 action="THERON" '
                       'outcome="NO-OP"') in line), None)
if back_index is None:
    raise SystemExit("FAIL: X did not produce the explicit no-cancel receipt")
if back_index == 0:
    raise SystemExit("FAIL: no preceding game-action tick was logged before X")
tick_pattern = re.compile(r"\btick=(\d+)\b")
before_match = tick_pattern.search(game_events[back_index - 1])
back_match = tick_pattern.search(game_events[back_index])
if not before_match or not back_match:
    raise SystemExit("FAIL: missing tick on the game action immediately before or at X")
if before_match.group(1) != back_match.group(1):
    raise SystemExit("FAIL: X advanced the dungeon clock")

PY
grep -Eq 'game-action game=theron tick=[0-9]+ input=pointer-left point=[0-9]+,[0-9]+ result=1 action="ITEM" outcome="ITEM PICKED UP"' "$item_output"
grep -Eq 'game-action game=theron tick=[0-9]+ input=pointer-left point=[0-9]+,[0-9]+ result=1 action="ITEM" outcome="BLUE PANTS"' "$item_output"
grep -Eq 'game-action game=theron tick=[0-9]+ input=pointer-left point=[0-9]+,[0-9]+ result=1 action="ITEM" outcome="ITEM DROPPED"' "$item_output"
grep -Eq 'game-action game=theron tick=[0-9]+ input=pointer-left point=292,151 result=1 action="MOVE" outcome="THERON STEPPED RIGHT"' "$side_output"
grep -Eq 'game-action game=theron tick=[0-9]+ input=pointer-left point=204,151 result=1 action="MOVE" outcome="THERON STEPPED LEFT"' "$side_output"
grep -Eq 'game-action game=theron tick=[0-9]+ input=pointer-left point=204,132 result=1 action="TURN" outcome="LEFT"' "$left_turn_output"
grep -Eq 'game-action game=theron tick=[0-9]+ input=pointer-left point=204,132 result=1 action="TURN" outcome="LEFT"' "$fractional_panel_output"
grep -Eq 'game-action game=theron tick=[0-9]+ input=pointer-left point=182,123 ' "$popup_panel_output"
! grep -Eq 'game-action game=theron tick=[0-9]+ input=pointer-left point=204,132 ' "$popup_panel_output"
grep -Eq 'game-action game=theron tick=[0-9]+ input=pointer-left point=204,170 result=1 action="CHAMPION" outcome="ACTIVE CHAMPION CHANGED"' "$action_output"
grep -Eq 'game-action game=theron tick=[0-9]+ input=pointer-left point=292,189 result=1 action="WAIT" outcome="THERON TICK"' "$action_output"
grep -Eq 'game-action game=theron tick=[0-9]+ input=cycle-champion result=1 action="CHAMPION" outcome="ACTIVE CHAMPION CHANGED"' "$keyboard_action_output"
grep -Eq 'game-action game=theron tick=[0-9]+ input=action result=1 action="TURN" outcome="LEFT"' "$keyboard_action_output"
grep -Eq 'game-action game=theron tick=[0-9]+ input=action result=1 action="TURN" outcome="RIGHT"' "$keyboard_action_output"
printf '%s\n' 'PASS: authentic Theron SDL routes Button II, keyboard, mouse-panel movement, touch gestures, champion/wait, and source-backed item actions'
