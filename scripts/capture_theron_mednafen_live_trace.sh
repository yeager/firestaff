#!/usr/bin/env bash
set -euo pipefail

script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
require_capture_helpers() {
    local label=$1
    shift
    local helper
    local missing=()
    for helper in "$@"; do
        if [[ ! -r "$script_dir/$helper" ]]; then
            missing+=("$helper")
        elif [[ "$helper" == *.sh && "$helper" != theron_x11_keymap.sh &&
                ! -x "$script_dir/$helper" ]]; then
            missing+=("$helper (not executable)")
        fi
    done
    if (( ${#missing[@]} > 0 )); then
        printf 'FAIL: %s is missing required helper(s):\n' "$label" >&2
        printf '  %s\n' "${missing[@]}" >&2
        return 1
    fi
}
require_capture_helpers 'capture startup' \
    theron_x11_keymap.sh \
    prepare_theron_authentic_bram.sh \
    watch_theron_capture_output_budget.py \
    verify_theron_stage2_system_card_call_trace.sh || exit 1
source "$script_dir/theron_x11_keymap.sh"
source "$script_dir/prepare_theron_authentic_bram.sh"
scripted_input_consumption_verifier="$script_dir/verify_theron_scripted_input_consumption.sh"
mednafen_bin=${MEDNAFEN_BIN:-}
cue=${THERON_US_CUE:-${THERON_CUE:-}}
system_card=${THERON_SYSTEM_CARD:-}
trace=${THERON_LIVE_TRACE_OUTPUT:-}
track02_raw_source_bin=${THERON_CAPTURE_PCE_FAST_TRACK02_SOURCE_BIN:-}
seconds=${THERON_CAPTURE_SECONDS:-45}
capture_output_budget_bytes=${THERON_CAPTURE_MAX_OUTPUT_BYTES:-1073741824}
if [[ ! "$capture_output_budget_bytes" =~ ^[0-9]+$ ]] ||
   (( capture_output_budget_bytes < 1048576 || capture_output_budget_bytes > 1099511627776 )); then
    printf '%s\n' 'FAIL: THERON_CAPTURE_MAX_OUTPUT_BYTES must be an integer from 1048576 through 1099511627776' >&2
    exit 1
fi
capture_startup_grace=${THERON_CAPTURE_STARTUP_GRACE:-30}
# Leave the default unset until the selected module is known.  PCE Fast
# reaches CloseGame and flushes its reference snapshots on TERM, while its
# INT path can remain in the emulator loop until timeout force-kills it.
# An explicit caller choice remains authoritative.
capture_shutdown_signal=${THERON_CAPTURE_SHUTDOWN_SIGNAL:-}
# Keep the historical silent capture default, but allow a real CDDA-backed
# run when investigating BIOS/CD initialization.  This flag changes only the
# emulator's audio output path; it never promotes media bytes to game state.
capture_sound=${THERON_CAPTURE_SOUND:-0}
# Mednafen exposes two HuC6280 CD cores in some builds. Keep the
# source-compatible `pce` default, and allow `pce_fast` only when Mednafen's
# own module list advertises it. This only changes the emulator core; it never
# changes admitted media bytes.
capture_pointer_c1df_trace=${THERON_CAPTURE_POINTER_C1DF_TRACE:-0}
capture_pointer_trace_d220_only=${THERON_CAPTURE_POINTER_TRACE_D220_ONLY:-0}
capture_mednafen_module=${THERON_CAPTURE_MEDNAFEN_MODULE:-pce}
pce_fast_syscard_return_follow_trace=${THERON_CAPTURE_PCE_FAST_SYSCARD_RETURN_FOLLOW_TRACE:-0}
if [[ "$pce_fast_syscard_return_follow_trace" != 0 &&
      "$pce_fast_syscard_return_follow_trace" != 1 ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_SYSCARD_RETURN_FOLLOW_TRACE must be 0 or 1' >&2
    exit 1
fi
if [[ "$pce_fast_syscard_return_follow_trace" == 1 &&
      "$capture_mednafen_module" != pce_fast ]]; then
    printf '%s\n' 'FAIL: System Card return-follow tracing requires THERON_CAPTURE_MEDNAFEN_MODULE=pce_fast' >&2
    exit 1
fi
pce_fast_syscard_branch_successor_trace=${THERON_CAPTURE_PCE_FAST_SYSCARD_BRANCH_SUCCESSOR_TRACE:-0}
pce_fast_syscard_exchange_operand_trace=${THERON_CAPTURE_PCE_FAST_SYSCARD_EXCHANGE_OPERAND_TRACE:-0}
pce_fast_syscard_decision_scope=${THERON_CAPTURE_PCE_FAST_SYSCARD_DECISION_SCOPE:-all}
if [[ "$pce_fast_syscard_decision_scope" != all &&
      "$pce_fast_syscard_decision_scope" != branch-successor ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_SYSCARD_DECISION_SCOPE must be all or branch-successor' >&2
    exit 1
fi
if [[ "$pce_fast_syscard_decision_scope" == branch-successor &&
      "$pce_fast_syscard_branch_successor_trace" != 1 ]]; then
    printf '%s\n' 'FAIL: branch-successor decision scope requires THERON_CAPTURE_PCE_FAST_SYSCARD_BRANCH_SUCCESSOR_TRACE=1' >&2
    exit 1
fi
if [[ "$pce_fast_syscard_branch_successor_trace" != 0 &&
      "$pce_fast_syscard_branch_successor_trace" != 1 ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_SYSCARD_BRANCH_SUCCESSOR_TRACE must be 0 or 1' >&2
    exit 1
fi
if [[ "$pce_fast_syscard_branch_successor_trace" == 1 &&
      "$capture_mednafen_module" != pce_fast ]]; then
    printf '%s\n' 'FAIL: System Card branch-successor tracing requires THERON_CAPTURE_MEDNAFEN_MODULE=pce_fast' >&2
    exit 1
fi
if [[ "$pce_fast_syscard_branch_successor_trace" == 1 &&
      "$pce_fast_syscard_return_follow_trace" != 1 ]]; then
    printf '%s\n' 'FAIL: System Card branch-successor tracing requires THERON_CAPTURE_PCE_FAST_SYSCARD_RETURN_FOLLOW_TRACE=1' >&2
    exit 1
fi
if [[ "$pce_fast_syscard_exchange_operand_trace" != 0 &&
      "$pce_fast_syscard_exchange_operand_trace" != 1 ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_SYSCARD_EXCHANGE_OPERAND_TRACE must be 0 or 1' >&2
    exit 1
fi
if [[ "$pce_fast_syscard_exchange_operand_trace" == 1 &&
      ( "$capture_mednafen_module" != pce_fast ||
        "$pce_fast_syscard_branch_successor_trace" != 1 ) ]]; then
    printf '%s\n' 'FAIL: System Card exchange operand tracing requires PCE Fast branch-successor tracing' >&2
    exit 1
fi
if [[ "$capture_pointer_c1df_trace" == 1 &&
      -z ${THERON_CAPTURE_MEDNAFEN_MODULE:-} ]]; then
    capture_mednafen_module=pce_fast
fi
if [[ "$capture_pointer_trace_d220_only" != 0 &&
      "$capture_pointer_trace_d220_only" != 1 ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_POINTER_TRACE_D220_ONLY must be 0 or 1' >&2
    exit 1
fi
if [[ "$capture_pointer_trace_d220_only" == 1 &&
      ( "$capture_pointer_c1df_trace" != 1 ||
        "$capture_mednafen_module" != pce_fast ) ]]; then
    printf '%s\n' 'FAIL: D220-only pointer tracing requires C1DF tracing and the PCE Fast module' >&2
    exit 1
fi
system_card_io_ram_pc_filter=${THERON_CAPTURE_SYSTEM_CARD_IO_RAM_PC_FILTER:-none}
state_trace_only=${THERON_CAPTURE_STATE_TRACE_ONLY:-0}
if [[ "$system_card_io_ram_pc_filter" != none &&
      "$system_card_io_ram_pc_filter" != run-path &&
      "$system_card_io_ram_pc_filter" != boot-exchange ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_SYSTEM_CARD_IO_RAM_PC_FILTER must be none, run-path, or boot-exchange' >&2
    exit 1
fi
if [[ "$system_card_io_ram_pc_filter" != none &&
      "$capture_mednafen_module" != pce_fast ]]; then
    printf '%s\n' 'FAIL: the System Card I/O/RAM PC filter requires the PCE Fast module' >&2
    exit 1
fi
if [[ "$state_trace_only" != 0 && "$state_trace_only" != 1 ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_STATE_TRACE_ONLY must be 0 or 1' >&2
    exit 1
fi
if [[ "$pce_fast_syscard_return_follow_trace" == 1 && "$state_trace_only" == 1 ]]; then
    printf '%s\n' 'FAIL: System Card return-follow tracing requires a cold capture' >&2
    exit 1
fi
if [[ "$pce_fast_syscard_branch_successor_trace" == 1 && "$state_trace_only" == 1 ]]; then
    printf '%s\n' 'FAIL: System Card branch-successor tracing requires a cold capture' >&2
    exit 1
fi
if [[ "$state_trace_only" == 1 && -z ${THERON_CAPTURE_AUTOLOAD_STATE:-} ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_STATE_TRACE_ONLY=1 requires THERON_CAPTURE_AUTOLOAD_STATE' >&2
    exit 1
fi
if [[ "$capture_mednafen_module" == pce_fast &&
      -n "$mednafen_bin" && -n "$cue" && -n "$system_card" && -n "$trace" ]]; then
    pce_fast_capture_helpers=()
    if [[ "$state_trace_only" != 1 ]]; then
        pce_fast_capture_helpers+=(
            verify_theron_jp_code_follow_trace.py
            verify_theron_syscard_status_trace.py
            verify_theron_syscard_callback_state_trace.py
            verify_theron_syscard_io_ram_trace.py
            verify_theron_syscard_decision_trace.py
            verify_theron_jp_syscard_bootstrap_follow.py
        )
        if [[ "$pce_fast_syscard_return_follow_trace" == 1 ]]; then
            pce_fast_capture_helpers+=(verify_theron_syscard_return_follow.py)
        fi
        if [[ "$pce_fast_syscard_branch_successor_trace" == 1 ]]; then
            pce_fast_capture_helpers+=(verify_theron_syscard_branch_successor.py)
        fi
        if [[ "$pce_fast_syscard_exchange_operand_trace" == 1 ]]; then
            pce_fast_capture_helpers+=(verify_theron_syscard_exchange_operands.py)
        fi
    fi
    if [[ -n ${THERON_CAPTURE_REPLAY_INPUT_SCRIPT:-} ]]; then
        pce_fast_capture_helpers+=(verify_theron_scripted_input_consumption.sh)
    fi
    if [[ ${THERON_CAPTURE_PCE_FAST_INDIRECT_JUMP_TRACE:-0} == 1 ]]; then
        pce_fast_capture_helpers+=(
            verify_theron_indirect_jump_trace.py
            verify_theron_jp_indirect_jump_follow_trace.py
        )
    fi
    if [[ ${THERON_CAPTURE_PCE_FAST_CODE_FETCH_SOURCE_VERIFY:-0} == 1 ]]; then
        pce_fast_capture_helpers+=(verify_theron_pce_fast_code_fetch_source.py)
    fi
    if [[ ${THERON_CAPTURE_PCE_FAST_VRAM_COMMIT_TRACE:-0} == 1 ]]; then
        pce_fast_capture_helpers+=(merge_theron_pce_fast_source_graphics_events.py)
    fi
    if [[ ${THERON_CAPTURE_PCE_FAST_MAP_READER_CONTEXT_VERIFY:-0} == 1 ]]; then
        pce_fast_capture_helpers+=(verify_theron_map_reader_consumer_context.py)
    fi
    if [[ "$state_trace_only" == 1 ]]; then
        require_capture_helpers 'PCE Fast state capture' \
            "${pce_fast_capture_helpers[@]}" || exit 1
    else
        require_capture_helpers 'PCE Fast cold capture' \
            "${pce_fast_capture_helpers[@]}" || exit 1
    fi
fi
if [[ "$pce_fast_syscard_return_follow_trace" == 1 && -n "$mednafen_bin" &&
      -f "$mednafen_bin" ]] &&
   ! grep -aFq 'FIRESTAFF_THERON_SYSTEM_CARD_RETURN_TRACE' "$mednafen_bin" 2>/dev/null; then
    printf '%s\n' 'FAIL: MEDNAFEN_BIN lacks the PCE Fast System Card return-follow hook' >&2
    exit 1
fi
if [[ "$pce_fast_syscard_branch_successor_trace" == 1 && -n "$mednafen_bin" &&
      -f "$mednafen_bin" ]] &&
   ! grep -aFq 'FIRESTAFF_THERON_SYSTEM_CARD_BRANCH_SUCCESSOR_TRACE' "$mednafen_bin" 2>/dev/null; then
    printf '%s\n' 'FAIL: MEDNAFEN_BIN lacks the PCE Fast System Card branch-successor hook' >&2
    exit 1
fi
if [[ "$pce_fast_syscard_exchange_operand_trace" == 1 && -n "$mednafen_bin" &&
      -f "$mednafen_bin" ]] &&
   ! grep -aFq 'FIRESTAFF_THERON_SYSTEM_CARD_EXCHANGE_OPERAND_TRACE' "$mednafen_bin" 2>/dev/null; then
    printf '%s\n' 'FAIL: MEDNAFEN_BIN lacks the PCE Fast System Card exchange operand hook' >&2
    exit 1
fi
huc6280_23ad_trace=${THERON_CAPTURE_HUC6280_23AD_TRACE_OUTPUT:-}
if [[ "$capture_pointer_c1df_trace" == 1 ]]; then
    if [[ -n ${THERON_CAPTURE_MEDNAFEN_MODULE:-} &&
          "$capture_mednafen_module" != pce_fast ]]; then
        printf '%s\n' 'FAIL: C1DF pointer tracing requires THERON_CAPTURE_MEDNAFEN_MODULE=pce_fast' >&2
        exit 1
    fi
    capture_mednafen_module=pce_fast
fi
if [[ -n "$huc6280_23ad_trace" ]]; then
    if [[ "$capture_mednafen_module" != pce_fast ]]; then
        printf '%s\n' 'FAIL: HuC6280 $23AD trace requires THERON_CAPTURE_MEDNAFEN_MODULE=pce_fast' >&2
        exit 1
    fi
    if [[ -n ${THERON_CAPTURE_AUTOLOAD_STATE:-} ]]; then
        printf '%s\n' 'FAIL: HuC6280 $23AD trace requires a cold start from original media; save-state autoload bypasses loader provenance' >&2
        exit 1
    fi
fi
if [[ "$state_trace_only" == 1 && "$capture_mednafen_module" != pce_fast ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_STATE_TRACE_ONLY=1 requires the PCE Fast module' >&2
    exit 1
fi
capture_arcadecard_setting=pce.arcadecard
capture_cdbios_setting=pce.cdbios
capture_input_port_setting=pce.input.port1
if [[ "$capture_mednafen_module" == pce_fast ]]; then
    capture_arcadecard_setting=pce_fast.arcadecard
    capture_cdbios_setting=pce_fast.cdbios
    capture_input_port_setting=pce_fast.input.port1
fi
capture_input_device=${THERON_CAPTURE_INPUT_DEVICE:-gamepad}
mouse_input_script=${THERON_CAPTURE_MOUSE_INPUT_SCRIPT:-}
if [[ "$capture_input_device" != gamepad &&
      "$capture_input_device" != mouse ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_INPUT_DEVICE must be gamepad or mouse' >&2
    exit 1
fi
if [[ -n "$mouse_input_script" ]]; then
    if [[ "$capture_input_device" != mouse ]]; then
        printf '%s\n' 'FAIL: THERON_CAPTURE_MOUSE_INPUT_SCRIPT requires THERON_CAPTURE_INPUT_DEVICE=mouse' >&2
        exit 1
    fi
    if ! python3 - "$mouse_input_script" <<'PY'
import sys
import re

if len(sys.argv[1]) >= 8192:
    raise SystemExit(1)
total_updates = 0
for sample in sys.argv[1].split(";"):
    parts = sample.split("*")
    if len(parts) > 2:
        raise SystemExit(1)
    repeat_text = parts[1] if len(parts) == 2 else "1"
    if not re.fullmatch(r"[1-9][0-9]{0,6}", repeat_text):
        raise SystemExit(1)
    repeat = int(repeat_text)
    if repeat > 20000 or not re.fullmatch(r"-?[0-9]+,-?[0-9]+,-?[0-9]+", parts[0]):
        raise SystemExit(1)
    dx, dy, buttons = map(int, parts[0].split(","))
    if not (-127 <= dx <= 127 and -127 <= dy <= 127 and 0 <= buttons <= 15):
        raise SystemExit(1)
    total_updates += repeat
    if total_updates > 20000:
        raise SystemExit(1)
PY
    then
        printf '%s\n' 'FAIL: mouse input script must be under 8192 characters with dx,dy,button-mask samples and optional *repeat counts (at most 20000 total updates)' >&2
        exit 1
    fi
fi
capture_input_args=("-$capture_input_port_setting" "$capture_input_device")
# An empty value is intentional on macOS: it lets native SDL2 select Cocoa.
# Use `-` rather than `:-` so the caller can distinguish that from the
# headless dummy default.
capture_sdl_video_driver=${THERON_CAPTURE_SDL_VIDEODRIVER-dummy}
configured_home=${THERON_MEDNAFEN_HOME:-}
host_key=${THERON_CAPTURE_HOST_KEY:-}
# The authentic System Card 3.0 title needs to become interactive before RUN.
# A real macOS capture shows that 8 seconds reaches the title, while 3 seconds
# merely sends the key during BIOS initialization.
host_key_delay=${THERON_CAPTURE_HOST_KEY_DELAY:-8}
host_key_hold=${THERON_CAPTURE_HOST_KEY_HOLD:-1}
host_key_repeats=${THERON_CAPTURE_HOST_KEY_REPEATS:-3}
host_key_delays=${THERON_CAPTURE_HOST_KEY_DELAYS:-}
host_key_sequence=${THERON_CAPTURE_HOST_KEY_SEQUENCE:-}
host_key_holds=${THERON_CAPTURE_HOST_KEY_HOLDS:-}
capture_input_grab_delay=${THERON_CAPTURE_INPUT_GRAB_DELAY:-2}
replay_input_script=${THERON_CAPTURE_REPLAY_INPUT_SCRIPT:-}
replay_input_port=${THERON_CAPTURE_REPLAY_INPUT_PORT:-0}
if [[ ! "$replay_input_port" =~ ^[0-4]$ ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_REPLAY_INPUT_PORT must be an integer from 0 through 4' >&2
    exit 1
fi
autoload_state=${THERON_CAPTURE_AUTOLOAD_STATE:-}
autoload_movie=${THERON_CAPTURE_AUTOLOAD_MOVIE:-}
capture_authentic_bram=${THERON_CAPTURE_AUTHENTIC_BRAM:-}
post_dungeon_ordinal=${THERON_CAPTURE_POST_DUNGEON_ORDINAL:-}
title_wait_input=${THERON_CAPTURE_TITLE_WAIT_INPUT:-}
menu_route=${THERON_CAPTURE_MENU_ROUTE:-}
replay_post_dungeon_overlay=${THERON_CAPTURE_REPLAY_POST_DUNGEON_OVERLAY:-0}
rng_consumer_sample_limit=${THERON_CAPTURE_RNG_CONSUMER_SAMPLE_LIMIT:-512}
rng_consumer_window_limit=${THERON_CAPTURE_RNG_CONSUMER_WINDOW_LIMIT:-32}
main_ram_consumer_sample_limit=${THERON_CAPTURE_MAIN_RAM_CONSUMER_SAMPLE_LIMIT:-65536}
spawn_consumer_pc_filter=${THERON_CAPTURE_SPAWN_CONSUMER_PC_FILTER:-none}
if [[ "$spawn_consumer_pc_filter" != none &&
      "$spawn_consumer_pc_filter" != drator-row ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_SPAWN_CONSUMER_PC_FILTER must be none or drator-row' >&2
    exit 1
fi
if [[ "$spawn_consumer_pc_filter" == drator-row &&
      "$capture_mednafen_module" != pce_fast ]]; then
    printf '%s\n' 'FAIL: the Drator row consumer filter requires the PCE Fast module' >&2
    exit 1
fi
pce_fast_main_ram_consumer_range=${THERON_CAPTURE_PCE_FAST_MAIN_RAM_CONSUMER_RANGE:-}
pce_fast_c852_fetch_enabled=${THERON_CAPTURE_PCE_FAST_C852_FETCH_TRACE:-0}
pce_fast_code_fetch_source_verify=${THERON_CAPTURE_PCE_FAST_CODE_FETCH_SOURCE_VERIFY:-0}
pce_fast_skill_rank_trace=${THERON_CAPTURE_PCE_FAST_SKILL_RANK_TRACE:-0}
if [[ "$pce_fast_skill_rank_trace" != 0 && "$pce_fast_skill_rank_trace" != 1 ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_SKILL_RANK_TRACE must be 0 or 1' >&2
    exit 1
fi
if [[ "$pce_fast_skill_rank_trace" == 1 && "$capture_mednafen_module" != pce_fast ]]; then
    printf '%s\n' 'FAIL: Theron skill-rank tracing requires the pce_fast module' >&2
    exit 1
fi
if [[ "$pce_fast_c852_fetch_enabled" != 0 && "$pce_fast_c852_fetch_enabled" != 1 ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_C852_FETCH_TRACE must be 0 or 1' >&2
    exit 1
fi
if [[ "$pce_fast_code_fetch_source_verify" != 0 &&
      "$pce_fast_code_fetch_source_verify" != 1 ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_CODE_FETCH_SOURCE_VERIFY must be 0 or 1' >&2
    exit 1
fi
if [[ "$pce_fast_code_fetch_source_verify" == 1 &&
      "$pce_fast_c852_fetch_enabled" != 1 ]]; then
    printf '%s\n' 'FAIL: code-fetch source verification requires THERON_CAPTURE_PCE_FAST_C852_FETCH_TRACE=1' >&2
    exit 1
fi
if [[ "$pce_fast_c852_fetch_enabled" == 1 && "$capture_mednafen_module" != pce_fast ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_C852_FETCH_TRACE requires the pce_fast module' >&2
    exit 1
fi
pce_fast_main_ram_target_write_range=${THERON_CAPTURE_PCE_FAST_MAIN_RAM_TARGET_WRITE_RANGE:-}
pce_fast_main_ram_target_write_sample_limit=${THERON_CAPTURE_PCE_FAST_MAIN_RAM_TARGET_WRITE_SAMPLE_LIMIT:-65536}
pce_fast_main_ram_target_write_writer_pc_filter=${THERON_CAPTURE_PCE_FAST_MAIN_RAM_TARGET_WRITE_WRITER_PC_FILTER:-all}
pce_fast_tia_trace_enabled=${THERON_CAPTURE_PCE_FAST_TIA_TRACE:-0}
pce_fast_tia_trace_limit=${THERON_CAPTURE_PCE_FAST_TIA_TRACE_LIMIT:-65536}
pce_fast_indirect_jump_trace_enabled=${THERON_CAPTURE_PCE_FAST_INDIRECT_JUMP_TRACE:-0}
pce_fast_code_ram_write_trace_enabled=${THERON_CAPTURE_PCE_FAST_CODE_RAM_WRITE_TRACE:-0}
pce_fast_code_ram_write_range=${THERON_CAPTURE_PCE_FAST_CODE_RAM_WRITE_RANGE:-0D0000-0D2000}
pce_fast_code_ram_write_range_runtime=0d0000-0d2000
pce_fast_code_ram_write_range_receipt=not-requested
if [[ "$pce_fast_code_ram_write_trace_enabled" != 0 &&
      "$pce_fast_code_ram_write_trace_enabled" != 1 ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_CODE_RAM_WRITE_TRACE must be 0 or 1' >&2
    exit 1
fi
if [[ "$pce_fast_code_ram_write_trace_enabled" == 1 &&
      "$capture_mednafen_module" != pce_fast ]]; then
    printf '%s\n' 'FAIL: code-bank RAM-write tracing requires the pce_fast module' >&2
    exit 1
fi
if [[ "$pce_fast_code_ram_write_trace_enabled" == 1 ]]; then
    if [[ ! "$pce_fast_code_ram_write_range" =~ ^([[:xdigit:]]{1,6})-([[:xdigit:]]{1,6})$ ]]; then
        printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_CODE_RAM_WRITE_RANGE must be HEXSTART-HEXEND' >&2
        exit 1
    fi
    pce_fast_code_ram_write_range_start=$((16#${BASH_REMATCH[1]}))
    pce_fast_code_ram_write_range_end=$((16#${BASH_REMATCH[2]}))
    if (( pce_fast_code_ram_write_range_start >= pce_fast_code_ram_write_range_end ||
          pce_fast_code_ram_write_range_end > 0xFFFFFF )); then
        printf '%s\n' 'FAIL: code-RAM write range must be nonempty and fit a 24-bit PCE physical address' >&2
        exit 1
    fi
    printf -v pce_fast_code_ram_write_range_receipt '%06x-%06x' \
        "$pce_fast_code_ram_write_range_start" "$pce_fast_code_ram_write_range_end"
    pce_fast_code_ram_write_range_runtime=$pce_fast_code_ram_write_range_receipt
fi
if [[ "$pce_fast_tia_trace_enabled" != 0 &&
      "$pce_fast_tia_trace_enabled" != 1 ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_TIA_TRACE must be 0 or 1' >&2
    exit 1
fi
if [[ "$pce_fast_tia_trace_enabled" == 1 &&
      "$capture_mednafen_module" != pce_fast ]]; then
    printf '%s\n' 'FAIL: TIA byte tracing requires the pce_fast module' >&2
    exit 1
fi
if [[ "$pce_fast_indirect_jump_trace_enabled" != 0 &&
      "$pce_fast_indirect_jump_trace_enabled" != 1 ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_INDIRECT_JUMP_TRACE must be 0 or 1' >&2
    exit 1
fi
if [[ "$pce_fast_indirect_jump_trace_enabled" == 1 &&
      "$capture_mednafen_module" != pce_fast ]]; then
    printf '%s\n' 'FAIL: indexed indirect-jump tracing requires the pce_fast module' >&2
    exit 1
fi
pce_fast_indirect_jump_follow_trace_enabled=$pce_fast_indirect_jump_trace_enabled
movement_data_read_sample_limit=${THERON_CAPTURE_MOVEMENT_DATA_READ_SAMPLE_LIMIT:-128}
vdc_io_trace_limit=${THERON_CAPTURE_VDC_IO_TRACE_LIMIT:-65536}
capture_pce_fast_vram_commit_trace=${THERON_CAPTURE_PCE_FAST_VRAM_COMMIT_TRACE:-0}
pce_fast_frame_snapshot_frame=${THERON_CAPTURE_PCE_FAST_FRAME_SNAPSHOT_FRAME:-}
pce_fast_map_reader_context_verify=${THERON_CAPTURE_PCE_FAST_MAP_READER_CONTEXT_VERIFY:-0}
pce_fast_vram_commit_trace_limit=${THERON_CAPTURE_PCE_FAST_VRAM_COMMIT_TRACE_LIMIT:-65536}
pce_fast_vram_commit_start_at_track02=${THERON_CAPTURE_PCE_FAST_VRAM_COMMIT_START_AT_TRACK02:-0}
pce_fast_vram_commit_start_at_input=${THERON_CAPTURE_PCE_FAST_VRAM_COMMIT_START_AT_INPUT:-}
pce_fast_vce_write_trace_limit=${THERON_CAPTURE_PCE_FAST_VCE_WRITE_TRACE_LIMIT:-65536}
pce_fast_44d2_follow_limit=${THERON_CAPTURE_PCE_FAST_44D2_FOLLOW_LIMIT:-128}
pce_fast_d349_follow_limit=${THERON_CAPTURE_PCE_FAST_D349_FOLLOW_LIMIT:-0}
pce_fast_d334_follow_limit=${THERON_CAPTURE_PCE_FAST_D334_FOLLOW_LIMIT:-0}
pce_fast_d365_follow_enabled=${THERON_CAPTURE_PCE_FAST_D365_FOLLOW_TRACE:-0}
if [[ "$pce_fast_d365_follow_enabled" != 0 && "$pce_fast_d365_follow_enabled" != 1 ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_D365_FOLLOW_TRACE must be 0 or 1' >&2
    exit 1
fi
if [[ "$pce_fast_d365_follow_enabled" == 1 && "$capture_mednafen_module" != pce_fast ]]; then
    printf '%s\n' 'FAIL: D365 follow tracing requires the pce_fast module' >&2
    exit 1
fi
cd_data_read_trace_limit=${THERON_CAPTURE_PCE_FAST_CD_DATA_READ_TRACE_LIMIT:-65536}
cd_data_read_start_at_track02=${THERON_CAPTURE_PCE_FAST_CD_DATA_READ_START_AT_TRACK02:-0}
cd_exact_source_lba=${THERON_CAPTURE_PCE_FAST_EXACT_SOURCE_LBA:-}
cd_ram_target_write_trace_limit=${THERON_CAPTURE_PCE_FAST_CD_RAM_TARGET_WRITE_TRACE_LIMIT:-8192}
cd_ram_writer_pc_trace_limit=${THERON_CAPTURE_PCE_FAST_CD_RAM_WRITER_PC_TRACE_LIMIT:-131072}
input_trace_limit_default=65536
if [[ -n "$replay_input_script" || -n "$host_key" || -n "$host_key_sequence" ]]; then
    # Long boot/replay plans can reach the old 65,536-read ceiling before the
    # scheduled input is polled by the original CPU. Host-driven input also
    # waits through startup grace before its first event. Keep enough
    # post-event reads to prove controller polling rather than treating the
    # event log itself as proof of input delivery.
    # Full cold-start replays can contain several million BIOS and game input
    # reads before late scripted events. Use the wrapper's maximum bounded
    # window by default so the event sidecar is not silently ahead of guest
    # read evidence; callers can still request a smaller explicit limit.
    input_trace_limit_default=8388608
fi
input_trace_limit=${THERON_CAPTURE_INPUT_TRACE_LIMIT:-$input_trace_limit_default}
input_trace_start_frame=${THERON_CAPTURE_INPUT_TRACE_START_FRAME:-}
if [[ -z "$input_trace_start_frame" && -n "$replay_input_script" ]]; then
    # The BIOS polls the controller often enough to exhaust a bounded trace
    # before a late scripted event. Retain a short pre-event window, then
    # record only the diagnostic witness window around the earliest event.
    earliest_replay_frame=
    IFS=',' read -r -a replay_entries_for_trace_start <<< "$replay_input_script"
    for replay_entry_for_trace_start in "${replay_entries_for_trace_start[@]}"; do
        replay_frame_for_trace_start=${replay_entry_for_trace_start#*@}
        replay_frame_for_trace_start=${replay_frame_for_trace_start%%:*}
        # Replay syntax is validated below. Do not make an earlier diagnostic
        # calculation turn a malformed user value into a shell arithmetic
        # failure first.
        [[ "$replay_frame_for_trace_start" =~ ^[0-9]+$ ]] || continue
        if [[ -z "$earliest_replay_frame" || "$replay_frame_for_trace_start" -lt "$earliest_replay_frame" ]]; then
            earliest_replay_frame=$replay_frame_for_trace_start
        fi
    done
    if [[ -n "$earliest_replay_frame" ]] && (( earliest_replay_frame > 120 )); then
        input_trace_start_frame=$((earliest_replay_frame - 120))
    else
        input_trace_start_frame=0
    fi
fi
input_trace_start_frame=${input_trace_start_frame:-0}
input_route=${THERON_CAPTURE_INPUT_ROUTE:-pid}
host_focus_x=${THERON_CAPTURE_FOCUS_X:-960}
host_focus_y=${THERON_CAPTURE_FOCUS_Y:-540}
host_key_code=
host_input_backend=
capture_i_x11_key=
capture_ii_x11_key=
capture_up_x11_key=
capture_down_x11_key=
capture_left_x11_key=
capture_right_x11_key=
mednafen_window_id=
input_grab_x11_chord=
host_input_requested=0
if [[ -n "$host_key_holds" && -z "$host_key_sequence" ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_HOST_KEY_HOLDS requires THERON_CAPTURE_HOST_KEY_SEQUENCE' >&2
    exit 1
fi
if [[ -n "$host_key" || -n "$host_key_sequence" ]]; then
    host_input_requested=1
fi
quartz_keypair_script="$script_dir/send_theron_macos_quartz_keypair.swift"
quartz_grab_script="$script_dir/send_theron_macos_quartz_chord.swift"

if [[ ! "$cd_data_read_trace_limit" =~ ^[0-9]+$ ]] ||
   (( cd_data_read_trace_limit < 65536 || cd_data_read_trace_limit > 1048576 )); then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_CD_DATA_READ_TRACE_LIMIT must be an integer from 65536 through 1048576' >&2
    exit 1
fi
if [[ "$cd_data_read_start_at_track02" != 0 &&
      "$cd_data_read_start_at_track02" != 1 ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_CD_DATA_READ_START_AT_TRACK02 must be 0 or 1' >&2
    exit 1
fi
if [[ "$cd_data_read_start_at_track02" == 1 &&
      "$capture_mednafen_module" != pce_fast ]]; then
    printf '%s\n' 'FAIL: Track 02 CD data-read filtering requires the PCE Fast module' >&2
    exit 1
fi
if [[ -n "$cd_exact_source_lba" ]]; then
    [[ "$cd_exact_source_lba" =~ ^[0-9]+$ ]] || {
        printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_EXACT_SOURCE_LBA must be a decimal integer from 0 through 4294967295' >&2
        exit 1
    }
    cd_exact_source_lba_normalized=$cd_exact_source_lba
    while [[ "$cd_exact_source_lba_normalized" == 0* &&
             ${#cd_exact_source_lba_normalized} -gt 1 ]]; do
        cd_exact_source_lba_normalized=${cd_exact_source_lba_normalized#0}
    done
    if (( ${#cd_exact_source_lba_normalized} > 10 )) ||
       (( 10#$cd_exact_source_lba_normalized > 4294967295 )); then
        printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_EXACT_SOURCE_LBA must be a decimal integer from 0 through 4294967295' >&2
        exit 1
    fi
    cd_exact_source_lba=$cd_exact_source_lba_normalized
    if [[ "$capture_mednafen_module" != pce_fast ]]; then
        printf '%s\n' 'FAIL: exact source-LBA filtering requires the PCE Fast module' >&2
        exit 1
    fi
fi
normalize_decimal_limit() {
    local value=$1
    [[ "$value" =~ ^[0-9]+$ ]] || return 1
    value="${value#"${value%%[!0]*}"}"
    printf '%s' "${value:-0}"
}
cd_ram_target_write_trace_limit_normalized=$(normalize_decimal_limit "$cd_ram_target_write_trace_limit") || {
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_CD_RAM_TARGET_WRITE_TRACE_LIMIT must be an integer from 1 through 1048576' >&2
    exit 1
}
if (( ${#cd_ram_target_write_trace_limit_normalized} > 7 )) ||
   (( 10#$cd_ram_target_write_trace_limit_normalized < 1 ||
      10#$cd_ram_target_write_trace_limit_normalized > 1048576 )); then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_CD_RAM_TARGET_WRITE_TRACE_LIMIT must be an integer from 1 through 1048576' >&2
    exit 1
fi
cd_ram_target_write_trace_limit=$cd_ram_target_write_trace_limit_normalized
cd_ram_writer_pc_trace_limit_normalized=$(normalize_decimal_limit "$cd_ram_writer_pc_trace_limit") || {
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_CD_RAM_WRITER_PC_TRACE_LIMIT must be an integer from 1 through 1048576' >&2
    exit 1
}
if (( ${#cd_ram_writer_pc_trace_limit_normalized} > 7 )) ||
   (( 10#$cd_ram_writer_pc_trace_limit_normalized < 1 ||
      10#$cd_ram_writer_pc_trace_limit_normalized > 1048576 )); then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_CD_RAM_WRITER_PC_TRACE_LIMIT must be an integer from 1 through 1048576' >&2
    exit 1
fi
cd_ram_writer_pc_trace_limit=$cd_ram_writer_pc_trace_limit_normalized
if [[ ! "$pce_fast_vram_commit_trace_limit" =~ ^[0-9]+$ ]] ||
   (( pce_fast_vram_commit_trace_limit < 1 ||
      pce_fast_vram_commit_trace_limit > 4194304 )); then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_VRAM_COMMIT_TRACE_LIMIT must be an integer from 1 through 4194304' >&2
    exit 1
fi
if [[ ! "$pce_fast_vce_write_trace_limit" =~ ^[0-9]+$ ]] ||
   (( pce_fast_vce_write_trace_limit < 1 || pce_fast_vce_write_trace_limit > 1048576 )); then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_VCE_WRITE_TRACE_LIMIT must be an integer from 1 through 1048576' >&2
    exit 1
fi

# The research generator route clocks its controller pulses from
# TheronScriptInputFrame(); without replay input that frame counter stays at
# zero. A cold-start also needs the source-verified System Card RUN handoff.
if [[ "$menu_route" == drator-generator ]]; then
    if [[ -z "$replay_input_script" ]]; then
        printf '%s\n' 'FAIL: drator-generator requires THERON_CAPTURE_REPLAY_INPUT_SCRIPT to advance its input-frame clock' >&2
        exit 1
    fi
    if [[ -z "$autoload_state" &&
          ! "$replay_input_script" =~ (^|,)run@9600(:[1-9][0-9]*)?(,|$) ]]; then
        printf '%s\n' 'FAIL: cold-start drator-generator requires a RUN replay event at frame 9600' >&2
        exit 1
    fi
    if [[ "$replay_input_port" != 0 ]]; then
        printf '%s\n' 'FAIL: drator-generator research input is source-bound to PCE controller port 0' >&2
        exit 1
    fi
fi

if [[ ! "$main_ram_consumer_sample_limit" =~ ^[0-9]+$ ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_MAIN_RAM_CONSUMER_SAMPLE_LIMIT must be an integer from 4096 through 2097152' >&2
    exit 1
fi
while [[ "$main_ram_consumer_sample_limit" == 0* && "$main_ram_consumer_sample_limit" != 0 ]]; do
    main_ram_consumer_sample_limit=${main_ram_consumer_sample_limit#0}
done
if (( ${#main_ram_consumer_sample_limit} > 7 )); then
    printf '%s\n' 'FAIL: THERON_CAPTURE_MAIN_RAM_CONSUMER_SAMPLE_LIMIT must be an integer from 4096 through 2097152' >&2
    exit 1
fi
main_ram_consumer_sample_limit=$((10#$main_ram_consumer_sample_limit))
if (( main_ram_consumer_sample_limit < 4096 || main_ram_consumer_sample_limit > 2097152 )); then
    printf '%s\n' 'FAIL: THERON_CAPTURE_MAIN_RAM_CONSUMER_SAMPLE_LIMIT must be an integer from 4096 through 2097152' >&2
    exit 1
fi
if [[ ! "$pce_fast_main_ram_target_write_sample_limit" =~ ^0*([0-9]{1,7})$ ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_MAIN_RAM_TARGET_WRITE_SAMPLE_LIMIT must be an integer from 4096 through 1048576' >&2
    exit 1
fi
target_write_sample_limit_digits=${BASH_REMATCH[1]}
target_write_sample_limit=$((10#$target_write_sample_limit_digits))
if (( target_write_sample_limit < 4096 || target_write_sample_limit > 1048576 )); then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_MAIN_RAM_TARGET_WRITE_SAMPLE_LIMIT must be an integer from 4096 through 1048576' >&2
    exit 1
fi
pce_fast_main_ram_target_write_sample_limit=$target_write_sample_limit
if [[ ! "$pce_fast_tia_trace_limit" =~ ^[0-9]+$ ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_TIA_TRACE_LIMIT must be an integer from 1 through 1048576' >&2
    exit 1
fi
while [[ "$pce_fast_tia_trace_limit" == 0* && "$pce_fast_tia_trace_limit" != 0 ]]; do
    pce_fast_tia_trace_limit=${pce_fast_tia_trace_limit#0}
done
if (( ${#pce_fast_tia_trace_limit} > 7 )); then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_TIA_TRACE_LIMIT must be an integer from 1 through 1048576' >&2
    exit 1
fi
pce_fast_tia_trace_limit=$((10#$pce_fast_tia_trace_limit))
if (( pce_fast_tia_trace_limit < 1 || pce_fast_tia_trace_limit > 1048576 )); then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_TIA_TRACE_LIMIT must be an integer from 1 through 1048576' >&2
    exit 1
fi
if [[ -z "$mednafen_bin" || -z "$cue" || -z "$system_card" || -z "$trace" ]]; then
    printf '%s\n' 'SKIP: MEDNAFEN_BIN, THERON_US_CUE/THERON_CUE, THERON_SYSTEM_CARD, and THERON_LIVE_TRACE_OUTPUT are required'
    exit 0
fi
if [[ ! -x "$mednafen_bin" || ! -f "$cue" || ! -f "$system_card" ]]; then
    printf '%s\n' 'FAIL: Mednafen, US CUE, or System Card path is unavailable' >&2
    exit 1
fi
if [[ ! "$rng_consumer_sample_limit" =~ ^[0-9]+$ ]] ||
   (( rng_consumer_sample_limit < 512 || rng_consumer_sample_limit > 65536 )); then
    printf '%s\n' 'FAIL: THERON_CAPTURE_RNG_CONSUMER_SAMPLE_LIMIT must be an integer from 512 through 65536' >&2
    exit 1
fi
if [[ ! "$rng_consumer_window_limit" =~ ^[0-9]+$ ]] ||
   (( rng_consumer_window_limit < 1 || rng_consumer_window_limit > 1024 )); then
    printf '%s\n' 'FAIL: THERON_CAPTURE_RNG_CONSUMER_WINDOW_LIMIT must be an integer from 1 through 1024' >&2
    exit 1
fi
if [[ -n "$pce_fast_main_ram_consumer_range" ]]; then
    if [[ "$capture_mednafen_module" != pce_fast ]] ||
       [[ ! "$pce_fast_main_ram_consumer_range" =~ ^[[:xdigit:]]{1,6}-[[:xdigit:]]{1,6}$ ]]; then
        printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_MAIN_RAM_CONSUMER_RANGE requires the pce_fast module and two hexadecimal addresses' >&2
        exit 1
    fi
    range_first_text=${pce_fast_main_ram_consumer_range%%-*}
    range_last_text=${pce_fast_main_ram_consumer_range#*-}
    range_first=$((16#$range_first_text))
    range_last=$((16#$range_last_text))
    if (( range_first > range_last || range_last > 0x1FFFFF )); then
        printf '%s\n' 'FAIL: PCE Fast consumer range must be ordered and end at or below 1fffff' >&2
        exit 1
    fi
fi
if [[ -n "$pce_fast_main_ram_target_write_range" ]]; then
    if [[ "$capture_mednafen_module" != pce_fast ]] ||
       [[ ! "$pce_fast_main_ram_target_write_range" =~ ^[[:xdigit:]]{1,6}-[[:xdigit:]]{1,6}$ ]]; then
        printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_MAIN_RAM_TARGET_WRITE_RANGE requires the pce_fast module and two hexadecimal addresses' >&2
        exit 1
    fi
    target_write_first_text=${pce_fast_main_ram_target_write_range%%-*}
    target_write_last_text=${pce_fast_main_ram_target_write_range#*-}
    target_write_first=$((16#$target_write_first_text))
    target_write_last=$((16#$target_write_last_text))
    if (( target_write_first > target_write_last || target_write_last > 0x1FFFFF )); then
        printf '%s\n' 'FAIL: PCE Fast target-write range must be ordered and end at or below 1fffff' >&2
        exit 1
    fi
    pce_fast_main_ram_target_write_range_receipt=$(printf '%06x-%06x' \
        "$target_write_first" "$target_write_last")
else
    pce_fast_main_ram_target_write_range_receipt=none
fi
if [[ "$pce_fast_main_ram_target_write_writer_pc_filter" != all &&
      "$pce_fast_main_ram_target_write_writer_pc_filter" != 3809,3810 ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_MAIN_RAM_TARGET_WRITE_WRITER_PC_FILTER must be all or 3809,3810' >&2
    exit 1
fi
if [[ "$pce_fast_main_ram_target_write_writer_pc_filter" != all &&
      -z "$pce_fast_main_ram_target_write_range" ]]; then
    printf '%s\n' 'FAIL: a writer-PC filter requires THERON_CAPTURE_PCE_FAST_MAIN_RAM_TARGET_WRITE_RANGE' >&2
    exit 1
fi
if [[ ! "$movement_data_read_sample_limit" =~ ^[0-9]+$ ]] ||
   (( movement_data_read_sample_limit < 1 || movement_data_read_sample_limit > 256 )); then
    printf '%s\n' 'FAIL: THERON_CAPTURE_MOVEMENT_DATA_READ_SAMPLE_LIMIT must be an integer from 1 through 256' >&2
    exit 1
fi
if [[ ! "$vdc_io_trace_limit" =~ ^[0-9]+$ ]] ||
   (( vdc_io_trace_limit < 65536 || vdc_io_trace_limit > 2097152 )); then
    printf '%s\n' 'FAIL: THERON_CAPTURE_VDC_IO_TRACE_LIMIT must be an integer from 65536 through 2097152' >&2
    exit 1
fi
if [[ "$capture_pce_fast_vram_commit_trace" != 0 &&
      "$capture_pce_fast_vram_commit_trace" != 1 ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_VRAM_COMMIT_TRACE must be 0 or 1' >&2
    exit 1
fi
if [[ -n "$pce_fast_frame_snapshot_frame" ]]; then
    if [[ ! "$pce_fast_frame_snapshot_frame" =~ ^[0-9]+$ ]] ||
       (( ${#pce_fast_frame_snapshot_frame} > 8 )) ||
       (( 10#$pce_fast_frame_snapshot_frame < 1 ||
          10#$pce_fast_frame_snapshot_frame > 10000000 )); then
        printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_FRAME_SNAPSHOT_FRAME must be an integer from 1 through 10000000' >&2
        exit 1
    fi
    pce_fast_frame_snapshot_frame=$(normalize_decimal_limit "$pce_fast_frame_snapshot_frame")
    if [[ "$capture_mednafen_module" != pce_fast || -z "$replay_input_script" ]]; then
        printf '%s\n' 'FAIL: exact-frame VDC snapshots require PCE Fast and a scripted input timeline' >&2
        exit 1
    fi
fi
if [[ "$pce_fast_map_reader_context_verify" != 0 &&
      "$pce_fast_map_reader_context_verify" != 1 ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_MAP_READER_CONTEXT_VERIFY must be 0 or 1' >&2
    exit 1
fi
if [[ "$pce_fast_map_reader_context_verify" == 1 &&
      "$capture_mednafen_module" != pce_fast ]]; then
    printf '%s\n' 'FAIL: map-reader consumer-context verification requires the pce_fast module' >&2
    exit 1
fi
if [[ "$pce_fast_vram_commit_start_at_track02" != 0 &&
      "$pce_fast_vram_commit_start_at_track02" != 1 ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_VRAM_COMMIT_START_AT_TRACK02 must be 0 or 1' >&2
    exit 1
fi
if [[ "$pce_fast_vram_commit_start_at_track02" == 1 &&
      "$capture_pce_fast_vram_commit_trace" != 1 ]]; then
    printf '%s\n' 'FAIL: starting VWR trace at Track 02 requires VRAM commit tracing' >&2
    exit 1
fi
if [[ -n "$pce_fast_vram_commit_start_at_input" &&
      ! "$pce_fast_vram_commit_start_at_input" =~ ^[[:xdigit:]]{4}:[[:xdigit:]]{4}$ ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_VRAM_COMMIT_START_AT_INPUT must be four-digit PC and raw input hex (PC:RAW)' >&2
    exit 1
fi
if [[ -n "$pce_fast_vram_commit_start_at_input" &&
      ( "$capture_pce_fast_vram_commit_trace" != 1 ||
        "$pce_fast_vram_commit_start_at_track02" == 1 ) ]]; then
    printf '%s\n' 'FAIL: input-gated VWR tracing requires VWR commits and cannot be combined with Track 02 gating' >&2
    exit 1
fi
if [[ "$capture_pointer_c1df_trace" != 0 &&
      "$capture_pointer_c1df_trace" != 1 ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_POINTER_C1DF_TRACE must be 0 or 1' >&2
    exit 1
fi
if [[ "$capture_pointer_c1df_trace" == 1 &&
      "$capture_mednafen_module" != pce_fast ]]; then
    printf '%s\n' 'FAIL: C1DF pointer tracing requires the PCE Fast module' >&2
    exit 1
fi
if [[ "$capture_pce_fast_vram_commit_trace" == 1 &&
      "$capture_mednafen_module" != pce_fast ]]; then
    printf '%s\n' 'FAIL: PCE Fast VRAM commit tracing requires THERON_CAPTURE_MEDNAFEN_MODULE=pce_fast' >&2
    exit 1
fi
if [[ ! "$pce_fast_44d2_follow_limit" =~ ^[0-9]+$ ]] ||
   (( pce_fast_44d2_follow_limit < 1 || pce_fast_44d2_follow_limit > 2048 )); then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_44D2_FOLLOW_LIMIT must be an integer from 1 through 2048' >&2
    exit 1
fi
if [[ ! "$pce_fast_d349_follow_limit" =~ ^[0-9]+$ ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_D349_FOLLOW_LIMIT must be an integer from 0 through 8192' >&2
    exit 1
fi
while [[ "$pce_fast_d349_follow_limit" == 0* &&
         "$pce_fast_d349_follow_limit" != 0 ]]; do
    pce_fast_d349_follow_limit=${pce_fast_d349_follow_limit#0}
done
if (( ${#pce_fast_d349_follow_limit} > 4 )); then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_D349_FOLLOW_LIMIT must be an integer from 0 through 8192' >&2
    exit 1
fi
pce_fast_d349_follow_limit=$((10#$pce_fast_d349_follow_limit))
if (( pce_fast_d349_follow_limit > 8192 )); then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_D349_FOLLOW_LIMIT must be an integer from 0 through 8192' >&2
    exit 1
fi
if (( pce_fast_d349_follow_limit > 0 )) &&
   [[ "$capture_mednafen_module" != pce_fast ]]; then
    printf '%s\n' 'FAIL: D349 follow tracing requires THERON_CAPTURE_MEDNAFEN_MODULE=pce_fast' >&2
    exit 1
fi
if [[ ! "$pce_fast_d334_follow_limit" =~ ^[0-9]+$ ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_D334_FOLLOW_LIMIT must be an integer from 0 through 1000000' >&2
    exit 1
fi
while [[ "$pce_fast_d334_follow_limit" == 0* &&
         "$pce_fast_d334_follow_limit" != 0 ]]; do
    pce_fast_d334_follow_limit=${pce_fast_d334_follow_limit#0}
done
if (( ${#pce_fast_d334_follow_limit} > 7 )); then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_D334_FOLLOW_LIMIT must be an integer from 0 through 1000000' >&2
    exit 1
fi
pce_fast_d334_follow_limit=$((10#$pce_fast_d334_follow_limit))
if (( pce_fast_d334_follow_limit > 1000000 )); then
    printf '%s\n' 'FAIL: THERON_CAPTURE_PCE_FAST_D334_FOLLOW_LIMIT must be an integer from 0 through 1000000' >&2
    exit 1
fi
if (( pce_fast_d334_follow_limit > 0 )) &&
   [[ "$capture_mednafen_module" != pce_fast ]]; then
    printf '%s\n' 'FAIL: D334 follow tracing requires THERON_CAPTURE_MEDNAFEN_MODULE=pce_fast' >&2
    exit 1
fi
if [[ ! "$input_trace_limit" =~ ^[0-9]+$ ]] ||
   (( input_trace_limit < 65536 || input_trace_limit > 8388608 )); then
    printf '%s\n' 'FAIL: THERON_CAPTURE_INPUT_TRACE_LIMIT must be an integer from 65536 through 8388608' >&2
    exit 1
fi
if [[ ! "$input_trace_start_frame" =~ ^[0-9]+$ ]] ||
   (( input_trace_start_frame > 4294967295 )); then
    printf '%s\n' 'FAIL: THERON_CAPTURE_INPUT_TRACE_START_FRAME must be an integer from 0 through 4294967295' >&2
    exit 1
fi

md5_file() {
    if command -v md5 >/dev/null 2>&1; then
        md5 -q "$1"
    elif command -v md5sum >/dev/null 2>&1; then
        md5sum "$1" | awk '{print $1}'
    else
        return 1
    fi
}

sha256_file() {
    if command -v shasum >/dev/null 2>&1; then
        shasum -a 256 "$1" | awk '{print $1}'
    elif command -v sha256sum >/dev/null 2>&1; then
        sha256sum "$1" | awk '{print $1}'
    else
        return 1
    fi
}

capture_profile_scancode() {
    local key=$1
    awk -v key="$key" '
        $1 == key && $2 == "keyboard" && $3 == "0x0" { print $4; exit }
    ' "$configured_home/mednafen.cfg"
}

capture_profile_binding() {
    local key=$1
    awk -v key="$key" '
        $1 == key && $2 == "keyboard" && $3 == "0x0" { print $4; exit }
    ' "$configured_home/mednafen.cfg"
}

capture_host_code_for_mapping() {
    local key=$1
    local scancode=$2
    case "$key:$scancode" in
        # The checked-in external capture home uses keypad 3/2 and WASD.
        i:91) printf '%s' 85 ;;
        ii:90) printf '%s' 84 ;;
        up:26) printf '%s' 13 ;;
        down:22) printf '%s' 1 ;;
        left:4) printf '%s' 0 ;;
        right:7) printf '%s' 2 ;;
        # The normal macOS home may use number-row 3/2 and arrow keys.
        # Mednafen stores SDL scancodes: 3 is 32 and 2 is 31.
        i:32) printf '%s' 20 ;;
        ii:31) printf '%s' 19 ;;
        up:82) printf '%s' 126 ;;
        down:81) printf '%s' 125 ;;
        left:80) printf '%s' 123 ;;
        right:79) printf '%s' 124 ;;
        # Keep physical-I/II profiles usable when supplied by an older
        # Mednafen template; the mapping is still authenticated by cfg.
        i:12) printf '%s' 34 ;;
        # Stable letter bindings avoid keyboard-layout-dependent punctuation
        # on macOS. SDL_SCANCODE_Z/X are 29/27; Quartz virtual keycodes are 6/7.
        i:29) printf '%s' 6 ;;
        ii:27) printf '%s' 7 ;;
        # SDL_SCANCODE_COMMA/SDL_SCANCODE_PERIOD are common on compact
        # Mac keyboards when Button I/II have been assigned to `,`/`.`.
        # Quartz uses virtual keycodes 43/47 for those two keys.  Accept
        # either punctuation key for either PCE button; the Mednafen cfg is
        # the authority for which one is Button I versus Button II.
        i:54) printf '%s' 43 ;;
        i:55) printf '%s' 47 ;;
        ii:54) printf '%s' 43 ;;
        ii:55) printf '%s' 47 ;;
        *) return 1 ;;
    esac
}

capture_x11_key_for_mapping() {
    local key=$1
    local scancode=$2
    theron_x11_key_for_sdl_mapping "$key" "$scancode"
}

capture_host_key_for_label() {
    local label=$1
    if [[ "$host_input_backend" == xdotool_x11 ]]; then
        case "$label" in
            run|return) printf '%s' Return ;;
            select) printf '%s' Tab ;;
            i) printf '%s' "$capture_i_x11_key" ;;
            ii) printf '%s' "$capture_ii_x11_key" ;;
            up) printf '%s' "$capture_up_x11_key" ;;
            down) printf '%s' "$capture_down_x11_key" ;;
            left) printf '%s' "$capture_left_x11_key" ;;
            right) printf '%s' "$capture_right_x11_key" ;;
            *) return 1 ;;
        esac
    else
        case "$label" in
            run|return) printf '%s' 36 ;;
            select) printf '%s' 48 ;;
            i) printf '%s' "$capture_i_host_code" ;;
            ii) printf '%s' "$capture_ii_host_code" ;;
            up) printf '%s' "$capture_up_host_code" ;;
            down) printf '%s' "$capture_down_host_code" ;;
            left) printf '%s' "$capture_left_host_code" ;;
            right) printf '%s' "$capture_right_host_code" ;;
            *) return 1 ;;
        esac
    fi
}

require_capture_profile_mappings() {
    if [[ ! -f "$configured_home/mednafen.cfg" ]]; then
        printf '%s\n' 'FAIL: THERON_MEDNAFEN_HOME has no Mednafen configuration file' >&2
        exit 1
    fi

    # Mednafen's PCE defaults and the user's explicit macOS profile are both
    # valid. Resolve the host key from the actual SDL scancode instead of
    # silently sending a non-PCE key when the profile uses number-row or
    # keypad Button I/II bindings.
    local run_scancode select_scancode
    run_scancode=$(capture_profile_scancode pce.input.port1.gamepad.run)
    select_scancode=$(capture_profile_scancode pce.input.port1.gamepad.select)
    if [[ "$run_scancode" != 40 || "$select_scancode" != 43 ]]; then
        printf 'FAIL: THERON_MEDNAFEN_HOME must retain RUN=40 and SELECT=43 (got RUN=%s SELECT=%s)\n' \
            "${run_scancode:-missing}" "${select_scancode:-missing}" >&2
        exit 1
    fi

    local key label scancode host_code
    for key in i ii up down left right; do
        case "$key" in
            i) label=I ;;
            ii) label=II ;;
            up) label=UP ;;
            down) label=DOWN ;;
            left) label=LEFT ;;
            right) label=RIGHT ;;
        esac
        scancode=$(capture_profile_scancode "pce.input.port1.gamepad.$key")
        host_code=$(capture_host_code_for_mapping "$key" "$scancode" || true)
        local x11_key
        x11_key=$(capture_x11_key_for_mapping "$key" "$scancode" || true)
        if [[ "$host_input_backend" == xdotool_x11 && -z "$x11_key" ]]; then
            printf 'FAIL: THERON_MEDNAFEN_HOME does not retain a supported X11 %s mapping (SDL scancode %s)\n' \
                "$label" "${scancode:-missing}" >&2
            exit 1
        fi
        if [[ "$host_input_backend" == quartz && -z "$host_code" ]]; then
            printf 'FAIL: THERON_MEDNAFEN_HOME does not retain a supported %s mapping (SDL scancode %s)\n' \
                "$label" "${scancode:-missing}" >&2
            exit 1
        fi
        printf -v "capture_${key}_host_code" '%s' "$host_code"
        printf -v "capture_${key}_x11_key" '%s' "$x11_key"
    done
    if [[ "$capture_mednafen_module" == pce_fast ]]; then
        # PCE Fast owns a separate Mednafen input profile. Mirror the
        # operator's authenticated PCE scancodes into that profile as
        # command-line overrides so host key delivery reaches its pad.
        local pce_scancode
        for key in run select i ii up down left right; do
            pce_scancode=$(capture_profile_scancode "pce.input.port1.gamepad.$key")
            if [[ ! "$pce_scancode" =~ ^[0-9]+$ ]]; then
                printf 'FAIL: THERON_MEDNAFEN_HOME has no numeric PCE %s mapping\n' \
                    "$key" >&2
                exit 1
            fi
            capture_input_args+=(
                "-pce_fast.input.port1.gamepad.$key"
                "keyboard 0x0 $pce_scancode"
            )
        done
    fi
    if [[ "$host_input_backend" == xdotool_x11 ]]; then
        local grab_binding
        grab_binding=$(capture_profile_binding command.toggle_grab)
        input_grab_x11_chord=$(theron_x11_chord_for_sdl_binding "$grab_binding" || true)
        if [[ -z "$input_grab_x11_chord" ]]; then
            printf 'FAIL: THERON_MEDNAFEN_HOME has no supported keyboard command.toggle_grab binding (got %s)\n' \
                "${grab_binding:-missing}" >&2
            exit 1
        fi
    fi
}

track02_mode=$(awk '
    /^[[:space:]]*TRACK[[:space:]]+02[[:space:]]+MODE1\/(2352|2048)[[:space:]]*$/ {
        if ($0 ~ /MODE1\/2352/) print "MODE1/2352"; else print "MODE1/2048"
        exit
    }
' "$cue")
if [[ "$track02_mode" != 'MODE1/2352' && "$track02_mode" != 'MODE1/2048' ]]; then
    printf '%s\n' 'FAIL: CUE has no safe TRACK 02 MODE1/2352 or MODE1/2048 member' >&2
    exit 1
fi
track02_index1_sector=$(awk '
    BEGIN { track02 = 0 }
    /^[[:space:]]*TRACK[[:space:]]+02[[:space:]]+MODE1\/(2352|2048)[[:space:]]*$/ { track02 = 1; next }
    /^[[:space:]]*TRACK[[:space:]]+/ { track02 = 0 }
    track02 && /^[[:space:]]*INDEX[[:space:]]+01[[:space:]]+[0-9][0-9]:[0-9][0-9]:[0-9][0-9]/ {
        split($3, time, ":")
        print (time[1] * 60 + time[2]) * 75 + time[3]
        exit
    }
' "$cue")
if [[ ! "$track02_index1_sector" =~ ^[0-9]+$ ]]; then
    printf '%s\n' 'FAIL: CUE has no valid Track 02 INDEX 01 file offset' >&2
    exit 1
fi
track02_sector_bytes=2352
if [[ "$track02_mode" == 'MODE1/2048' ]]; then
    track02_sector_bytes=2048
fi
track02_index1_file_offset=$((track02_index1_sector * track02_sector_bytes))
track02_member=$(awk '
    BEGIN { quote = sprintf("%c", 34) }
    /^[[:space:]]*FILE[[:space:]]+/ {
        line = $0
        sub(/^[[:space:]]*FILE[[:space:]]+/, "", line)
        if (substr(line, 1, 1) == quote) {
            line = substr(line, 2)
            sub(/[[:space:]]+(BINARY|WAVE)[[:space:]]*$/, "", line)
            sub(quote "$", "", line)
        } else {
            sub(/[[:space:]]+(BINARY|WAVE)[[:space:]]*$/, "", line)
        }
        file = line
        next
    }
    /^[[:space:]]*TRACK[[:space:]]+02[[:space:]]+MODE1\/(2352|2048)[[:space:]]*$/ {
        print file
        exit
    }
' "$cue")
if [[ -z "$track02_member" || "$track02_member" == */* || "$track02_member" == *\\* ]]; then
    printf '%s\n' 'FAIL: CUE has no safe TRACK 02 data member' >&2
    exit 1
fi
track02_path="$(dirname -- "$cue")/$track02_member"
capture_clonecd_track02=0
clonecd_start=
clonecd_count=
if [[ "$track02_mode" == 'MODE1/2352' && -f "$track02_path" ]]; then
    # The authentic US CloneCD cue stores all tracks in one BIN. Accept only
    # the known Track 02 span, bounded by Track 02 INDEX 01 and the next track's
    # INDEX 01 in the same source file.
    clonecd_range=$(awk '
        BEGIN { quote = sprintf("%c", 34) }
        /^[[:space:]]*FILE[[:space:]]+/ {
            line = $0
            sub(/^[[:space:]]*FILE[[:space:]]+/, "", line)
            if (substr(line, 1, 1) == quote) {
                line = substr(line, 2)
                sub(/[[:space:]]+(BINARY|WAVE)[[:space:]]*$/, "", line)
                sub(quote "$", "", line)
            } else {
                sub(/[[:space:]]+(BINARY|WAVE)[[:space:]]*$/, "", line)
            }
            current_file = line
            if (expect_next_track02_index && current_file != track02_file) invalid_range = 1
        }
        /^[[:space:]]*TRACK[[:space:]]+/ {
            if ($2 == "02" && $3 == "MODE1/2352") {
                track02_file = current_file
                in_track02 = 1
            } else if (in_track02) {
                in_track02 = 0
                expect_next_track02_index = 1
            } else if (expect_next_track02_index) {
                invalid_range = 1
            }
        }
        /^[[:space:]]*INDEX[[:space:]]+01[[:space:]]+[0-9][0-9]:[0-9][0-9]:[0-9][0-9]/ {
            split($3, time, ":")
            sector = (time[1] * 60 + time[2]) * 75 + time[3]
            if (in_track02 && current_file == track02_file && !have_start) {
                start = sector
                have_start = 1
            } else if (expect_next_track02_index && have_start && !have_end && current_file == track02_file) {
                end = sector
                have_end = 1
                expect_next_track02_index = 0
            }
        }
        END { if (!invalid_range && have_start && have_end && end > start) print start, end - start }
    ' "$cue")
    read -r clonecd_start clonecd_count <<<"$clonecd_range"
    if [[ "$clonecd_start" == 3234 && "$clonecd_count" == 3371 ]]; then
        capture_clonecd_track02=1
    fi
fi
capture_cue="$cue"
capture_cue_needs_split_iso=0
capture_split_iso_cache="${HOME:-}/.firestaff/cache/theron/TQUS02-ceb02343868f80cec899e9b239aff2da.iso"
capture_jp_iso_head="$(dirname -- "$cue")/TQJP19.iso"
capture_jp_iso_tail="$(dirname -- "$cue")/TQJP02End.iso"
if [[ ! -f "$track02_path" && "$track02_mode" == 'MODE1/2048' &&
      ( "$track02_member" == 'TQUS02.iso' ||
        "$track02_member" == 'TQUS02End.iso' ) &&
      -f "$capture_split_iso_cache" ]]; then
    split_iso_md5=$(md5_file "$capture_split_iso_cache") || split_iso_md5=
    if [[ "$split_iso_md5" == ceb02343868f80cec899e9b239aff2da ]]; then
        # The supplied retail CUE names TQUS02.iso, while Decode.bat's real
        # split distribution stores that Track 02 payload as TQUS19.iso
        # followed by TQUS02End.iso. The production intake assembles and hashes this exact ISO.
        # Give Mednafen a private normalized CUE so
        # the capture consumes the same authenticated bytes rather than
        # silently falling back to the incomplete/missing member.
        capture_cue_needs_split_iso=1
        track02_path="$capture_split_iso_cache"
    fi
fi
if [[ ! -f "$track02_path" && "$track02_mode" == 'MODE1/2048' &&
      ( "$track02_member" == 'TQJP02.iso' ||
        "$track02_member" == 'TQJP02End.iso' ) &&
      -f "$capture_jp_iso_head" && -f "$capture_jp_iso_tail" ]]; then
    jp_head_md5=$(md5_file "$capture_jp_iso_head") || jp_head_md5=
    jp_tail_md5=$(md5_file "$capture_jp_iso_tail") || jp_tail_md5=
    if [[ "$jp_head_md5" == f9f069a5e489b91207f3156059b756f1 &&
          "$jp_tail_md5" == 397039af02d50d15c70b74088eb8a1cb ]]; then
        capture_split_iso_cache="${HOME:-}/.firestaff/cache/theron/TQJP02-62a39bbf43415c9739c41c2481080a49.iso"
        mkdir -p "$(dirname -- "$capture_split_iso_cache")"
        if [[ ! -f "$capture_split_iso_cache" ]] ||
           [[ "$(md5_file "$capture_split_iso_cache" || true)" != 62a39bbf43415c9739c41c2481080a49 ]]; then
            capture_split_iso_tmp="$capture_split_iso_cache.tmp.$$"
            cat -- "$capture_jp_iso_head" "$capture_jp_iso_tail" > "$capture_split_iso_tmp"
            if [[ "$(md5_file "$capture_split_iso_tmp" || true)" != 62a39bbf43415c9739c41c2481080a49 ]]; then
                rm -f -- "$capture_split_iso_tmp"
                printf '%s\n' 'FAIL: JP split Track 02 projection hash mismatch' >&2
                exit 1
            fi
            mv -f -- "$capture_split_iso_tmp" "$capture_split_iso_cache"
        fi
        capture_cue_needs_split_iso=1
        track02_path="$capture_split_iso_cache"
    fi
fi
if [[ ! -f "$track02_path" ]]; then
    printf '%s\n' 'FAIL: CUE TRACK 02 payload is unavailable' >&2
    exit 1
fi
system_card_md5=$(md5_file "$system_card") || {
    printf '%s\n' 'FAIL: md5 or md5sum is required for authentic media capture' >&2
    exit 1
}
system_card_runtime_md5=unverified
track02_md5=unverified
if [[ "$capture_clonecd_track02" == 0 ]]; then
    track02_md5=$(md5_file "$track02_path") || {
        printf '%s\n' 'FAIL: could not hash CUE TRACK 02 payload' >&2
        exit 1
    }
fi
track02_source_path="$track02_path"
track02_raw_source_md5=not_provided
track02_raw_iso_projection=not_requested
if [[ -n "$track02_raw_source_bin" ]]; then
    if [[ "$track02_mode" != MODE1/2048 || "$capture_mednafen_module" != pce_fast ]]; then
        printf '%s\n' 'FAIL: a raw Track 02 source BIN may be paired only with a PCE Fast MODE1/2048 CUE' >&2
        exit 1
    fi
    projection_receipt=$(python3 "$script_dir/verify_theron_track02_raw_iso_projection.py" \
        "$track02_raw_source_bin" "$track02_path") || exit 1
    printf '%s\n' "$projection_receipt"
    track02_source_path="$track02_raw_source_bin"
    track02_raw_source_md5=${projection_receipt#*raw_md5=}
    track02_raw_source_md5=${track02_raw_source_md5%% *}
    track02_raw_iso_projection=passed
fi
if [[ "$pce_fast_map_reader_context_verify" == 1 ]]; then
    map_reader_track02_md5=$track02_md5
    if [[ -n "$track02_raw_source_bin" ]]; then
        map_reader_track02_md5=$track02_raw_source_md5
    fi
    if [[ "$map_reader_track02_md5" != b7afb338ad31be1025b53f9aff12d73a &&
          "$map_reader_track02_md5" != f23601102138f87c33025877767ebf76 ]]; then
        printf '%s\n' 'FAIL: map-reader context verification requires authenticated raw JP or US Track 02' >&2
        exit 1
    fi
fi
if [[ "$pce_fast_syscard_return_follow_trace" == 1 &&
      ( "$track02_mode" != MODE1/2352 ||
        "$track02_md5" != b7afb338ad31be1025b53f9aff12d73a ) &&
      "$track02_raw_iso_projection" != passed ]]; then
    printf '%s\n' 'FAIL: System Card return-follow capture requires authenticated JP raw Track 02 or its verified ISO projection' >&2
    exit 1
fi
if [[ "$pce_fast_syscard_branch_successor_trace" == 1 &&
      ( "$track02_mode" != MODE1/2352 ||
        "$track02_md5" != b7afb338ad31be1025b53f9aff12d73a ) &&
      "$track02_raw_iso_projection" != passed ]]; then
    printf '%s\n' 'FAIL: System Card branch-successor capture requires authenticated JP raw Track 02 or its verified ISO projection' >&2
    exit 1
fi
mednafen_binary_md5=$(md5_file "$mednafen_bin") || {
    printf '%s\n' 'FAIL: could not hash the instrumented Mednafen binary' >&2
    exit 1
}
if [[ "$system_card_md5" != ff1a674273fe3540ccef576376407d1d ]]; then
    printf '%s\n' 'FAIL: System Card 3.0 MD5 mismatch' >&2
    exit 1
fi
if [[ ! "$seconds" =~ ^[1-9][0-9]*$ ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_SECONDS must be a positive integer' >&2
    exit 1
fi
if [[ ! "$capture_startup_grace" =~ ^[1-9][0-9]*$ ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_STARTUP_GRACE must be a positive integer' >&2
    exit 1
fi
if [[ "$capture_sound" != 0 && "$capture_sound" != 1 ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_SOUND must be 0 or 1' >&2
    exit 1
fi
if [[ "$capture_mednafen_module" != pce && "$capture_mednafen_module" != pce_fast ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_MEDNAFEN_MODULE must be pce or pce_fast' >&2
    exit 1
fi
require_mednafen_module() {
    local requested=$1
    local help_output

    # Fail before media setup when the selected binary does not actually
    # contain the requested core. Some macOS builds expose only `pce`; passing
    # `pce_fast` to those builds otherwise leaves an expensive, empty capture
    # with no trustworthy runtime receipt.
    # The module probe initializes SDL on some Mednafen builds. Reuse the
    # capture driver's selection so headless hosts use the configured dummy
    # driver instead of failing before the module list is printed.
    if [[ -n "$capture_sdl_video_driver" ]]; then
        help_output=$(SDL_VIDEODRIVER="$capture_sdl_video_driver" \
                      SDL_AUDIODRIVER=dummy \
                      "$mednafen_bin" -help 2>&1 || true)
    else
        # An empty driver selects SDL's native default on interactive hosts.
        help_output=$(SDL_AUDIODRIVER=dummy \
                      "$mednafen_bin" -help 2>&1 || true)
    fi
    if printf '%s\n' "$help_output" |
       awk -v requested="$requested" '
           /^ Emulation modules:/ {
               for (i = 3; i <= NF; ++i)
                   if ($i == requested) found = 1
           }
           END { exit(found ? 0 : 1) }
       '; then
        return 0
    fi

    # Some instrumented 1.32.1 macOS builds omit the module-list block from
    # -help even though the compiled PCE core is present and selectable. Keep
    # the source-compatible `pce` fallback, but never infer `pce_fast` from a
    # string in the binary: its command-line settings differ and a string
    # match can accept a build that rejects -force_module pce_fast.
    case "$requested" in
        pce)
            if grep -aFq 'PC Engine (CD)/TurboGrafx 16 (CD)/SuperGrafx' "$mednafen_bin" &&
               grep -aFq '.pce' "$mednafen_bin"; then
                return 0
            fi
            ;;
        pce_fast)
            # No help-less fallback is safe for pce_fast.
            ;;
    esac
    printf 'FAIL: MEDNAFEN_BIN does not expose the requested emulation module: %s\n' \
        "$requested" >&2
    exit 1
}
require_mednafen_module "$capture_mednafen_module"
if [[ -z "$capture_shutdown_signal" ]]; then
    if [[ "$capture_mednafen_module" == pce_fast ]]; then
        capture_shutdown_signal=TERM
    else
        capture_shutdown_signal=INT
    fi
fi
if [[ "$capture_pce_fast_vram_commit_trace" == 1 ]] &&
   ! grep -aFq 'FIRESTAFF_THERON_PCE_FAST_VRAM_COMMIT_TRACE' "$mednafen_bin"; then
    # A PCE Fast module and its controller trace are insufficient for a
    # viewport capture. Reject the stale partial instrumentation before it
    # can consume an authentic-media capture window and later fail without a
    # bounded producer receipt.
    printf '%s\n' 'FAIL: MEDNAFEN_BIN lacks the required PCE Fast VRAM commit instrumentation' >&2
    exit 1
fi
if [[ "$capture_shutdown_signal" != INT && "$capture_shutdown_signal" != TERM ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_SHUTDOWN_SIGNAL must be INT or TERM' >&2
    exit 1
fi
if [[ -n "$configured_home" && ! -d "$configured_home" ]]; then
    printf '%s\n' 'FAIL: THERON_MEDNAFEN_HOME must name an existing Mednafen configuration directory' >&2
    exit 1
fi
if [[ -n "$autoload_state" && ! -f "$autoload_state" ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_AUTOLOAD_STATE must name an existing Mednafen state file' >&2
    exit 1
fi
if [[ -n "$autoload_state" ]]; then
    # Savestates are gzip-compressed binary files and may contain NUL bytes;
    # decode their prefix as hexadecimal instead of placing raw bytes in a
    # shell variable (which otherwise emits a shell warning on NUL bytes).
    autoload_state_magic=$(od -An -tx1 -N4 "$autoload_state" | tr -d '[:space:]')
    if [[ "$autoload_state_magic" == '4855424d' ]]; then
        printf '%s\n' 'FAIL: THERON_CAPTURE_AUTOLOAD_STATE points to HUBM SRAM, not a Mednafen savestate' >&2
        exit 1
    fi
fi
autoload_state_md5=none
if [[ -n "$autoload_state" ]]; then
    autoload_state_md5=$(md5_file "$autoload_state") || {
        printf '%s\n' 'FAIL: could not hash the authentic Mednafen autoload state' >&2
        exit 1
    }
fi
if [[ -n "$autoload_movie" && ! -f "$autoload_movie" ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_AUTOLOAD_MOVIE must name an existing Mednafen movie file' >&2
    exit 1
fi
if [[ -n "$autoload_state" && -n "$autoload_movie" ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_AUTOLOAD_STATE and THERON_CAPTURE_AUTOLOAD_MOVIE cannot be combined' >&2
    exit 1
fi
if [[ -n "$post_dungeon_ordinal" && ! "$post_dungeon_ordinal" =~ ^[0-6]$ ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_POST_DUNGEON_ORDINAL must be 0..6' >&2
    exit 1
fi
if [[ "$replay_post_dungeon_overlay" != 0 && "$replay_post_dungeon_overlay" != 1 ]]; then
    printf '%s\n' 'FAIL: THERON_CAPTURE_REPLAY_POST_DUNGEON_OVERLAY must be 0 or 1' >&2
    exit 1
fi
post_dungeon_overlay_iso=
if [[ "$replay_post_dungeon_overlay" == 1 ]]; then
    if [[ -z "$post_dungeon_ordinal" || "$track02_mode" != MODE1/2048 ||
          "$track02_md5" != ceb02343868f80cec899e9b239aff2da ]]; then
        printf '%s\n' 'FAIL: post-dungeon overlay replay requires an ordinal and the exact US MODE1/2048 Track 02' >&2
        exit 1
    fi
    post_dungeon_overlay_iso=$track02_path
fi
if [[ "$host_input_requested" == 1 ]]; then
    if [[ "$capture_input_device" != gamepad ]]; then
        printf '%s\n' 'FAIL: host keyboard sequences require THERON_CAPTURE_INPUT_DEVICE=gamepad' >&2
        exit 1
    fi
    case "$(uname -s)" in
        Darwin) host_input_backend=quartz ;;
        Linux)
            host_input_backend=xdotool_x11
            if [[ "$capture_sdl_video_driver" != x11 ]] ||
               ! command -v xdotool >/dev/null 2>&1; then
                printf '%s\n' 'FAIL: Linux host input requires SDL_VIDEODRIVER=x11 and xdotool' >&2
                exit 1
            fi
            ;;
        *)
            printf '%s\n' 'FAIL: host keyboard capture supports only macOS Quartz or Linux X11' >&2
            exit 1
            ;;
    esac
    if [[ -z "$configured_home" ]]; then
        printf '%s\n' 'FAIL: THERON_CAPTURE_HOST_KEY requires THERON_MEDNAFEN_HOME with an explicit PCE input mapping' >&2
        exit 1
    fi
    require_capture_profile_mappings
    if [[ -n "$host_key_sequence" && ( -n "$host_key" || -n "$host_key_delays" ) ]]; then
        printf '%s\n' 'FAIL: THERON_CAPTURE_HOST_KEY_SEQUENCE cannot be combined with HOST_KEY or HOST_KEY_DELAYS' >&2
        exit 1
    fi
    if [[ -n "$host_key_sequence" && ! "$host_key_sequence" =~ ^(run|return|ii|i|select|up|down|left|right)@[0-9]+(,(run|return|ii|i|select|up|down|left|right)@[0-9]+)*$ ]]; then
        printf '%s\n' 'FAIL: THERON_CAPTURE_HOST_KEY_SEQUENCE must be comma-separated PCE key@seconds entries' >&2
        exit 1
    fi
    if [[ -n "$host_key_holds" ]]; then
        if [[ ! "$host_key_holds" =~ ^[1-9][0-9]*(,[1-9][0-9]*)*$ ]]; then
            printf '%s\n' 'FAIL: THERON_CAPTURE_HOST_KEY_HOLDS must be comma-separated positive seconds' >&2
            exit 1
        fi
        IFS=',' read -r -a host_key_hold_entries <<<"$host_key_holds"
        IFS=',' read -r -a host_key_sequence_entries <<<"$host_key_sequence"
        if (( ${#host_key_hold_entries[@]} != ${#host_key_sequence_entries[@]} )); then
            printf '%s\n' 'FAIL: THERON_CAPTURE_HOST_KEY_HOLDS must match the host-key sequence length' >&2
            exit 1
        fi
    fi
    if [[ -z "$host_key_sequence" && "$host_key" != run && "$host_key" != return && "$host_key" != i && "$host_key" != ii && "$host_key" != select && "$host_key" != up && "$host_key" != down && "$host_key" != left && "$host_key" != right ]]; then
        printf '%s\n' 'FAIL: THERON_CAPTURE_HOST_KEY must name a supported PCE key' >&2
        exit 1
    fi
    if [[ "$input_route" != pid && "$input_route" != global_hid ]]; then
        printf '%s\n' 'FAIL: THERON_CAPTURE_INPUT_ROUTE must be pid or global_hid' >&2
        exit 1
    fi
    if [[ "$host_input_backend" == xdotool_x11 && "$input_route" != pid ]]; then
        printf '%s\n' 'FAIL: Linux X11 host input requires THERON_CAPTURE_INPUT_ROUTE=pid' >&2
        exit 1
    fi
    if [[ -z "$host_key_sequence" ]]; then
        host_key_code=$(capture_host_key_for_label "$host_key")
    fi
    if [[ "$capture_sdl_video_driver" == dummy ]]; then
        printf '%s\n' 'FAIL: THERON_CAPTURE_HOST_KEY requires a non-dummy SDL video driver' >&2
        exit 1
    fi
    if [[ "$host_input_backend" == quartz ]] && ! command -v osascript >/dev/null 2>&1; then
        printf '%s\n' 'FAIL: THERON_CAPTURE_HOST_KEY=return requires macOS osascript accessibility input' >&2
        exit 1
    fi
    if [[ "$host_input_backend" == quartz ]]; then
        if [[ ! -f "$quartz_keypair_script" || ! -f "$quartz_grab_script" ]] ||
           ! command -v swift >/dev/null 2>&1; then
            printf '%s\n' 'FAIL: host input requires Swift and the checked-in Quartz keypair helper' >&2
            exit 1
        fi
    fi
    if [[ ! "$host_key_delay" =~ ^[0-9]+$ ]]; then
        printf '%s\n' 'FAIL: THERON_CAPTURE_HOST_KEY_DELAY must be a non-negative integer' >&2
        exit 1
    fi
    if [[ -n "$host_key_delays" && ! "$host_key_delays" =~ ^[0-9]+(,[0-9]+)*$ ]]; then
        printf '%s\n' 'FAIL: THERON_CAPTURE_HOST_KEY_DELAYS must be comma-separated non-negative seconds' >&2
        exit 1
    fi
    if [[ ! "$host_key_hold" =~ ^[1-9][0-9]*$ ]]; then
        printf '%s\n' 'FAIL: THERON_CAPTURE_HOST_KEY_HOLD must be a positive integer' >&2
        exit 1
    fi
    if [[ ! "$host_key_repeats" =~ ^[1-9][0-9]*$ ]]; then
        printf '%s\n' 'FAIL: THERON_CAPTURE_HOST_KEY_REPEATS must be a positive integer' >&2
        exit 1
    fi
    if [[ ! "$capture_input_grab_delay" =~ ^[1-9][0-9]*$ ]]; then
        printf '%s\n' 'FAIL: THERON_CAPTURE_INPUT_GRAB_DELAY must be a positive integer' >&2
        exit 1
    fi
    if [[ "$input_route" == global_hid ]]; then
        if [[ ! "$host_focus_x" =~ ^[1-9][0-9]*$ ||
              ! "$host_focus_y" =~ ^[1-9][0-9]*$ ]] ||
           ! command -v cliclick >/dev/null 2>&1; then
            printf '%s\n' 'FAIL: host input requires cliclick and positive THERON_CAPTURE_FOCUS_X/Y coordinates' >&2
            exit 1
        fi
    fi
fi
if [[ -n "$replay_input_script" ]]; then
    if [[ "$host_input_requested" == 1 ]]; then
        printf '%s\n' 'FAIL: THERON_CAPTURE_REPLAY_INPUT_SCRIPT cannot be combined with host-key input' >&2
        exit 1
    fi
    if [[ ! "$replay_input_script" =~ ^(run|ii|i|select|up|down|left|right)@[1-9][0-9]*(:[1-9][0-9]*)?(,(run|ii|i|select|up|down|left|right)@[1-9][0-9]*(:[1-9][0-9]*)?)*$ ]]; then
        printf '%s\n' 'FAIL: THERON_CAPTURE_REPLAY_INPUT_SCRIPT must be comma-separated PCE key@frame or key@frame:hold entries' >&2
        exit 1
    fi
fi

capture_timeout_seconds=$seconds
if [[ "$host_input_requested" == 1 ]]; then
    capture_timeout_seconds=$((seconds + capture_startup_grace))
fi
# Mednafen acknowledges SIGINT as an in-emulator event and may keep its main
# loop alive. Keep the requested soft shutdown signal for trace flushing, but
# bound that grace period so a failed capture cannot retain the isolated home
# lock or leave an orphaned emulator process behind.
capture_force_kill_seconds=5
if command -v gtimeout >/dev/null 2>&1; then
    timeout_command=(gtimeout -k "$capture_force_kill_seconds" -s "$capture_shutdown_signal" "$capture_timeout_seconds")
elif command -v timeout >/dev/null 2>&1; then
    timeout_command=(timeout -k "$capture_force_kill_seconds" -s "$capture_shutdown_signal" "$capture_timeout_seconds")
else
    printf '%s\n' 'FAIL: timeout or gtimeout is required for bounded live capture' >&2
    exit 1
fi

trace_count() {
    local pattern=$1
    local file=$2
    local count

    count=$(grep -Ec "$pattern" "$file" 2>/dev/null || true)
    printf '%s' "${count:-0}"
}

trace_files_are_line_delimited() {
    local trace_file
    local existing_trace_files=()

    # A literal backslash-n comes from a misescaped instrumented C string.
    # It merges independent observations and must never be admitted as evidence.
    for trace_file in "$@"; do
        [[ -e "$trace_file" ]] && existing_trace_files+=("$trace_file")
    done
    if (( ${#existing_trace_files[@]} == 0 )); then
        return 0
    fi
    LC_ALL=C perl -ne 'exit 1 if index($_, chr(92) . "n") >= 0' "${existing_trace_files[@]}"
}

require_snapshot_size() {
    local file=$1
    local expected=$2
    local label=$3
    local actual

    if [[ ! -f "$file" ]]; then
        printf 'FAIL: Mednafen did not emit the %s snapshot\n' "$label" >&2
        return 1
    fi
    actual=$(wc -c <"$file" | tr -d '[:space:]')
    if [[ "$actual" != "$expected" ]]; then
        printf 'FAIL: %s snapshot has %s bytes; expected %s\n' "$label" "$actual" "$expected" >&2
        return 1
    fi
}

trace_event_types() {
    local file=$1

    awk '
        /^host_sdl_event type=/ {
            split($0, fields, "=")
            if (!(fields[2] in seen)) {
                seen[fields[2]] = 1
                values[++count] = fields[2]
            }
        }
        END {
            if (count == 0) {
                print "none"
                exit
            }
            for (i = 1; i <= count; ++i) {
                if (i > 1)
                    printf ","
                printf "%s", values[i]
            }
            print ""
        }
    ' "$file"
}

scripted_input_expected_mask() {
    case "$1" in
        i) printf '%04x' 1 ;;
        ii) printf '%04x' 2 ;;
        select) printf '%04x' 4 ;;
        run) printf '%04x' 8 ;;
        up) printf '%04x' 16 ;;
        right) printf '%04x' 32 ;;
        down) printf '%04x' 64 ;;
        left) printf '%04x' 128 ;;
        *) return 1 ;;
    esac
}

verify_scripted_input_masks() {
    local entry expected_key expected_mask actual_key actual_mask
    local event_index=0
    local expected_entries=()

    [[ -n "$replay_input_script" ]] || return 0
    IFS=',' read -r -a expected_entries <<< "$replay_input_script"
    while IFS= read -r event_line; do
        [[ -n "$event_line" ]] || continue
        if (( event_index >= ${#expected_entries[@]} )); then
            printf '%s\n' 'BLOCKED: Mednafen emitted more scripted PCE input events than requested' >&2
            return 1
        fi
        entry=${expected_entries[$event_index]}
        expected_key=${entry%@*}
        expected_mask=$(scripted_input_expected_mask "$expected_key") || {
            printf 'BLOCKED: unsupported scripted PCE input key in capture plan: %s\n' "$expected_key" >&2
            return 1
        }
        actual_key=$(printf '%s\n' "$event_line" |
            sed -n 's/.* key=\([^ ]*\) mask=\([^ ]*\) hold=.*/\1/p')
        actual_mask=$(printf '%s\n' "$event_line" |
            sed -n 's/.* key=\([^ ]*\) mask=\([^ ]*\) hold=.*/\2/p')
        if [[ "$actual_key" != "$expected_key" ||
              "$actual_mask" != "$expected_mask" ]]; then
            printf 'BLOCKED: scripted PCE input mask mismatch for %s: got key=%s mask=%s expected key=%s mask=%s\n' \
                "$expected_key" "$actual_key" "$actual_mask" "$expected_key" "$expected_mask" >&2
            return 1
        fi
        event_index=$((event_index + 1))
    done < <(awk '/^scripted_pce_input_event / { print }' "$input_trace")

    if (( event_index != ${#expected_entries[@]} )); then
        printf 'BLOCKED: Mednafen emitted %s scripted PCE input events; expected %s\n' \
            "$event_index" "${#expected_entries[@]}" >&2
        return 1
    fi
}

trace_input_order_receipt() {
    local file=$1

    awk '
        /^pce_input_(read|write) / {
            input_total++
            if (first_host_line == 0) input_before_first_host++
            else input_after_first_host++
        }
        /^host_key_event / && first_host_line == 0 {
            first_host_line = NR
            input_before_first_host = input_total
        }
        END {
            if (first_host_line == 0) {
                printf "first_host_key_input_trace_line=0\n"
                printf "pce_input_transactions_before_first_host=%d\n", input_total
                printf "pce_input_transactions_after_first_host=0\n"
                printf "host_input_order=no_host_key_observed\n"
            } else {
                printf "first_host_key_input_trace_line=%d\n", first_host_line
                printf "pce_input_transactions_before_first_host=%d\n", input_before_first_host
                printf "pce_input_transactions_after_first_host=%d\n", input_after_first_host
                if (input_after_first_host > 0)
                    printf "host_input_order=followed_by_pce_input_poll\n"
                else
                    printf "host_input_order=after_last_observed_pce_input_poll\n"
            }
        }
    ' "$file"
}

wait_for_host_key_events() {
    local file=$1
    local expected_count=$2
    local attempts=$3
    local attempt
    local observed_count

    [[ -n "$attempts" ]] || attempts=40
    for ((attempt = 0; attempt < attempts; ++attempt)); do
        observed_count=$(trace_count '^host_key_event ' "$file")
        if (( observed_count >= expected_count )); then
            return 0
        fi
        sleep 0.25
    done
    return 1
}

wait_for_host_key_scancode_presses() {
    local file=$1
    local scancode=$2
    local expected_count=$3
    local attempts=${4:-40}
    local attempt observed_count
    local event="host_key_event type=down scancode=$scancode repeat=0"
    local release="host_key_event type=up scancode=$scancode repeat=0"

    for ((attempt = 0; attempt < attempts; ++attempt)); do
        observed_count=$(awk -v down="$event" -v up="$release" '
            $0 == down && !held { held = 1; next }
            $0 == up && held { presses++; held = 0 }
            END { print presses + 0 }
        ' "$file" 2>/dev/null || true)
        observed_count=${observed_count:-0}
        if (( observed_count >= expected_count )); then
            return 0
        fi
        sleep 0.25
    done
    return 1
}

wait_for_trace_producer() {
    local file=$1
    local attempts=$2
    local marker=${3:-source=mednafen-pce-instrumented}
    local attempt

    for ((attempt = 0; attempt < attempts; ++attempt)); do
        if [[ -s "$file" ]] && awk -v marker="$marker" \
            'index($0, marker) == 1 && (length($0) == length(marker) || substr($0, length(marker) + 1, 1) == " ") { found = 1 } END { exit !found }' \
            "$file"; then
            return 0
        fi
        sleep 0.25
    done
    return 1
}

require_instrumented_mednafen_binary() {
    local binary=$1
    local marker

    # The stock Mednafen binary accepts the environment variables below but
    # silently ignores them. Refuse it before starting a timed original-media
    # run: an empty trace is not capture evidence. The runtime needs both the
    # general CPU/CD producer, main-RAM control-flow producer, and the
    # game-owned main-RAM consumer-read producer.
    for marker in FIRESTAFF_THERON_IRQ2_TRACE FIRESTAFF_THERON_MAIN_RAM_LOADER_TRACE FIRESTAFF_THERON_MAIN_RAM_CONSUMER_TRACE FIRESTAFF_THERON_SELECTED_RECORD_TRACE FIRESTAFF_THERON_RAM_PROVENANCE_TRACE FIRESTAFF_THERON_RECORD_WATCH_TRACE FIRESTAFF_THERON_RNG_CONSUMER_TRACE FIRESTAFF_THERON_VDC_IO_TRACE; do
        if ! grep -aFq "$marker" "$binary" 2>/dev/null; then
            printf '%s\n' 'FAIL: MEDNAFEN_BIN lacks the required Firestaff Theron instrumentation; build it with scripts/build_mednafen_theron_irq2_trace.sh' >&2
            return 1
        fi
    done
    if (( pce_fast_d334_follow_limit > 0 )) &&
       ! grep -aFq 'FIRESTAFF_THERON_PCE_FAST_D334_FOLLOW_TRACE_V5' "$binary" 2>/dev/null; then
        printf '%s\n' 'FAIL: MEDNAFEN_BIN lacks the D334 consumer-follow hook; rebuild it with scripts/build_mednafen_theron_irq2_trace.sh' >&2
        return 1
    fi
    if [[ "$pce_fast_d365_follow_enabled" == 1 ]] &&
       ! grep -aFq 'FIRESTAFF_THERON_PCE_FAST_D365_FOLLOW_TRACE_V1' "$binary" 2>/dev/null; then
        printf '%s\n' 'FAIL: MEDNAFEN_BIN lacks the D365 comparison-follow hook; rebuild it with scripts/build_mednafen_theron_irq2_trace.sh' >&2
        return 1
    fi
    if [[ "$pce_fast_skill_rank_trace" == 1 ]] &&
       ! grep -aFq 'FIRESTAFF_THERON_SKILL_RANK_TRACE' "$binary" 2>/dev/null; then
        printf '%s\n' 'FAIL: MEDNAFEN_BIN lacks the skill-rank trace hook; rebuild it with scripts/build_mednafen_theron_irq2_trace.sh' >&2
        return 1
    fi
    if [[ "$spawn_consumer_pc_filter" == drator-row ]] &&
       ! grep -aFq 'FIRESTAFF_THERON_SPAWN_CONSUMER_PC_FILTER' "$binary" 2>/dev/null; then
        printf '%s\n' 'FAIL: MEDNAFEN_BIN lacks the Drator row consumer PC filter; rebuild it with scripts/build_mednafen_theron_irq2_trace.sh' >&2
        return 1
    fi
    if [[ "$capture_mednafen_module" == pce_fast && "$state_trace_only" != 1 ]] &&
       ! grep -aFq 'FIRESTAFF_THERON_SYSTEM_CARD_CODE_FOLLOW_TRACE' "$binary" 2>/dev/null; then
        printf '%s\n' 'FAIL: MEDNAFEN_BIN lacks the PCE Fast System Card code-follow hook; rebuild it with scripts/build_mednafen_theron_irq2_trace.sh' >&2
        return 1
    fi
    if [[ "$capture_mednafen_module" == pce_fast && "$state_trace_only" != 1 ]] &&
       ! grep -aFq 'FIRESTAFF_THERON_SYSTEM_CARD_BOOTSTRAP_FOLLOW_TRACE' "$binary" 2>/dev/null; then
        printf '%s\n' 'FAIL: MEDNAFEN_BIN lacks the PCE Fast System Card bootstrap-follow hook; rebuild it with scripts/build_mednafen_theron_irq2_trace.sh' >&2
        return 1
    fi
    if [[ "$capture_mednafen_module" == pce_fast && "$state_trace_only" != 1 ]] &&
       ! grep -aFq 'FIRESTAFF_THERON_SYSTEM_CARD_STATUS_TRACE' "$binary" 2>/dev/null; then
        printf '%s\n' 'FAIL: MEDNAFEN_BIN lacks the PCE Fast System Card status-read hook; rebuild it with scripts/build_mednafen_theron_irq2_trace.sh' >&2
        return 1
    fi
    if [[ "$capture_mednafen_module" == pce_fast && "$state_trace_only" != 1 ]] &&
       ! grep -aFq 'FIRESTAFF_THERON_SYSTEM_CARD_CALLBACK_STATE_TRACE' "$binary" 2>/dev/null; then
        printf '%s\n' 'FAIL: MEDNAFEN_BIN lacks the PCE Fast System Card callback-state hook; rebuild it with scripts/build_mednafen_theron_irq2_trace.sh' >&2
        return 1
    fi
    if [[ "$capture_mednafen_module" == pce_fast && "$state_trace_only" != 1 ]] &&
       ! grep -aFq 'FIRESTAFF_THERON_SYSTEM_CARD_IO_RAM_TRACE' "$binary" 2>/dev/null; then
        printf '%s\n' 'FAIL: MEDNAFEN_BIN lacks the PCE Fast System Card I/O/RAM hook; rebuild it with scripts/build_mednafen_theron_irq2_trace.sh' >&2
        return 1
    fi
    if [[ "$system_card_io_ram_pc_filter" != none ]] &&
       ! grep -aFq 'FIRESTAFF_THERON_SYSTEM_CARD_IO_RAM_PC_FILTER' "$binary" 2>/dev/null; then
        printf '%s\n' 'FAIL: MEDNAFEN_BIN lacks the source-scoped System Card I/O/RAM filter; rebuild it with scripts/build_mednafen_theron_irq2_trace.sh' >&2
        return 1
    fi
    if [[ -n "$huc6280_23ad_trace" ]] &&
       ! grep -aFq 'FIRESTAFF_THERON_HUC6280_23AD_TRACE' "$binary" 2>/dev/null; then
        printf '%s\n' 'FAIL: MEDNAFEN_BIN lacks the HuC6280 $23AD hook; enable FIRESTAFF_THERON_HUC6280_23AD_TRACE_SUPPORT when building it' >&2
        return 1
    fi
    if [[ "$pce_fast_code_ram_write_trace_enabled" == 1 ]] &&
       { ! grep -aFq 'FIRESTAFF_THERON_PCE_FAST_CODE_RAM_WRITE_TRACE' "$binary" 2>/dev/null ||
         ! grep -aFq 'FIRESTAFF_THERON_PCE_FAST_CODE_RAM_WRITE_RANGE' "$binary" 2>/dev/null; }; then
        printf '%s\n' 'FAIL: MEDNAFEN_BIN lacks the PCE Fast code-bank RAM-write hook; rebuild it with scripts/build_mednafen_theron_irq2_trace.sh' >&2
        return 1
    fi
    if [[ -n "$pce_fast_main_ram_target_write_range" ]] &&
       ! grep -aFq 'FIRESTAFF_THERON_MAIN_RAM_TARGET_WRITE_TRACE_ERROR' "$binary" 2>/dev/null; then
        printf '%s\n' 'FAIL: MEDNAFEN_BIN lacks the PCE Fast main-RAM target-write hook; rebuild it with scripts/build_mednafen_theron_irq2_trace.sh' >&2
        return 1
    fi
    if [[ "$pce_fast_main_ram_target_write_writer_pc_filter" != all ]] &&
       ! grep -aFq 'FIRESTAFF_THERON_MAIN_RAM_TARGET_WRITE_WRITER_PC_FILTER' "$binary" 2>/dev/null; then
        printf '%s\n' 'FAIL: MEDNAFEN_BIN lacks the PCE Fast target-write PC filter; rebuild it with scripts/build_mednafen_theron_irq2_trace.sh' >&2
        return 1
    fi
    if [[ "$pce_fast_tia_trace_enabled" == 1 ]] &&
       ! grep -aFq 'tia_start event_sequence=' "$binary" 2>/dev/null; then
        printf '%s\n' 'FAIL: MEDNAFEN_BIN lacks the PCE Fast TIA byte-trace hook; enable FIRESTAFF_THERON_PCE_FAST_TIA_TRACE_SUPPORT when building it' >&2
        return 1
    fi
    if [[ "$capture_pointer_c1df_trace" == 1 ]] &&
       ! grep -aFq 'pointer_c1df_begin' "$binary" 2>/dev/null; then
        printf '%s\n' 'FAIL: MEDNAFEN_BIN lacks the C1DF pointer hook; enable FIRESTAFF_THERON_PCE_FAST_POINTER_TRACE_SUPPORT when building it' >&2
        return 1
    fi
    if [[ "$capture_pointer_trace_d220_only" == 1 ]] &&
       ! grep -aFq 'FIRESTAFF_THERON_POINTER_TRACE_D220_ONLY' "$binary" 2>/dev/null; then
        printf '%s\n' 'FAIL: MEDNAFEN_BIN lacks the D220-only pointer filter; rebuild it with scripts/build_mednafen_theron_irq2_trace.sh' >&2
        return 1
    fi
    return 0
}

resolve_mednafen_ui_pid() {
    local parent_pid=$1
    local child_pid
    local child_command
    local nested_pid

    for child_pid in $(pgrep -P "$parent_pid" 2>/dev/null || true); do
        child_command=$(ps -p "$child_pid" -o command= 2>/dev/null || true)
        if [[ "$child_command" == *"$mednafen_bin"* ]]; then
            printf '%s\n' "$child_pid"
            return 0
        fi
        nested_pid=$(resolve_mednafen_ui_pid "$child_pid" || true)
        if [[ "$nested_pid" =~ ^[1-9][0-9]*$ ]]; then
            printf '%s\n' "$nested_pid"
            return 0
        fi
    done
    return 1
}

resolve_mednafen_ui_pid_with_retry() {
    local parent_pid=$1
    local attempts=${2:-40}
    local attempt
    local resolved_pid

    for ((attempt = 0; attempt < attempts; ++attempt)); do
        resolved_pid=$(resolve_mednafen_ui_pid "$parent_pid" || true)
        if [[ "$resolved_pid" =~ ^[1-9][0-9]*$ ]]; then
            printf '%s\n' "$resolved_pid"
            return 0
        fi
        sleep 0.25
    done
    return 1
}

resolve_mednafen_window_id_with_retry() {
    local target_pid=$1
    local attempts=${2:-40}
    local attempt
    local candidate_window
    local search_output
    local owner_pid

    for ((attempt = 0; attempt < attempts; ++attempt)); do
        search_output=$(xdotool search --onlyvisible --pid "$target_pid" 2>/dev/null || true)
        candidate_window=${search_output%%$'\n'*}
        if [[ "$candidate_window" =~ ^[1-9][0-9]*$ ]]; then
            owner_pid=$(xdotool getwindowpid "$candidate_window" 2>/dev/null || true)
            if [[ "$owner_pid" == "$target_pid" ]]; then
                printf '%s\n' "$candidate_window"
                return 0
            fi
        fi
        sleep 0.25
    done
    return 1
}

activate_mednafen_ui_pid_with_retry() {
    local target_pid=$1
    local attempts=${2:-20}
    local attempt

    for ((attempt = 0; attempt < attempts; ++attempt)); do
        if osascript <<APPLESCRIPT
tell application "System Events"
    set targetProcess to first application process whose unix id is $target_pid
    set frontmost of targetProcess to true
end tell
APPLESCRIPT
        then
            return 0
        fi
        sleep 0.25
    done
    return 1
}

trace_dir=$(dirname -- "$trace")
capture_id=$(python3 -c 'import uuid; print(uuid.uuid4().hex)') || {
    printf '%s\n' 'FAIL: could not generate a unique capture identifier' >&2
    exit 1
}
if [[ ! "$capture_id" =~ ^[[:xdigit:]]{32}$ ]]; then
    printf '%s\n' 'FAIL: generated capture identifier has an unexpected format' >&2
    exit 1
fi
capture_scratch_root=${THERON_CAPTURE_SCRATCH_ROOT:-"$script_dir/../.codex-scratch"}
memory_trace="${trace}.memory"
cd_trace="${trace}.cd"
adpcm_playback_trace="${trace}.adpcm-playback"
cdda_command_trace="${trace}.cdda-command"
input_trace="${trace}.input"
mouse_trace="${trace}.mouse"
main_ram_loader_trace="${trace}.main-ram-loader"
indirect_target_trace="${trace}.3879-indirect-target"
d349_follow_trace="${trace}.d349-follow"
d334_follow_trace="${trace}.d334-follow"
d365_follow_trace=
if [[ "$pce_fast_d365_follow_enabled" == 1 ]]; then
    d365_follow_trace="${trace}.d365-follow"
fi
c852_runtime_window_trace="${trace}.c852-runtime-window"
skill_rank_trace="${trace}.skill-rank"
skill_rank_trace_env=
if [[ "$pce_fast_skill_rank_trace" == 1 ]]; then
    skill_rank_trace_env=$skill_rank_trace
fi
pce_fast_skill_rank_trace_file=
if [[ "$pce_fast_skill_rank_trace" == 1 ]]; then
    pce_fast_skill_rank_trace_file=$skill_rank_trace
fi
cd_ram_target_write_trace="${trace}.cd-ram-target-write"
cd_ram_writer_pc_trace="${trace}.cd-ram-writer-pc"
cd_data_port_read_trace="${trace}.cd-data-port-read"
system_card_dispatch_trace="${trace}.system-card-dispatch"
system_card_code_follow_trace="${trace}.system-card-code-follow"
system_card_bootstrap_follow_trace="${trace}.system-card-bootstrap-follow"
system_card_status_trace="${trace}.system-card-status"
system_card_callback_state_trace="${trace}.system-card-callback-state"
system_card_decision_trace="${trace}.system-card-decision"
system_card_io_ram_trace="${trace}.system-card-io-ram"
system_card_return_follow_trace=
if [[ "$pce_fast_syscard_return_follow_trace" == 1 ]]; then
    system_card_return_follow_trace="${trace}.system-card-return-follow"
fi
system_card_branch_successor_trace=
if [[ "$pce_fast_syscard_branch_successor_trace" == 1 ]]; then
    system_card_branch_successor_trace="${trace}.system-card-branch-successor"
fi
system_card_exchange_operand_trace=
if [[ "$pce_fast_syscard_exchange_operand_trace" == 1 ]]; then
    system_card_exchange_operand_trace="${trace}.system-card-exchange-operands"
fi
profile_sram_manifest="${trace}.profile-sram"
main_ram_consumer_trace="${trace}.main-ram-consumer"
pce_fast_code_ram_write_trace=
if [[ "$pce_fast_code_ram_write_trace_enabled" == 1 ]]; then
    pce_fast_code_ram_write_trace="${trace}.pce-fast-code-ram-write"
fi
pce_fast_main_ram_target_write_trace=
if [[ -n "$pce_fast_main_ram_target_write_range" ]]; then
    pce_fast_main_ram_target_write_trace="${trace}.pce-fast-main-ram-target-write"
fi
pce_fast_tia_trace=
if [[ "$pce_fast_tia_trace_enabled" == 1 ]]; then
    pce_fast_tia_trace="${trace}.tia"
fi
pce_fast_indirect_jump_trace=
if [[ "$pce_fast_indirect_jump_trace_enabled" == 1 ]]; then
    pce_fast_indirect_jump_trace="${trace}.indirect-jump"
fi
pce_fast_indirect_jump_follow_trace=
if [[ "$pce_fast_indirect_jump_follow_trace_enabled" == 1 ]]; then
    pce_fast_indirect_jump_follow_trace="${trace}.indirect-jump-follow"
fi
selected_record_trace="${trace}.selected-record"
main_ram_target_trace="${trace}.main-ram-target"
ram_provenance_trace="${trace}.ram-provenance"
record_watch_trace="${trace}.record-watch"
movement_data_read_trace="${trace}.movement-data-read"
pce_fast_movement_context_trace="${trace}.pce-fast-movement-context"
spawn_consumer_trace="${trace}.spawn-consumer"
spawn_register_trace="${trace}.spawn-registers"
rng_consumer_trace="${trace}.rng-consumer"
rng_code_trace="${trace}.rng-code"
rng_state_trace="${trace}.rng-state"
rng_generator_context_trace="${trace}.rng-generator-context"
vram_snapshot="${trace}.vram"
vce_snapshot="${trace}.vce"
vdc_state_snapshot="${trace}.vdc-state"
vdc_sat_snapshot="${trace}.sat"
vdc_io_trace="${trace}.vdc-io"
main_ram_snapshot="${trace}.ram"
bram_snapshot="${trace}.bram"
pce_fast_main_ram_snapshot="${trace}.pce-fast.ram"
pce_fast_a1b7_bmt_write_trace="${trace}.a1b7-bmt-write"
pce_fast_a1a9_init_trace="${trace}.a1a9-init"
pce_fast_c852_fetch_trace=
pce_fast_c852_fetch_source_report=
if [[ "$pce_fast_c852_fetch_enabled" == 1 ]]; then
    pce_fast_c852_fetch_trace="${trace}.c852-fetch"
fi
if [[ "$pce_fast_code_fetch_source_verify" == 1 ]]; then
    pce_fast_c852_fetch_source_report="${trace}.c852-fetch-source-report"
fi
pce_fast_vram_snapshot="${trace}.pce-fast.vram"
pce_fast_vce_snapshot="${trace}.pce-fast.vce"
pce_fast_vdc_sat_snapshot="${trace}.pce-fast.sat"
pce_fast_vdc_state_snapshot="${trace}.pce-fast.vdc-state"
pce_fast_frame_snapshot_prefix=
if [[ -n "$pce_fast_frame_snapshot_frame" ]]; then
    pce_fast_frame_snapshot_prefix="${trace}.pce-fast.frame-${pce_fast_frame_snapshot_frame}"
fi
pce_fast_vram_commit_trace="${trace}.pce-fast.vram-commit"
pce_fast_vce_write_trace="${trace}.pce-fast.vce-write"
pce_fast_source_graphics_event_order="${trace}.pce-fast.source-graphics-events.jsonl"
if [[ "$capture_mednafen_module" == pce_fast &&
      "$capture_pce_fast_vram_commit_trace" == 1 &&
      ( -e "$pce_fast_source_graphics_event_order" || -L "$pce_fast_source_graphics_event_order" ) ]]; then
    printf 'FAIL: refusing to overwrite existing source-to-VRAM event order: %s\n' \
        "$pce_fast_source_graphics_event_order" >&2
    exit 1
fi
pce_fast_vram_commit_trace_env=
pce_fast_vce_write_trace_env=
if [[ "$capture_pce_fast_vram_commit_trace" == 1 ]]; then
    pce_fast_vram_commit_trace_env=$pce_fast_vram_commit_trace
    pce_fast_vce_write_trace_env=$pce_fast_vce_write_trace
    if [[ -e "$pce_fast_vram_commit_trace" || -L "$pce_fast_vram_commit_trace" ]]; then
        printf 'FAIL: refusing to overwrite existing PCE Fast VRAM commit trace: %s\n' \
            "$pce_fast_vram_commit_trace" >&2
        exit 1
    fi
    if [[ -e "$pce_fast_vce_write_trace" || -L "$pce_fast_vce_write_trace" ]]; then
        printf 'FAIL: refusing to overwrite existing PCE Fast VCE write trace: %s\n' \
            "$pce_fast_vce_write_trace" >&2
        exit 1
    fi
fi
pce_fast_party_ram_trace="${trace}.pce-fast-party-ram"
pce_fast_pointer_ram_write_trace="${trace}.pce-fast-pointer-ram-write"
save_manager_code_dump="${trace}.save-manager-code"
command_ram_trace="${trace}.command-ram"
command_consumer_trace="${trace}.command-consumer"
command_code_snapshot="${trace}.command-code"
command_ram_before_snapshot="${trace}.command-before.ram"
command_ram_after_snapshot="${trace}.command-after.ram"
transition_receipt="${trace}.transition"
scripted_input_consumption_receipt="${trace}.scripted-input-consumption"
stage2_system_card_receipt="${trace}.stage2-system-card"
stdout_file="$trace_dir/$(basename -- "$trace").stdout"
stderr_file="$trace_dir/$(basename -- "$trace").stderr"
capture_output_budget_marker="${trace}.output-budget-exceeded"
if [[ -e "$capture_output_budget_marker" || -L "$capture_output_budget_marker" ]]; then
    printf 'FAIL: refusing to overwrite existing output-budget receipt: %s\n' \
        "$capture_output_budget_marker" >&2
    exit 1
fi

require_instrumented_mednafen_binary "$mednafen_bin" || exit 1
if [[ -n "$pce_fast_frame_snapshot_frame" ]] &&
   ! grep -aFq 'FIRESTAFF_THERON_PCE_FAST_FRAME_SNAPSHOT_FRAME' "$mednafen_bin" 2>/dev/null; then
    printf '%s\n' 'FAIL: MEDNAFEN_BIN lacks the exact-frame PCE Fast VDC snapshot hook' >&2
    exit 1
fi
if [[ -n "$replay_input_script" ]] &&
   ! grep -aFq 'FIRESTAFF_THERON_REPLAY_INPUT_SCRIPT' "$mednafen_bin" 2>/dev/null; then
    printf '%s\n' 'FAIL: MEDNAFEN_BIN lacks the required Firestaff Theron scripted-PCE-input producer' >&2
    exit 1
fi

mkdir -p "$trace_dir" "$capture_scratch_root"
if [[ -n "$huc6280_23ad_trace" ]]; then
    if [[ -e "$huc6280_23ad_trace" || -L "$huc6280_23ad_trace" ]]; then
        printf 'FAIL: refusing to overwrite existing HuC6280 trace: %s\n' \
            "$huc6280_23ad_trace" >&2
        exit 1
    fi
    mkdir -p "$(dirname -- "$huc6280_23ad_trace")"
fi
for pce_fast_snapshot in "$pce_fast_vram_snapshot" "$pce_fast_vce_snapshot" \
    "$pce_fast_vdc_sat_snapshot" "$pce_fast_vdc_state_snapshot"; do
    if [[ -e "$pce_fast_snapshot" || -L "$pce_fast_snapshot" ]]; then
        printf 'FAIL: refusing to overwrite existing PCE Fast snapshot: %s\n' \
            "$pce_fast_snapshot" >&2
        exit 1
    fi
done
if [[ -n "$pce_fast_frame_snapshot_prefix" ]]; then
    for pce_fast_frame_snapshot in \
        "$pce_fast_frame_snapshot_prefix.vram" \
        "$pce_fast_frame_snapshot_prefix.vce" \
        "$pce_fast_frame_snapshot_prefix.sat" \
        "$pce_fast_frame_snapshot_prefix.surface" \
        "$pce_fast_frame_snapshot_prefix.vdc-state" \
        "$pce_fast_frame_snapshot_prefix.receipt"; do
        if [[ -e "$pce_fast_frame_snapshot" || -L "$pce_fast_frame_snapshot" ]]; then
            printf 'FAIL: refusing to overwrite exact-frame snapshot: %s\n' \
                "$pce_fast_frame_snapshot" >&2
            exit 1
        fi
    done
fi
rm -f "$trace" "$memory_trace" "$cd_trace" "$adpcm_playback_trace" "$cdda_command_trace" \
    "$input_trace" "$mouse_trace" "$main_ram_loader_trace" "$indirect_target_trace" "$d365_follow_trace" "$c852_runtime_window_trace" \
    "$cd_ram_target_write_trace" "$cd_ram_writer_pc_trace" "$cd_data_port_read_trace" "$system_card_dispatch_trace" "$system_card_code_follow_trace" "$system_card_bootstrap_follow_trace" "$system_card_status_trace" "$system_card_callback_state_trace" "$system_card_decision_trace" "$system_card_io_ram_trace" ${system_card_return_follow_trace:+"$system_card_return_follow_trace"} ${system_card_branch_successor_trace:+"$system_card_branch_successor_trace"} \
    "$profile_sram_manifest" "$main_ram_consumer_trace" "$selected_record_trace" \
    "$main_ram_target_trace" "$ram_provenance_trace" "$record_watch_trace" \
    "$movement_data_read_trace" \
    "$pce_fast_movement_context_trace" \
    "$spawn_consumer_trace" "$spawn_register_trace" "$rng_consumer_trace" \
    "$rng_code_trace" "$rng_state_trace" "$rng_generator_context_trace" \
    "$vram_snapshot" "$vce_snapshot" "$vdc_state_snapshot" "$vdc_sat_snapshot" \
    "$vdc_io_trace" "$main_ram_snapshot" "$bram_snapshot" \
    "$pce_fast_main_ram_snapshot" "$pce_fast_party_ram_trace" \
    "$pce_fast_pointer_ram_write_trace" \
    "$pce_fast_a1a9_init_trace" \
    ${pce_fast_c852_fetch_trace:+"$pce_fast_c852_fetch_trace"} \
    ${pce_fast_c852_fetch_source_report:+"$pce_fast_c852_fetch_source_report"} \
    "$command_ram_trace" "$command_code_snapshot" "$command_ram_before_snapshot" \
    "$command_ram_after_snapshot" "$transition_receipt" \
    "$scripted_input_consumption_receipt" "$stage2_system_card_receipt"
if [[ -n "$pce_fast_tia_trace" ]]; then
    rm -f -- "$pce_fast_tia_trace"
fi
if [[ -n "$pce_fast_code_ram_write_trace" ]]; then
    rm -f -- "$pce_fast_code_ram_write_trace"
fi
if [[ -n "$pce_fast_main_ram_target_write_trace" ]]; then
    rm -f -- "$pce_fast_main_ram_target_write_trace"
fi
if [[ -n "$pce_fast_indirect_jump_trace" ]]; then
    rm -f -- "$pce_fast_indirect_jump_trace"
fi
if [[ -n "$pce_fast_indirect_jump_follow_trace" ]]; then
    rm -f -- "$pce_fast_indirect_jump_follow_trace"
fi
home_dir=$(mktemp -d "$capture_scratch_root/firestaff-theron-mednafen.XXXXXX")
cleanup_home=1
if [[ "$capture_clonecd_track02" == 1 ]]; then
    track02_hash_path="$home_dir/theron-track02-clonecd.raw"
    if ! dd if="$track02_path" of="$track02_hash_path" bs=2352 skip="$clonecd_start" count="$clonecd_count" 2>/dev/null; then
        printf '%s\n' 'FAIL: could not isolate US CloneCD Track 02 range' >&2
        exit 1
    fi
    track02_md5=$(md5_file "$track02_hash_path") || {
        printf '%s\n' 'FAIL: could not hash isolated US CloneCD Track 02 range' >&2
        exit 1
    }
    if [[ "$track02_md5" != 168bd6a63784e91885df8c47be62ab5a ]]; then
        printf '%s\n' 'FAIL: US CloneCD Track 02 range does not match its authenticated identity' >&2
        exit 1
    fi
fi
if [[ "$track02_mode" == 'MODE1/2352' ]]; then
    case "$track02_md5" in
        b7afb338ad31be1025b53f9aff12d73a|f23601102138f87c33025877767ebf76|168bd6a63784e91885df8c47be62ab5a) ;;
        *)
            printf '%s\n' 'FAIL: CUE TRACK 02 is not an authenticated Theron JP/US raw BIN' >&2
            exit 1
            ;;
    esac
else
    # The retail CUE sheets also carry a MODE1/2048 data track. These are the
    # complete canonical ISO identities admitted by the runtime intake; they
    # are not interchangeable with the raw BIN identities above.
    case "$track02_md5" in
        397039af02d50d15c70b74088eb8a1cb|62a39bbf43415c9739c41c2481080a49|ceb02343868f80cec899e9b239aff2da) ;;
        *)
            printf '%s\n' 'FAIL: CUE TRACK 02 is not an authenticated Theron JP/US ISO' >&2
            exit 1
            ;;
    esac
fi
if [[ "$track02_mode" == 'MODE1/2352' &&
      "$track02_md5" == b7afb338ad31be1025b53f9aff12d73a ]]; then
    track02_source_path="$track02_path"
    track02_raw_source_md5="$track02_md5"
    track02_raw_iso_projection=not_needed
fi
if [[ "$pce_fast_code_fetch_source_verify" == 1 &&
      ( "$track02_mode" != 'MODE1/2352' ||
        "$track02_md5" != f23601102138f87c33025877767ebf76 ) ]]; then
    printf '%s\n' 'FAIL: code-fetch source verification requires authentic US raw Track 02 BIN' >&2
    exit 1
fi
if [[ -n "$configured_home" ]]; then
    # The configured home is an input-map template, never the live capture
    # home. A private copy prevents an interrupted or concurrent capture from
    # retaining Mednafen's base-directory lock over the user's configuration.
    if ! cp -R "$configured_home/." "$home_dir"; then
        rm -rf "$home_dir"
        printf '%s\n' 'FAIL: could not prepare an isolated Mednafen capture home' >&2
        exit 1
    fi
    # A PCE CD backup-RAM file is exactly 2048 bytes.  A malformed file in
    # the user's normal Mednafen profile makes the isolated emulator abort
    # before its trace producer opens.  This private copy is disposable, so
    # remove only malformed PCE-sized .sav files here; never alter the real
    # configured home or a valid 2048-byte save.
    if [[ -d "$home_dir/sav" ]]; then
        find "$home_dir/sav" -type f -name '*.sav' ! -size 2048c -delete
    fi
fi
mkdir -p "$home_dir/sav"
mkdir -p "$home_dir/mcs"
capture_authentic_bram_name=
if [[ -n "$capture_authentic_bram" ]]; then
    # Copy into the private profile first, then authenticate the exact bytes
    # Mednafen will open. A change to the operator's source path during the
    # copy cannot replace already-validated bytes in this capture profile.
    if ! capture_authentic_bram_name=$(theron_prepare_authentic_bram \
        "$capture_authentic_bram" "$home_dir/sav" ffabc8d19b0915d4d9632a7ae2e90a97); then
        rm -rf "$home_dir"
        exit 1
    fi
fi
profile_sram_count=0
: >"$profile_sram_manifest"
printf '%s\n' 'FIRESTAFF_THERON_MOUSE_TRACE_V1' >"$mouse_trace"
while IFS= read -r -d '' profile_sram_path; do
    profile_sram_md5=$(md5_file "$profile_sram_path") || {
        printf '%s\n' 'FAIL: could not hash a valid copied Mednafen SRAM file' >&2
        exit 1
    }
    printf '%s %s\n' "${profile_sram_path#"$home_dir/sav/"}" "$profile_sram_md5" >>"$profile_sram_manifest"
    profile_sram_count=$((profile_sram_count + 1))
done < <(find "$home_dir/sav" -type f -name '*.sav' -size 2048c -print0)
link_capture_cue_members() {
    local source_cue=$1
    local destination_dir=$2
    local source_dir
    local member source_path destination_path destination_parent

    source_dir=$(CDPATH= cd -- "$(dirname -- "$source_cue")" && pwd)
    while IFS= read -r member; do
        [[ -n "$member" ]] || continue
        # Track 02 is replaced below by the hash-verified normalized ISO.
        [[ "$member" == "$track02_member" ]] && continue
        # An absolute FILE already resolves independently of the private CUE
        # directory. Relative members must be made visible there.
        [[ "$member" == /* ]] && continue
        case "$member" in
            ../*|*/../*|*/..)
                printf 'FAIL: CUE member escapes its source directory: %s\n' \
                    "$member" >&2
                return 1
                ;;
        esac
        source_path="$source_dir/$member"
        if [[ ! -f "$source_path" ]]; then
            printf 'FAIL: CUE member is missing from source directory: %s\n' \
                "$source_path" >&2
            return 1
        fi
        destination_path="$destination_dir/$member"
        destination_parent=$(dirname -- "$destination_path")
        mkdir -p "$destination_parent"
        if [[ -e "$destination_path" || -L "$destination_path" ]]; then
            if [[ ! -L "$destination_path" ||
                  "$(readlink "$destination_path")" != "$source_path" ]]; then
                printf 'FAIL: capture-home member collides with another file: %s\n' \
                    "$destination_path" >&2
                return 1
            fi
        else
            ln -s "$source_path" "$destination_path"
        fi
    done < <(awk '
        /^[[:space:]]*FILE[[:space:]]+"/ {
            line = $0
            sub(/^[[:space:]]*FILE[[:space:]]+"/, "", line)
            sub(/"[[:space:]]+(WAVE|BINARY)[[:space:]]*$/, "", line)
            print line
            next
        }
        /^[[:space:]]*FILE[[:space:]]+[^"[:space:]]+[[:space:]]+(WAVE|BINARY)[[:space:]]*$/ {
            line = $0
            sub(/^[[:space:]]*FILE[[:space:]]+/, "", line)
            sub(/[[:space:]]+(WAVE|BINARY)[[:space:]]*$/, "", line)
            print line
        }
    ' "$source_cue")
}
if [[ "$capture_cue_needs_split_iso" == 1 ]]; then
    capture_cue="$home_dir/theron-capture.cue"
    # Accept both the quoted and unquoted FILE spelling used by the supplied
    # retail CUE sheets. Keep Track 02 relative in the private CUE: Mednafen's
    # filesys.untrusted_fip_check rejects absolute paths even when the source
    # ISO has already been authenticated. Link only the hash-verified ISO into
    # this disposable home; audio and Track 19 references retain their layout.
    cp "$cue" "$capture_cue"
    link_capture_cue_members "$cue" "$home_dir" || exit 1
    track02_capture_member="$home_dir/$track02_member"
    if [[ -e "$track02_capture_member" || -L "$track02_capture_member" ]]; then
        printf 'FAIL: capture-home Track 02 member collides with another file: %s\n' \
            "$track02_capture_member" >&2
        exit 1
    fi
    ln -s "$capture_split_iso_cache" "$track02_capture_member"
fi
cleanup_capture() {
    local exit_status=$?

    trap - EXIT INT TERM
    if [[ "${capture_output_budget_watch_pid:-}" =~ ^[1-9][0-9]*$ ]] &&
       kill -0 "$capture_output_budget_watch_pid" 2>/dev/null; then
        kill -TERM "$capture_output_budget_watch_pid" 2>/dev/null || true
        wait "$capture_output_budget_watch_pid" 2>/dev/null || true
    fi
    if [[ "${mednafen_pid:-}" =~ ^[1-9][0-9]*$ ]] &&
       kill -0 "$mednafen_pid" 2>/dev/null; then
        # gtimeout owns a separate process group; terminate it as a group so
        # an interrupted capture cannot leave Mednafen holding its home lock.
        kill -TERM -- "-$mednafen_pid" 2>/dev/null ||
            kill -TERM "$mednafen_pid" 2>/dev/null || true
        wait "$mednafen_pid" 2>/dev/null || true
    fi
    if [[ "$cleanup_home" == 1 ]]; then
        rm -rf "$home_dir"
    fi
    return "$exit_status"
}
trap cleanup_capture EXIT INT TERM

validate_autoload_state_receipt() {
    local expected_receipt="Theron autoload state loaded: $autoload_state"
    local failure_receipt="Theron autoload state failed: $autoload_state"

    if grep -aFq -- "$failure_receipt" "$stdout_file" "$stderr_file"; then
        printf '%s\n' 'FAIL: Mednafen reported that the requested autoload state failed' >&2
        return 1
    fi
    if ! grep -aFq -- "$expected_receipt" "$stdout_file" "$stderr_file"; then
        printf '%s\n' 'FAIL: state-only trace mode lacks a successful Mednafen autoload receipt for the requested state' >&2
        return 1
    fi
    return 0
}

# The locally supplied SysCard3 dump is a 512-byte-headered image. Keep its
# source hash above for provenance, but pass Mednafen the byte-exact ROM body;
# the resulting image must match the canonical Japanese v3.0 firmware hash.
capture_system_card="$home_dir/theron-system-card-v3.pce"
if [[ -e "$capture_system_card" || -L "$capture_system_card" ]]; then
    printf '%s\n' 'FAIL: normalized System Card destination collides with capture-home data' >&2
    exit 1
fi
if ! dd if="$system_card" of="$capture_system_card" bs=512 skip=1 2>/dev/null; then
    printf '%s\n' 'FAIL: could not remove the verified 512-byte System Card header in the private capture home' >&2
    exit 1
fi
system_card_runtime_md5=$(md5_file "$capture_system_card") || {
    printf '%s\n' 'FAIL: could not hash the normalized System Card ROM body' >&2
    exit 1
}
if [[ "$system_card_runtime_md5" != 38179df8f4ac870017db21ebcbf53114 ]]; then
    printf '%s\n' 'FAIL: normalized System Card is not the canonical Japanese v3.0 ROM body' >&2
    exit 1
fi

# RMDUI defaults to the first disc, but make the capture contract explicit:
# the authenticated Track 02 medium must be inserted before BIOS execution.
launch=(
    "${timeout_command[@]}" env
    MEDNAFEN_HOME="$home_dir" \
    FIRESTAFF_THERON_IRQ2_TRACE="$trace" \
    FIRESTAFF_THERON_IRQ2_MEMORY_TRACE="$memory_trace" \
    FIRESTAFF_THERON_IRQ2_CD_TRACE="$cd_trace" \
    FIRESTAFF_THERON_ADPCM_PLAYBACK_TRACE="$adpcm_playback_trace" \
    FIRESTAFF_THERON_CDDA_COMMAND_TRACE="$cdda_command_trace" \
    FIRESTAFF_THERON_IRQ2_INPUT_TRACE="$input_trace" \
    FIRESTAFF_THERON_MOUSE_TRACE="$mouse_trace" \
    FIRESTAFF_THERON_MOUSE_INPUT_SCRIPT="$mouse_input_script" \
    FIRESTAFF_THERON_POINTER_C1DF_TRACE="$capture_pointer_c1df_trace" \
    FIRESTAFF_THERON_POINTER_TRACE_D220_ONLY="$capture_pointer_trace_d220_only" \
    FIRESTAFF_THERON_INPUT_TRACE_LIMIT="$input_trace_limit" \
    FIRESTAFF_THERON_INPUT_TRACE_START_FRAME="$input_trace_start_frame" \
    FIRESTAFF_THERON_REPLAY_INPUT_SCRIPT="$replay_input_script" \
    FIRESTAFF_THERON_REPLAY_INPUT_PORT="$replay_input_port" \
    FIRESTAFF_THERON_AUTOLOAD_STATE="$autoload_state" \
    FIRESTAFF_THERON_AUTOLOAD_MOVIE="$autoload_movie" \
    FIRESTAFF_THERON_POST_DUNGEON_ORDINAL="$post_dungeon_ordinal" \
    FIRESTAFF_THERON_POST_DUNGEON_OVERLAY_ISO="$post_dungeon_overlay_iso" \
    FIRESTAFF_THERON_TITLE_WAIT_INPUT="$title_wait_input" \
    FIRESTAFF_THERON_MENU_ROUTE="$menu_route" \
    FIRESTAFF_THERON_MAIN_RAM_LOADER_TRACE="$main_ram_loader_trace" \
    FIRESTAFF_THERON_3879_TRACE="$indirect_target_trace" \
    FIRESTAFF_THERON_D349_FOLLOW_TRACE="$d349_follow_trace" \
    FIRESTAFF_THERON_D349_FOLLOW_LIMIT="$pce_fast_d349_follow_limit" \
    FIRESTAFF_THERON_D334_FOLLOW_TRACE="$d334_follow_trace" \
    FIRESTAFF_THERON_D334_FOLLOW_LIMIT="$pce_fast_d334_follow_limit" \
    FIRESTAFF_THERON_D365_FOLLOW_TRACE="$d365_follow_trace" \
    FIRESTAFF_THERON_C852_RUNTIME_WINDOW_TRACE="$c852_runtime_window_trace" \
    FIRESTAFF_THERON_SKILL_RANK_TRACE="$skill_rank_trace_env" \
    FIRESTAFF_THERON_CAPTURE_ID="$capture_id" \
    FIRESTAFF_THERON_44D2_FOLLOW_LIMIT="$pce_fast_44d2_follow_limit" \
    FIRESTAFF_THERON_PCE_FAST_CD_RAM_TARGET_WRITE_TRACE="$cd_ram_target_write_trace" \
    FIRESTAFF_THERON_PCE_FAST_CD_RAM_TARGET_WRITE_TRACE_LIMIT="$cd_ram_target_write_trace_limit" \
    FIRESTAFF_THERON_PCE_FAST_CD_RAM_WRITER_PC_TRACE="$cd_ram_writer_pc_trace" \
    FIRESTAFF_THERON_PCE_FAST_CD_RAM_WRITER_PC_TRACE_LIMIT="$cd_ram_writer_pc_trace_limit" \
    FIRESTAFF_THERON_PCE_FAST_CD_DATA_READ_TRACE="$cd_data_port_read_trace" \
    FIRESTAFF_THERON_PCE_FAST_CD_DATA_READ_TRACE_LIMIT="$cd_data_read_trace_limit" \
    FIRESTAFF_THERON_PCE_FAST_CD_DATA_READ_START_AT_TRACK02="$cd_data_read_start_at_track02" \
    FIRESTAFF_THERON_PCE_FAST_EXACT_SOURCE_LBA="$cd_exact_source_lba" \
    FIRESTAFF_THERON_SYSTEM_CARD_DISPATCH_TRACE="$system_card_dispatch_trace" \
    FIRESTAFF_THERON_SYSTEM_CARD_CODE_FOLLOW_TRACE="$system_card_code_follow_trace" \
    FIRESTAFF_THERON_SYSTEM_CARD_BOOTSTRAP_FOLLOW_TRACE="$system_card_bootstrap_follow_trace" \
    FIRESTAFF_THERON_SYSTEM_CARD_STATUS_TRACE="$system_card_status_trace" \
    FIRESTAFF_THERON_SYSTEM_CARD_CALLBACK_STATE_TRACE="$system_card_callback_state_trace" \
    FIRESTAFF_THERON_SYSTEM_CARD_DECISION_TRACE="$system_card_decision_trace" \
    FIRESTAFF_THERON_SYSTEM_CARD_DECISION_TRACE_SCOPE="$pce_fast_syscard_decision_scope" \
    FIRESTAFF_THERON_SYSTEM_CARD_IO_RAM_TRACE="$system_card_io_ram_trace" \
    FIRESTAFF_THERON_SYSTEM_CARD_RETURN_TRACE="$system_card_return_follow_trace" \
    FIRESTAFF_THERON_SYSTEM_CARD_BRANCH_SUCCESSOR_TRACE="$system_card_branch_successor_trace" \
    FIRESTAFF_THERON_SYSTEM_CARD_EXCHANGE_OPERAND_TRACE="$system_card_exchange_operand_trace" \
    FIRESTAFF_THERON_SYSTEM_CARD_IO_RAM_PC_FILTER="$system_card_io_ram_pc_filter" \
    FIRESTAFF_THERON_PCE_FAST_TRACK02_INDEX1_FILE_OFFSET="$track02_index1_file_offset" \
    FIRESTAFF_THERON_PCE_FAST_TRACK02_SECTOR_BYTES="$track02_sector_bytes" \
    FIRESTAFF_THERON_MAIN_RAM_CONSUMER_TRACE="$main_ram_consumer_trace" \
    FIRESTAFF_THERON_SPAWN_CONSUMER_PC_FILTER="$spawn_consumer_pc_filter" \
    FIRESTAFF_THERON_PCE_FAST_MAIN_RAM_CONSUMER_RANGE="$pce_fast_main_ram_consumer_range" \
    FIRESTAFF_THERON_PCE_FAST_MAIN_RAM_TARGET_WRITE_RANGE="$pce_fast_main_ram_target_write_range_receipt" \
    FIRESTAFF_THERON_MAIN_RAM_TARGET_WRITE_SAMPLE_LIMIT="$pce_fast_main_ram_target_write_sample_limit" \
    FIRESTAFF_THERON_MAIN_RAM_TARGET_WRITE_TRACE="$pce_fast_main_ram_target_write_trace" \
    FIRESTAFF_THERON_MAIN_RAM_TARGET_WRITE_WRITER_PC_FILTER="$pce_fast_main_ram_target_write_writer_pc_filter" \
    FIRESTAFF_THERON_TIA_TRACE="$pce_fast_tia_trace" \
    FIRESTAFF_THERON_TIA_TRACE_LIMIT="$pce_fast_tia_trace_limit" \
    FIRESTAFF_THERON_INDIRECT_JUMP_TRACE="$pce_fast_indirect_jump_trace" \
    FIRESTAFF_THERON_INDIRECT_JUMP_TRACE_LIMIT=64 \
    FIRESTAFF_THERON_INDIRECT_JUMP_FOLLOW_TRACE="$pce_fast_indirect_jump_follow_trace" \
    FIRESTAFF_THERON_PCE_FAST_CODE_RAM_WRITE_TRACE="$pce_fast_code_ram_write_trace" \
    FIRESTAFF_THERON_PCE_FAST_CODE_RAM_WRITE_RANGE="$pce_fast_code_ram_write_range_runtime" \
    FIRESTAFF_THERON_SELECTED_RECORD_TRACE="$selected_record_trace" \
    FIRESTAFF_THERON_MAIN_RAM_CONSUMER_SAMPLE_LIMIT="$main_ram_consumer_sample_limit" \
    FIRESTAFF_THERON_MAIN_RAM_TARGET_TRACE="$main_ram_target_trace" \
    FIRESTAFF_THERON_RAM_PROVENANCE_TRACE="$ram_provenance_trace" \
    FIRESTAFF_THERON_RAM_PROVENANCE_DIRECT="${THERON_CAPTURE_RAM_PROVENANCE_DIRECT:-0}" \
    FIRESTAFF_THERON_RECORD_WATCH_TRACE="$record_watch_trace" \
    FIRESTAFF_THERON_MOVEMENT_DATA_READ_TRACE="$movement_data_read_trace" \
    FIRESTAFF_THERON_MOVEMENT_DATA_READ_SAMPLE_LIMIT="$movement_data_read_sample_limit" \
    FIRESTAFF_THERON_PCE_FAST_MOVEMENT_CONTEXT_TRACE="$pce_fast_movement_context_trace" \
    FIRESTAFF_THERON_PCE_FAST_MOVEMENT_CONTEXT_SAMPLE_LIMIT="${THERON_CAPTURE_PCE_FAST_MOVEMENT_CONTEXT_SAMPLE_LIMIT:-128}" \
    FIRESTAFF_THERON_PCE_FAST_MOVEMENT_CONTEXT_START_FRAME="${THERON_CAPTURE_PCE_FAST_MOVEMENT_CONTEXT_START_FRAME:-$input_trace_start_frame}" \
    FIRESTAFF_THERON_PCE_FAST_MOVEMENT_CONTEXT_MAIN_RAM_RANGE="${THERON_CAPTURE_PCE_FAST_MOVEMENT_CONTEXT_MAIN_RAM_RANGE:-}" \
    FIRESTAFF_THERON_SPAWN_CONSUMER_TRACE="$spawn_consumer_trace" \
    FIRESTAFF_THERON_SPAWN_REGISTER_TRACE="$spawn_register_trace" \
    FIRESTAFF_THERON_SPAWN_REGISTER_SAMPLE_LIMIT="${THERON_CAPTURE_SPAWN_REGISTER_SAMPLE_LIMIT:-65536}" \
    FIRESTAFF_THERON_RNG_CONSUMER_TRACE="$rng_consumer_trace" \
    FIRESTAFF_THERON_RNG_CONSUMER_SAMPLE_LIMIT="$rng_consumer_sample_limit" \
    FIRESTAFF_THERON_RNG_CONSUMER_WINDOW_LIMIT="$rng_consumer_window_limit" \
    FIRESTAFF_THERON_RNG_CODE_TRACE="$rng_code_trace" \
    FIRESTAFF_THERON_RNG_STATE_TRACE="$rng_state_trace" \
    FIRESTAFF_THERON_RNG_GENERATOR_CONTEXT_TRACE="$rng_generator_context_trace" \
    FIRESTAFF_THERON_VRAM_SNAPSHOT="$vram_snapshot" \
    FIRESTAFF_THERON_VCE_SNAPSHOT="$vce_snapshot" \
    FIRESTAFF_THERON_VDC_STATE_SNAPSHOT="$vdc_state_snapshot" \
    FIRESTAFF_THERON_VDC_SAT_SNAPSHOT="$vdc_sat_snapshot" \
    FIRESTAFF_THERON_VDC_IO_TRACE="$vdc_io_trace" \
    FIRESTAFF_THERON_MAIN_RAM_SNAPSHOT="$main_ram_snapshot" \
    FIRESTAFF_THERON_BRAM_SNAPSHOT="$bram_snapshot" \
    FIRESTAFF_THERON_PCE_FAST_MAIN_RAM_SNAPSHOT="$pce_fast_main_ram_snapshot" \
    FIRESTAFF_THERON_PCE_FAST_VRAM_SNAPSHOT="$pce_fast_vram_snapshot" \
    FIRESTAFF_THERON_PCE_FAST_VCE_SNAPSHOT="$pce_fast_vce_snapshot" \
    FIRESTAFF_THERON_PCE_FAST_SAT_SNAPSHOT="$pce_fast_vdc_sat_snapshot" \
    FIRESTAFF_THERON_PCE_FAST_VDC_STATE_SNAPSHOT="$pce_fast_vdc_state_snapshot" \
    FIRESTAFF_THERON_PCE_FAST_FRAME_SNAPSHOT_FRAME="$pce_fast_frame_snapshot_frame" \
    FIRESTAFF_THERON_PCE_FAST_FRAME_SNAPSHOT_PREFIX="$pce_fast_frame_snapshot_prefix" \
    FIRESTAFF_THERON_PCE_FAST_VRAM_COMMIT_TRACE="$pce_fast_vram_commit_trace_env" \
    FIRESTAFF_THERON_PCE_FAST_VRAM_COMMIT_TRACE_LIMIT="$pce_fast_vram_commit_trace_limit" \
    FIRESTAFF_THERON_PCE_FAST_VRAM_COMMIT_START_AT_TRACK02="$pce_fast_vram_commit_start_at_track02" \
    FIRESTAFF_THERON_PCE_FAST_VRAM_COMMIT_START_AT_INPUT="$pce_fast_vram_commit_start_at_input" \
    FIRESTAFF_THERON_PCE_FAST_VCE_WRITE_TRACE="$pce_fast_vce_write_trace_env" \
    FIRESTAFF_THERON_PCE_FAST_VCE_WRITE_TRACE_LIMIT="$pce_fast_vce_write_trace_limit" \
    FIRESTAFF_THERON_PCE_FAST_A1B7_BMT_WRITE_TRACE="$pce_fast_a1b7_bmt_write_trace" \
    FIRESTAFF_THERON_PCE_FAST_A1A9_INIT_TRACE="$pce_fast_a1a9_init_trace" \
    FIRESTAFF_THERON_PCE_FAST_C852_FETCH_TRACE="$pce_fast_c852_fetch_trace" \
    FIRESTAFF_THERON_PCE_FAST_PARTY_RAM_TRACE="$pce_fast_party_ram_trace" \
    FIRESTAFF_THERON_POINTER_RAM_WRITE_TRACE="$pce_fast_pointer_ram_write_trace" \
    FIRESTAFF_THERON_SAVE_MANAGER_CODE_DUMP="$save_manager_code_dump" \
    FIRESTAFF_THERON_COMMAND_RAM_TRACE="$command_ram_trace" \
    FIRESTAFF_THERON_COMMAND_CONSUMER_TRACE="$command_consumer_trace" \
    FIRESTAFF_THERON_COMMAND_CODE_SNAPSHOT="$command_code_snapshot" \
    FIRESTAFF_THERON_COMMAND_RAM_BEFORE_SNAPSHOT="$command_ram_before_snapshot" \
    FIRESTAFF_THERON_COMMAND_RAM_AFTER_SNAPSHOT="$command_ram_after_snapshot" \
    FIRESTAFF_THERON_VDC_IO_TRACE_LIMIT="$vdc_io_trace_limit" \
    FIRESTAFF_THERON_HUC6280_23AD_TRACE="$huc6280_23ad_trace" \
    SDL_VIDEODRIVER="$capture_sdl_video_driver" \
    SDL_AUDIODRIVER=dummy \
    "$mednafen_bin" \
    -force_module "$capture_mednafen_module" \
    -which_medium 0 \
    -sound "$capture_sound" \
    -video.driver softfb \
    -filesys.path_sav "$home_dir/sav" \
)
if [[ -n "$capture_authentic_bram_name" ]]; then
    launch+=(-filesys.fname_sav "$capture_authentic_bram_name")
fi
launch+=(
    -filesys.path_state "$home_dir/mcs" \
    -pce.input.multitap 0 \
    "${capture_input_args[@]}" \
    -"$capture_arcadecard_setting" 0 \
    -"$capture_cdbios_setting" "$capture_system_card" \
    "$capture_cue"
)
set +e
"${launch[@]}" >"$stdout_file" 2>"$stderr_file" &
mednafen_pid=$!
capture_output_budget_watch_pid=
capture_output_budget_args=(
    --pid "$mednafen_pid"
    --limit-bytes "$capture_output_budget_bytes"
    --marker "$capture_output_budget_marker"
    --directory "$trace_dir"
    --prefix "$(basename -- "$trace")"
    --path "$trace"
)
if [[ -n "$huc6280_23ad_trace" ]]; then
    capture_output_budget_args+=(--path "$huc6280_23ad_trace")
fi
python3 "$script_dir/watch_theron_capture_output_budget.py" \
    "${capture_output_budget_args[@]}" &
capture_output_budget_watch_pid=$!
mednafen_ui_pid=0
if [[ "$host_input_requested" == 1 ]]; then
    host_key_previous_delay=0
    host_key_sequence_codes=()
    host_key_sequence_delays=()
    host_key_sequence_holds=()
    host_key_sequence_scancodes=()
    if [[ -n "$host_key_sequence" ]]; then
        IFS=',' read -r -a host_key_sequence_entries <<<"$host_key_sequence"
        host_key_repeats=${#host_key_sequence_entries[@]}
        for host_key_sequence_entry in "${host_key_sequence_entries[@]}"; do
            host_key_sequence_label=${host_key_sequence_entry%@*}
            case "$host_key_sequence_label" in
                run|return) host_key_sequence_key=run ;;
                select) host_key_sequence_key=select ;;
                *) host_key_sequence_key=$host_key_sequence_label ;;
            esac
            host_key_sequence_delays+=("${host_key_sequence_entry#*@}")
            host_key_sequence_codes+=("$(capture_host_key_for_label "$host_key_sequence_label")")
            host_key_sequence_scancodes+=("$(capture_profile_scancode "pce.input.port1.gamepad.$host_key_sequence_key")")
        done
        if [[ -n "$host_key_holds" ]]; then
            IFS=',' read -r -a host_key_sequence_holds <<<"$host_key_holds"
        fi
    elif [[ -n "$host_key_delays" ]]; then
        IFS=',' read -r -a host_key_delay_entries <<<"$host_key_delays"
        host_key_repeats=${#host_key_delay_entries[@]}
    else
        host_key_delay_entries=("$host_key_delay")
    fi
    # Resolve only descendants of this capture's timeout/env launcher. A
    # global pgrep can select a stale Mednafen process from another capture.
    # The timeout/env process needs a short, bounded window to spawn Mednafen.
    mednafen_ui_pid=$(resolve_mednafen_ui_pid_with_retry "$mednafen_pid" || true)
    if [[ ! "$mednafen_ui_pid" =~ ^[1-9][0-9]*$ ]]; then
        kill "$mednafen_pid" 2>/dev/null || true
        wait "$mednafen_pid" 2>/dev/null || true
        printf '%s\n' 'FAIL: could not resolve the launched Mednafen UI process' >&2
        exit 1
    fi
    if [[ "$host_input_backend" == xdotool_x11 ]]; then
        mednafen_window_id=$(resolve_mednafen_window_id_with_retry "$mednafen_ui_pid" || true)
        if [[ ! "$mednafen_window_id" =~ ^[1-9][0-9]*$ ]]; then
            kill "$mednafen_pid" 2>/dev/null || true
            wait "$mednafen_pid" 2>/dev/null || true
            printf '%s\n' 'FAIL: could not resolve an X11 window owned by the launched Mednafen process' >&2
            exit 1
        fi
        if ! xdotool windowfocus --sync "$mednafen_window_id"; then
            kill "$mednafen_pid" 2>/dev/null || true
            wait "$mednafen_pid" 2>/dev/null || true
            printf '%s\n' 'FAIL: could not focus the launched Mednafen X11 window' >&2
            exit 1
        fi
        if [[ "$(xdotool getwindowfocus 2>/dev/null || true)" != "$mednafen_window_id" ]]; then
            kill "$mednafen_pid" 2>/dev/null || true
            wait "$mednafen_pid" 2>/dev/null || true
            printf '%s\n' 'FAIL: Mednafen did not retain X11 keyboard focus' >&2
            exit 1
        fi
    fi
    if [[ "$input_route" == global_hid ]]; then
        if ! cliclick "c:${host_focus_x},${host_focus_y}" ||
           ! activate_mednafen_ui_pid_with_retry "$mednafen_ui_pid"; then
            kill "$mednafen_pid" 2>/dev/null || true
            wait "$mednafen_pid" 2>/dev/null || true
            printf '%s\n' 'FAIL: macOS could not focus Mednafen for global HID input; grant accessibility permission to the invoking terminal' >&2
            exit 1
        fi
        # Cocoa activation is asynchronous; wait until the activated process
        # owns the foreground before using the global HID route.  The delay is
        # configurable because macOS can restore another SDL window while the
        # System Card is still opening the CD title.
        sleep "$capture_input_grab_delay"
    fi
    # The CPU trace is stdio-buffered until shutdown. The input producer is
    # flushed per capture event and is the safe readiness boundary for
    # scheduling real host input while the process is still running.
    input_trace_source_marker=source=mednafen-pce-instrumented-input
    if [[ "$capture_mednafen_module" == pce_fast ]]; then
        input_trace_source_marker=source=mednafen-pce-fast-instrumented-input
    fi
    if ! wait_for_trace_producer "$input_trace" \
        "$((capture_startup_grace * 4))" \
        "$input_trace_source_marker"; then
        kill "$mednafen_pid" 2>/dev/null || true
        wait "$mednafen_pid" 2>/dev/null || true
        printf '%s\n' 'FAIL: Mednafen did not produce an instrumented trace before host-input scheduling' >&2
        exit 1
    fi
    # Mednafen does not deliver emulated keyboard state until input grab is
    # active. Derive the Linux X11 chord from the copied profile; the macOS
    # Quartz helper retains its checked-in Ctrl+Shift+G shortcut.
    grab_trace_ready=0
    grab_receipt_valid=0
    # A foreground SDL window can be replaced by another app between focus
    # and the first chord. Retry only this reversible input handshake, and
    # require the emulator's own input_grab_state marker before gameplay keys.
    for ((grab_attempt = 1; grab_attempt <= 4; ++grab_attempt)); do
        if [[ "$host_input_backend" == xdotool_x11 ]]; then
            if [[ "$(xdotool getwindowfocus 2>/dev/null || true)" == "$mednafen_window_id" ]] &&
               xdotool key "$input_grab_x11_chord"; then
                grab_receipt_valid=1
            fi
        else
            grab_quartz_arguments=("$mednafen_ui_pid")
            if [[ "$input_route" == global_hid ]]; then
                grab_quartz_arguments+=(--global-hid)
            fi
            expected_grab_route=quartz_chord=posted_to_pid
            if [[ "$input_route" == global_hid ]]; then
                expected_grab_route=quartz_chord=posted_to_global_hid
            fi
            grab_receipt=$(swift "$quartz_grab_script" "${grab_quartz_arguments[@]}" 2>/dev/null || true)
            if [[ "$grab_receipt" == *$'quartz_event_access=granted'* &&
                  "$grab_receipt" == *"$expected_grab_route"* &&
                  "$grab_receipt" == *"quartz_target_pid=$mednafen_ui_pid"* &&
                  "$grab_receipt" == *'quartz_chord_keys=ctrl+shift+g'* ]]; then
                grab_receipt_valid=1
            fi
        fi
        if [[ "$grab_receipt_valid" == 1 ]]; then
            for ((grab_wait = 0; grab_wait < 40; ++grab_wait)); do
                if grep -Fq 'input_grab_state enabled=1' "$input_trace"; then
                    grab_trace_ready=1
                    break
                fi
                sleep 0.25
            done
            [[ "$grab_trace_ready" == 1 ]] && break
        fi
        sleep 1
    done
    if [[ "$grab_receipt_valid" != 1 || "$grab_trace_ready" != 1 ]]; then
        kill "$mednafen_pid" 2>/dev/null || true
        wait "$mednafen_pid" 2>/dev/null || true
        printf 'FAIL: Mednafen did not attest InputGrab=1 after host chord retries (receipt=%s trace=%s)\n' \
            "$grab_receipt_valid" "$grab_trace_ready" >&2
        exit 1
    fi
    if [[ "$host_input_backend" == xdotool_x11 ]]; then
            printf 'host_input_grab_chord route=%s target_pid=%s window_id=%s keys=%s attempts=%s\n' \
            "$host_input_backend" "$mednafen_ui_pid" "${mednafen_window_id:-none}" \
            "$input_grab_x11_chord" "$grab_attempt" >>"$input_trace"
    else
        printf 'host_input_grab_chord route=%s target_pid=%s keys=ctrl+shift+g attempts=%s\n' \
            "$host_input_backend" "$mednafen_ui_pid" "$grab_attempt" >>"$input_trace"
    fi
    sleep 0.2
    host_key_schedule_seconds=$SECONDS
    # Send real Quartz key-down/up pairs after PID-bound focus.
    # The old AppleScript tap never consumed THERON_CAPTURE_HOST_KEY_HOLD, so
    # its receipt overstated what reached SDL.  These explicit pairs make the
    # requested duration and repeat count observable at the host boundary;
    # only Mednafen's own input trace can establish emulated delivery.
    for ((host_key_attempt = 1; host_key_attempt <= host_key_repeats; ++host_key_attempt)); do
        if [[ -n "$host_key_sequence" ]]; then
            host_key_current_delay=${host_key_sequence_delays[$((host_key_attempt - 1))]}
            host_key_current_code=${host_key_sequence_codes[$((host_key_attempt - 1))]}
            host_key_current_hold=$host_key_hold
            if [[ -n "$host_key_holds" ]]; then
                host_key_current_hold=${host_key_sequence_holds[$((host_key_attempt - 1))]}
            fi
            if (( host_key_attempt > 1 && host_key_current_delay < host_key_previous_delay )); then
                kill "$mednafen_pid" 2>/dev/null || true
                wait "$mednafen_pid" 2>/dev/null || true
                printf '%s\n' 'FAIL: THERON_CAPTURE_HOST_KEY_SEQUENCE times must be ordered' >&2
                exit 1
            fi
        elif [[ -n "$host_key_delays" ]]; then
            host_key_current_delay=${host_key_delay_entries[$((host_key_attempt - 1))]}
            host_key_current_code=$host_key_code
            host_key_current_hold=$host_key_hold
            if (( host_key_attempt > 1 && host_key_current_delay < host_key_previous_delay )); then
                kill "$mednafen_pid" 2>/dev/null || true
                wait "$mednafen_pid" 2>/dev/null || true
                printf '%s\n' 'FAIL: THERON_CAPTURE_HOST_KEY_DELAYS must be ordered' >&2
                exit 1
            fi
        else
            host_key_current_delay=${host_key_delay_entries[0]}
            host_key_current_code=$host_key_code
            host_key_current_hold=$host_key_hold
        fi
        host_key_elapsed_seconds=$((SECONDS - host_key_schedule_seconds))
        if (( host_key_current_delay > host_key_elapsed_seconds )); then
            sleep "$((host_key_current_delay - host_key_elapsed_seconds))"
        fi
        host_key_previous_delay=$host_key_current_delay
        if [[ "$host_input_backend" == xdotool_x11 ]]; then
            if [[ "$(xdotool getwindowfocus 2>/dev/null || true)" != "$mednafen_window_id" ]] ||
               ! xdotool keydown "$host_key_current_code" ||
               ! sleep "$host_key_current_hold" ||
               ! xdotool keyup "$host_key_current_code"; then
                kill "$mednafen_pid" 2>/dev/null || true
                wait "$mednafen_pid" 2>/dev/null || true
                printf '%s\n' 'FAIL: xdotool could not deliver the requested X11 key pair' >&2
                exit 1
            fi
        else
            quartz_arguments=("$host_key_current_code" "$host_key_current_hold" "$mednafen_ui_pid")
            if [[ "$input_route" == global_hid ]]; then
                quartz_arguments+=(--global-hid)
            fi
            quartz_receipt=$(swift "$quartz_keypair_script" "${quartz_arguments[@]}") || {
                kill "$mednafen_pid" 2>/dev/null || true
                wait "$mednafen_pid" 2>/dev/null || true
                printf '%s\n' 'FAIL: macOS could not deliver the requested Quartz key pair' >&2
                exit 1
            }
            expected_quartz_route=quartz_keypair=posted_to_pid
            expected_quartz_activation=quartz_activation=not_required
            if [[ "$input_route" == global_hid ]]; then
                expected_quartz_route=quartz_keypair=posted_to_global_hid
                expected_quartz_activation=quartz_activation=accepted
            fi
            if [[ "$quartz_receipt" != *$'quartz_event_access=granted'* ||
                  "$quartz_receipt" != *"$expected_quartz_route"* ||
                  "$quartz_receipt" != *"quartz_target_pid=$mednafen_ui_pid"* ||
                  "$quartz_receipt" != *"$expected_quartz_activation"* ]]; then
                kill "$mednafen_pid" 2>/dev/null || true
                wait "$mednafen_pid" 2>/dev/null || true
                printf '%s\n' 'FAIL: Quartz helper did not attest requested key delivery' >&2
                exit 1
            fi
            if [[ "$input_route" == global_hid &&
                  "$quartz_receipt" != *"quartz_frontmost_pid=$mednafen_ui_pid"* ]]; then
                kill "$mednafen_pid" 2>/dev/null || true
                wait "$mednafen_pid" 2>/dev/null || true
                printf '%s\n' 'FAIL: Quartz global HID delivery requires Mednafen to own the foreground' >&2
                exit 1
            fi
        fi
        if [[ -n "$host_key_sequence" ]]; then
            host_key_current_scancode=${host_key_sequence_scancodes[$((host_key_attempt - 1))]}
            host_key_expected_scancode_downs=0
            for ((host_key_scancode_index = 0;
                  host_key_scancode_index < host_key_attempt;
                  ++host_key_scancode_index)); do
                if [[ "${host_key_sequence_scancodes[$host_key_scancode_index]}" == "$host_key_current_scancode" ]]; then
                    ((host_key_expected_scancode_downs += 1))
                fi
            done
            if ! wait_for_host_key_scancode_presses "$input_trace" \
                "$host_key_current_scancode" "$host_key_expected_scancode_downs" 40; then
                kill "$mednafen_pid" 2>/dev/null || true
                wait "$mednafen_pid" 2>/dev/null || true
                printf 'FAIL: Mednafen did not observe host key down %s (SDL scancode %s, occurrence %s)\n' \
                    "$host_key_current_code" "$host_key_current_scancode" \
                    "$host_key_expected_scancode_downs" >&2
                exit 1
            fi
        fi
        # The first two Run presses prove PID-bound delivery before the route
        # enters original loading screens. Later screens can intentionally
        # defer SDL dispatch; their actual count remains in the final receipt.
        if (( host_key_attempt <= 2 )) &&
           ! wait_for_host_key_events "$input_trace" "$((host_key_attempt * 2 - 1))" 40; then
            kill "$mednafen_pid" 2>/dev/null || true
            wait "$mednafen_pid" 2>/dev/null || true
            printf 'FAIL: Mednafen did not observe preflight key-down attempt %s after host delivery\n' "$host_key_attempt" >&2
            exit 1
        fi
        sleep 0.2
    done
fi
wait "$mednafen_pid"
status=$?
if [[ -e "$capture_output_budget_marker" ]]; then
    wait "$capture_output_budget_watch_pid" 2>/dev/null
    capture_output_budget_watch_status=$?
else
    kill -TERM "$capture_output_budget_watch_pid" 2>/dev/null || true
    wait "$capture_output_budget_watch_pid" 2>/dev/null
    capture_output_budget_watch_status=$?
fi
capture_output_budget_watch_pid=
if [[ -e "$capture_output_budget_marker" ]]; then
    printf 'FAIL: capture output watchdog rejected the run; receipt: %s\n' \
        "$capture_output_budget_marker" >&2
    cat "$capture_output_budget_marker" >&2
    exit 1
fi
if (( capture_output_budget_watch_status != 0 && capture_output_budget_watch_status != 143 )); then
    printf 'FAIL: capture output budget watchdog exited unexpectedly with status %s\n' \
        "$capture_output_budget_watch_status" >&2
    exit 1
fi
set -e

autoload_state_load_status=not_requested
if [[ -n "$autoload_state" ]]; then
    validate_autoload_state_receipt || exit 1
    autoload_state_load_status=verified
fi
if [[ "$state_trace_only" == 1 && "$autoload_state_load_status" != verified ]]; then
    printf '%s\n' 'FAIL: state-only trace mode requires a successful save-state autoload receipt' >&2
    exit 1
fi

if [[ "$pce_fast_code_ram_write_trace_enabled" == 1 ]]; then
    if grep -Fq 'FIRESTAFF_THERON_PCE_FAST_CODE_RAM_WRITE_TRACE_ERROR' "$stderr_file"; then
        printf '%s\n' 'FAIL: Mednafen reported an error while writing the PCE Fast code-bank RAM trace' >&2
        exit 1
    fi
    if [[ ! -s "$pce_fast_code_ram_write_trace" ]] ||
       ! grep -Fqx "source=mednafen-pce-fast-code-ram-write-v2 event_sequence_source=TheronTraceCDSharedEventSequence physical_range=$pce_fast_code_ram_write_range_receipt" \
           "$pce_fast_code_ram_write_trace"; then
        printf '%s\n' 'FAIL: Mednafen did not produce a valid PCE Fast code-bank RAM-write trace' >&2
        exit 1
    fi
fi
if [[ -n "$pce_fast_main_ram_target_write_trace" ]]; then
    if grep -Fq 'FIRESTAFF_THERON_MAIN_RAM_TARGET_WRITE_TRACE_ERROR' "$stderr_file"; then
        printf '%s\n' 'FAIL: Mednafen reported an error while writing the PCE Fast main-RAM target trace' >&2
        exit 1
    fi
    if [[ ! -s "$pce_fast_main_ram_target_write_trace" ]] ||
       ! awk -v capture_id="$capture_id" \
           -v expected_range="$pce_fast_main_ram_target_write_range_receipt" \
           -v expected_limit="$pce_fast_main_ram_target_write_sample_limit" \
           -v expected_filter="$pce_fast_main_ram_target_write_writer_pc_filter" '
        NR == 1 {
            expected_fields = expected_filter == "all" ? 5 : 6
            if (NF != expected_fields || $1 != "source=mednafen-pce-fast-main-ram-target-write-v2" ||
                $2 != "event_sequence_source=TheronTraceCDSharedEventSequence" ||
                $3 != ("capture_id=" capture_id) || $4 != ("range=" expected_range) ||
                $5 != ("sample_limit=" expected_limit)) exit 1
            if (expected_filter != "all" && $6 != ("writer_pc_filter=" expected_filter)) exit 1
            found = 1
            exit
        }
        END { if (!found) exit 1 }
    ' "$pce_fast_main_ram_target_write_trace"; then
        printf '%s\n' 'FAIL: Mednafen did not produce a valid PCE Fast main-RAM target-write trace' >&2
        exit 1
    fi
fi
if [[ "$pce_fast_tia_trace_enabled" == 1 ]]; then
    tia_trace_header='source=mednafen-pce-fast-theron-tia-byte-trace-v3 event_sequence_source=TheronTraceCDSharedEventSequence target_pc_range=4600-46ff,syscard-0000-read-fcbf-write-bit20'
    if [[ ! -s "$pce_fast_tia_trace" ]] ||
       ! grep -Fqx "$tia_trace_header" "$pce_fast_tia_trace"; then
        printf '%s\n' 'FAIL: Mednafen did not produce a valid PCE Fast TIA byte trace' >&2
        exit 1
    fi
    if grep -Eq '^tia(_zero_page)?_truncated ' "$pce_fast_tia_trace"; then
        printf '%s\n' 'FAIL: PCE Fast TIA trace reached its configured output limit' >&2
        exit 1
    fi
fi

if [[ "$capture_mednafen_module" == pce_fast ]] &&
   grep -Fq 'FIRESTAFF_THERON_PCE_FAST_MAIN_RAM_CONSUMER_TRACE_ERROR' "$stderr_file"; then
    printf '%s\n' 'FAIL: Mednafen reported an error while writing the PCE Fast main-RAM consumer trace' >&2
    exit 1
fi
if [[ -n "$pce_fast_c852_fetch_trace" ]]; then
    if grep -Fq 'FIRESTAFF_THERON_PCE_FAST_C852_FETCH_TRACE_ERROR' "$stderr_file"; then
        printf '%s\n' 'FAIL: Mednafen reported an error while writing the C852 opcode-fetch trace' >&2
        exit 1
    fi
    if [[ ! -s "$pce_fast_c852_fetch_trace" ]] ||
       ! grep -Fqx 'source=mednafen-pce-fast-c852-opcode-fetch event_sequence_source=TheronTraceCDSharedEventSequence' "$pce_fast_c852_fetch_trace"; then
        printf '%s\n' 'FAIL: Mednafen did not produce a valid C852 opcode-fetch trace' >&2
        exit 1
    fi
fi
if [[ -n "$pce_fast_c852_fetch_source_report" ]]; then
    if ! python3 "$script_dir/verify_theron_pce_fast_code_fetch_source.py" \
            "$pce_fast_c852_fetch_trace" "$track02_path" \
            > "$pce_fast_c852_fetch_source_report"; then
        printf '%s\n' 'FAIL: C852/Drator fetched-code trace did not bind both reader PCs to authentic US Track 02' >&2
        cat -- "$pce_fast_c852_fetch_source_report" >&2 || true
        exit 1
    fi
fi
if [[ "$capture_mednafen_module" == pce_fast ]] &&
   { [[ ! -s "$main_ram_consumer_trace" ]] ||
     ! grep -Fqx 'source=mednafen-pce-fast-main-ram-consumer-read event_sequence_source=TheronTraceCDSharedEventSequence' "$main_ram_consumer_trace"; }; then
    printf '%s\n' 'FAIL: Mednafen did not produce a valid PCE Fast main-RAM consumer trace' >&2
    exit 1
fi
system_card_code_follow_status=not_applicable
system_card_code_follow_rows=0
system_card_bootstrap_follow_status=not_applicable
system_card_bootstrap_follow_rows=0
system_card_target_follow_rows=0
pce_fast_indirect_jump_trace_status=not_requested
pce_fast_indirect_jump_trace_rows=0
pce_fast_indirect_jump_follow_trace_status=not_requested
pce_fast_indirect_jump_follow_trace_rows=0
pce_fast_indirect_jump_follow_trace_windows=0
pce_fast_indirect_jump_follow_trace_open_windows=0
pce_fast_indirect_jump_follow_trace_truncated_windows=0
if [[ "$capture_mednafen_module" == pce_fast && "$state_trace_only" != 1 ]]; then
    if [[ ! -s "$system_card_code_follow_trace" ]] ||
       ! grep -Fqx 'source=mednafen-pce-fast-system-card-code-follow-v1 start_pc=6148 limit=256 terminal=next-instruction-fetch event_sequence_source=TheronTraceCDSharedEventSequence' \
           "$system_card_code_follow_trace"; then
        printf '%s\n' 'FAIL: Mednafen did not produce a valid PCE Fast System Card code-follow trace' >&2
        exit 1
    fi
    system_card_code_follow_receipt=$(python3 "$script_dir/verify_theron_jp_code_follow_trace.py" \
        "$system_card_code_follow_trace") || exit 1
    read -r system_card_code_follow_status_field system_card_code_follow_rows_field <<<"$system_card_code_follow_receipt"
    system_card_code_follow_status=${system_card_code_follow_status_field#status=}
    system_card_code_follow_rows=${system_card_code_follow_rows_field#rows=}
    if [[ ! -s "$system_card_status_trace" ]]; then
        printf '%s\n' 'FAIL: Mednafen did not produce the PCE Fast System Card status-read trace' >&2
        exit 1
    fi
    system_card_status_receipt=$(python3 "$script_dir/verify_theron_syscard_status_trace.py" \
        "$system_card_status_trace") || exit 1
    printf '%s\n' "$system_card_status_receipt"
    if [[ ! -s "$system_card_callback_state_trace" ]]; then
        printf '%s\n' 'FAIL: Mednafen did not produce the PCE Fast System Card callback-state trace' >&2
        exit 1
    fi
    system_card_callback_state_receipt=$(python3 "$script_dir/verify_theron_syscard_callback_state_trace.py" \
        "$system_card_callback_state_trace") || exit 1
    printf '%s\n' "$system_card_callback_state_receipt"
    if [[ ! -s "$system_card_io_ram_trace" ]]; then
        printf '%s\n' 'FAIL: Mednafen did not produce the PCE Fast System Card I/O/RAM trace' >&2
        exit 1
    fi
    system_card_io_ram_receipt=$(python3 "$script_dir/verify_theron_syscard_io_ram_trace.py" \
        "$system_card_io_ram_trace" "$system_card") || exit 1
    printf '%s\n' "$system_card_io_ram_receipt"
    system_card_io_ram_rows=${system_card_io_ram_receipt#*rows=}
    system_card_io_ram_rows=${system_card_io_ram_rows%% *}
    if [[ ! -s "$system_card_decision_trace" ]]; then
        printf '%s\n' 'FAIL: Mednafen did not produce the PCE Fast System Card decision trace' >&2
        exit 1
    fi
    system_card_decision_receipt=$(python3 "$script_dir/verify_theron_syscard_decision_trace.py" \
        "$system_card_decision_trace") || exit 1
    printf '%s\n' "$system_card_decision_receipt"
    system_card_decision_rows=${system_card_decision_receipt#*decision rows=}
    system_card_decision_rows=${system_card_decision_rows%% *}
    if [[ ! -s "$system_card_bootstrap_follow_trace" ]]; then
        printf '%s\n' 'FAIL: Mednafen did not produce a valid PCE Fast System Card bootstrap-follow trace' >&2
        exit 1
    fi
    system_card_bootstrap_follow_receipt=$(python3 "$script_dir/verify_theron_jp_syscard_bootstrap_follow.py" \
        --allow-missing-launch "$system_card_bootstrap_follow_trace") || exit 1
    if [[ "$pce_fast_syscard_return_follow_trace" == 1 ]]; then
        if [[ ! -s "$system_card_return_follow_trace" ]]; then
            printf '%s\n' 'FAIL: Mednafen did not produce the requested System Card return-follow trace' >&2
            exit 1
        fi
        system_card_return_follow_receipt=$(python3 "$script_dir/verify_theron_syscard_return_follow.py" \
            "$system_card_return_follow_trace" "$track02_source_path" "$system_card" \
            --bootstrap-follow "$system_card_bootstrap_follow_trace") || exit 1
        printf '%s\n' "$system_card_return_follow_receipt"
    fi
    system_card_branch_successor_rows=0
    if [[ "$pce_fast_syscard_branch_successor_trace" == 1 ]]; then
        if [[ ! -s "$system_card_branch_successor_trace" ]]; then
            printf '%s\n' 'FAIL: Mednafen did not produce the requested System Card branch-successor trace' >&2
            exit 1
        fi
        system_card_branch_successor_receipt=$(python3 \
            "$script_dir/verify_theron_syscard_branch_successor.py" \
            "$system_card_branch_successor_trace" "$system_card_decision_trace" \
            --capture-id "$capture_id") || exit 1
        printf '%s\n' "$system_card_branch_successor_receipt"
        system_card_branch_successor_rows=${system_card_branch_successor_receipt#*rows=}
        system_card_branch_successor_rows=${system_card_branch_successor_rows%% *}
    fi
    system_card_exchange_operand_rows=0
    if [[ "$pce_fast_syscard_exchange_operand_trace" == 1 ]]; then
        if [[ ! -s "$system_card_exchange_operand_trace" ]]; then
            printf '%s\n' 'FAIL: Mednafen did not produce the requested System Card exchange operand trace' >&2
            exit 1
        fi
        system_card_exchange_operand_receipt=$(python3 \
            "$script_dir/verify_theron_syscard_exchange_operands.py" \
            "$system_card_exchange_operand_trace" "$system_card_decision_trace" \
            "$system_card_branch_successor_trace" --capture-id "$capture_id") || exit 1
        printf '%s\n' "$system_card_exchange_operand_receipt"
        system_card_exchange_operand_rows=${system_card_exchange_operand_receipt#*operand_rows=}
        system_card_exchange_operand_rows=${system_card_exchange_operand_rows%% *}
    fi
    if ! system_card_bootstrap_launch_receipt=$(python3 \
        "$script_dir/verify_theron_jp_syscard_bootstrap_follow.py" \
        "$system_card_bootstrap_follow_trace" 2>&1); then
        case "$system_card_bootstrap_launch_receipt" in
            *'did not observe the $E11D BIOS carry branch'*|\
            *'$E11D only selected the authentic set-carry alternate route'*)
                printf 'BLOCKED: BIOS-to-$4000 launch branch was not observed (%s)\n' \
                    "${system_card_bootstrap_launch_receipt#FAIL: }"
                ;;
            *)
                printf '%s\n' "$system_card_bootstrap_launch_receipt" >&2
                exit 1
                ;;
        esac
    fi
    read -r system_card_bootstrap_follow_status_field system_card_bootstrap_follow_rows_field \
        system_card_target_follow_rows_field <<<"$system_card_bootstrap_follow_receipt"
    system_card_bootstrap_follow_status=${system_card_bootstrap_follow_status_field#status=}
    system_card_bootstrap_follow_rows=${system_card_bootstrap_follow_rows_field#bootstrap_rows=}
    system_card_target_follow_rows=${system_card_target_follow_rows_field#target_rows=}
elif [[ "$capture_mednafen_module" == pce_fast ]]; then
    system_card_code_follow_status=not_applicable_state_autoload
    system_card_bootstrap_follow_status=not_applicable_state_autoload
fi
if [[ "$pce_fast_indirect_jump_trace_enabled" == 1 ]]; then
    if [[ ! -s "$pce_fast_indirect_jump_trace" ]]; then
        printf '%s\n' 'FAIL: Mednafen did not produce the requested indexed indirect-jump trace' >&2
        exit 1
    fi
    pce_fast_indirect_jump_receipt=$(python3 "$script_dir/verify_theron_indirect_jump_trace.py" \
        "$pce_fast_indirect_jump_trace" "$system_card_code_follow_trace") || exit 1
    pce_fast_indirect_jump_trace_rows=${pce_fast_indirect_jump_receipt#PASS: rows=}
    pce_fast_indirect_jump_trace_rows=${pce_fast_indirect_jump_trace_rows%% *}
    pce_fast_indirect_jump_trace_status=verified
    if [[ ! -s "$pce_fast_indirect_jump_follow_trace" ]]; then
        printf '%s\n' 'FAIL: Mednafen did not produce the requested per-dispatch follow trace' >&2
        exit 1
    fi
    pce_fast_indirect_jump_follow_receipt=$(python3 "$script_dir/verify_theron_jp_indirect_jump_follow_trace.py" \
        "$pce_fast_indirect_jump_trace" "$system_card_code_follow_trace" \
        "$pce_fast_indirect_jump_follow_trace") || exit 1
    pce_fast_indirect_jump_follow_trace_rows=$(printf '%s\n' "$pce_fast_indirect_jump_follow_receipt" | awk -F= '/^rows=/{print $2}')
    pce_fast_indirect_jump_follow_trace_windows=$(printf '%s\n' "$pce_fast_indirect_jump_follow_receipt" | awk -F= '/^windows=/{print $2}')
    pce_fast_indirect_jump_follow_trace_open_windows=$(printf '%s\n' "$pce_fast_indirect_jump_follow_receipt" | awk -F= '/^open_windows=/{print $2}')
    pce_fast_indirect_jump_follow_trace_truncated_windows=$(printf '%s\n' "$pce_fast_indirect_jump_follow_receipt" | awk -F= '/^truncated_windows=/{print $2}')
    pce_fast_indirect_jump_follow_trace_status=verified
fi

if [[ ! -s "$trace" ]] || ! grep -Fqx 'source=mednafen-pce-instrumented' "$trace"; then
    printf '%s\n' 'FAIL: Mednafen did not produce a provenance-marked live trace' >&2
    exit 1
fi
if ! trace_files_are_line_delimited "$trace" "$cd_trace" "$adpcm_playback_trace" "$cdda_command_trace" "$memory_trace" "$input_trace" "$mouse_trace" "$main_ram_loader_trace" "$indirect_target_trace" "$d349_follow_trace" "$d334_follow_trace" "$d365_follow_trace" "$c852_runtime_window_trace" "$cd_ram_target_write_trace" "$cd_ram_writer_pc_trace" "$cd_data_port_read_trace" "$system_card_dispatch_trace" "$system_card_code_follow_trace" "$system_card_bootstrap_follow_trace" "$system_card_status_trace" "$system_card_callback_state_trace" "$system_card_decision_trace" "$system_card_io_ram_trace" "$profile_sram_manifest" "$main_ram_consumer_trace" ${system_card_branch_successor_trace:+"$system_card_branch_successor_trace"} ${pce_fast_code_ram_write_trace:+"$pce_fast_code_ram_write_trace"} ${pce_fast_main_ram_target_write_trace:+"$pce_fast_main_ram_target_write_trace"} ${pce_fast_tia_trace:+"$pce_fast_tia_trace"} ${pce_fast_indirect_jump_trace:+"$pce_fast_indirect_jump_trace"} ${pce_fast_indirect_jump_follow_trace:+"$pce_fast_indirect_jump_follow_trace"} "$pce_fast_a1b7_bmt_write_trace" "$pce_fast_a1a9_init_trace" ${pce_fast_c852_fetch_trace:+"$pce_fast_c852_fetch_trace"} ${pce_fast_skill_rank_trace_file:+"$pce_fast_skill_rank_trace_file"} "$pce_fast_pointer_ram_write_trace" "$pce_fast_movement_context_trace" "$main_ram_target_trace" "$ram_provenance_trace" "$record_watch_trace" "$spawn_consumer_trace" "$spawn_register_trace" "$rng_consumer_trace" "$rng_code_trace" "$rng_state_trace" "$rng_generator_context_trace" "$vdc_io_trace" "$command_ram_trace" "$command_consumer_trace" ${huc6280_23ad_trace:+"$huc6280_23ad_trace"}; then
    printf '%s\n' 'FAIL: Mednafen emitted a literal backslash-n in a trace record' >&2
    exit 1
fi
if [[ "$pce_fast_d365_follow_enabled" == 1 ]]; then
    if grep -Fq 'FIRESTAFF_THERON_PCE_FAST_D365_FOLLOW_TRACE_ERROR' "$stderr_file" ||
       [[ ! -s "$d365_follow_trace" ]] ||
       ! grep -Fqx 'source=mednafen-pce-fast-d365-follow-v1 event_sequence_source=TheronTraceCDSharedEventSequence instrumentation=FIRESTAFF_THERON_PCE_FAST_D365_FOLLOW_TRACE_V1' "$d365_follow_trace"; then
        printf '%s\n' 'FAIL: requested D365 follow trace is missing, malformed, or reported an instrumentation error' >&2
        exit 1
    fi
    if ! d365_follow_receipt=$(python3 "$script_dir/verify_theron_pce_fast_d365_follow_trace.py" \
        "$d365_follow_trace" "$main_ram_consumer_trace" 2>&1); then
        printf '%s\n' "$d365_follow_receipt" >&2
        printf '%s\n' 'FAIL: D365 comparison did not join its $20C9 operand read to the observed branch successor' >&2
        exit 1
    fi
    printf '%s\n' "$d365_follow_receipt"
fi
if [[ "$pce_fast_map_reader_context_verify" == 1 ]]; then
    if [[ ! -s "$pce_fast_movement_context_trace" ]]; then
        printf '%s\n' 'FAIL: requested map-reader consumer-context trace is missing or empty' >&2
        exit 1
    fi
    if ! map_reader_context_receipt=$(python3 \
        "$script_dir/verify_theron_map_reader_consumer_context.py" \
        "$pce_fast_movement_context_trace" "$track02_source_path" 2>&1); then
        printf '%s\n' "$map_reader_context_receipt" >&2
        exit 1
    fi
    printf '%s\n' "$map_reader_context_receipt"
fi
if [[ -n "$system_card_return_follow_trace" ]] &&
   ! trace_files_are_line_delimited "$system_card_return_follow_trace"; then
    printf '%s\n' 'FAIL: System Card return-follow trace contains a literal backslash-n' >&2
    exit 1
fi
if [[ -n "$system_card_branch_successor_trace" ]] &&
   ! trace_files_are_line_delimited "$system_card_branch_successor_trace"; then
    printf '%s\n' 'FAIL: System Card branch-successor trace contains a literal backslash-n' >&2
    exit 1
fi
if [[ -s "$c852_runtime_window_trace" ]] && ! awk -v capture_id="$capture_id" '
    NR == 1 {
        count = 0
        if (NF != 3 || $1 != "source=mednafen-pce-fast-theron-c852-runtime-window-v3" ||
            $2 != "event_sequence_source=TheronTraceCDSharedEventSequence" ||
            $3 != ("capture_id=" capture_id)) exit 1
        next
    }
    /^theron_c852_instruction / {
        if (NF != 22) exit 1
        if ($2 != "window=0" || $3 != ("step=" count)) exit 1
        if ($4 !~ /^event_sequence=[0-9]+$/ ||
            $5 !~ /^logical_pc=[0-9a-f][0-9a-f][0-9a-f][0-9a-f]$/ ||
            $6 !~ /^physical_pc=[0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f]$/) exit 1
        event_sequence = substr($4, 16) + 0
        if (have_event_sequence && event_sequence <= previous_event_sequence) exit 1
        previous_event_sequence = event_sequence
        have_event_sequence = 1
        count++
        next
    }
    /^theron_c852_window_end / {
        if (NF != 4 || $2 != "window=0" || $3 != "rows=129" || $4 != "status=complete" || count != 129 || ended) exit 1
        ended = 1
        next
    }
    { exit 1 }
    END { if (NR < 1) exit 1 }
' "$c852_runtime_window_trace"; then
    printf '%s\n' 'FAIL: PCE Fast $C852 runtime instruction window is malformed or incomplete' >&2
    exit 1
fi
if [[ -n "$huc6280_23ad_trace" ]]; then
    if [[ ! -s "$huc6280_23ad_trace" ]] ||
       ! grep -Fq 'format=firestaff-huc6280-23ad-raw-trace-v2' "$huc6280_23ad_trace" ||
       ! grep -Fq 'caller_signature fnv1a=699e8da1' "$huc6280_23ad_trace" ||
       ! grep -Fq 'call=BSR caller=' "$huc6280_23ad_trace" ||
       ! grep -Fq 'routine_fnv1a=3056f96c' "$huc6280_23ad_trace" ||
       ! grep -Fq 'kind=return_rts' "$huc6280_23ad_trace" ||
       ! grep -Fq 'kind=post_return_window_begin' "$huc6280_23ad_trace" ||
       ! grep -Fq 'shared_event_sequence=TheronTraceCDSharedEventSequence' "$huc6280_23ad_trace" ||
       grep -Fqx 'truncated=event_limit' "$huc6280_23ad_trace"; then
        printf 'FAIL: requested HuC6280 capture did not produce one complete bounded $23AD invocation: %s\n' \
            "$huc6280_23ad_trace" >&2
        exit 1
    fi
fi
if [[ -s "$indirect_target_trace" ]] && ! trace_files_are_line_delimited "$indirect_target_trace"; then
    printf '%s\n' 'FAIL: Mednafen emitted a literal backslash-n in the indirect-target trace' >&2
    exit 1
fi
if [[ "$capture_mednafen_module" == pce_fast && -s "$indirect_target_trace" ]] && ! awk '
    /^theron_3879_step .*logical_pc=(4f06|48a8) / {
        pc = ""
        if (match($0, /logical_pc=[0-9a-f]{4}/)) pc = substr($0, RSTART + 11, 4)
        if (pc == "") exit 1
        step[pc] = 1
    }
    /^theron_3879_runtime_window / {
        pc = ""
        if (match($0, /logical_pc=[0-9a-f]{4}/)) pc = substr($0, RSTART + 11, 4)
        if (pc != "4f06" && pc != "48a8") exit 1
        if ($0 !~ /physical_pc=[0-9a-f]{6} mpr2=[0-9a-f]{2} bytes=[0-9a-f]{26}$/) exit 1
        window[pc] = 1
    }
    END {
        for (pc in step) if (!window[pc]) exit 1
    }
' "$indirect_target_trace"; then
    printf '%s\n' 'FAIL: PCE Fast runtime code-window evidence is missing or malformed' >&2
    exit 1
fi
if [[ -s "$command_consumer_trace" ]] && ! awk '
    NR == 1 { if ($0 != "FIRESTAFF_THERON_COMMAND_CONSUMER_TRACE_V1") exit 1; next }
    NR == 2 { if ($0 != "source=mednafen-pce-instrumented-command-consumer") exit 1; next }
    /^command_consumer_read / {
        expected = "sequence=" (count + 0) " "
        if (index($0, expected) == 0 || $0 !~ /^command_consumer_read sequence=[0-9]+ logical_address=[0-9a-f]{4} physical_address=[0-9a-f]{6} value=[0-9a-f]{2} reader_pc=[0-9a-f]{4} reader_physical_pc=[0-9a-f]{6} a=[0-9a-f]{2} x=[0-9a-f]{2} y=[0-9a-f]{2} sp=[0-9a-f]{2} p=[0-9a-f]{2}$/) exit 1
        if ($0 !~ / logical_address=[23][0-9a-f][0-9a-f][0-9a-f] /) exit 1
        count++
        next
    }
    /^command_consumer_boundary / {
        if ($0 != "command_consumer_boundary sequence=" count) exit 1
        boundary = 1
        next
    }
    { exit 1 }
    END { if (NR < 4 || !count || count >= 65536 || !boundary || $0 != "command_consumer_boundary sequence=" count) exit 1 }
' "$command_consumer_trace"; then
    printf '%s\n' 'FAIL: command consumer trace is not one atomically bounded V1 read window' >&2
    exit 1
fi
if [[ -s "$rng_state_trace" ]] && ! awk '
    NR == 1 { if ($0 != "source=mednafen-pce-instrumented-rng-state-v2") exit 1; next }
    /^rng_state_boundary / {
        sequence = kind = pc = physical = caller = caller_physical = b9 = ba = ""
        for (i = 1; i <= NF; i++) {
            if ($i ~ /^sequence=/) sequence = substr($i, 10) + 0
            if ($i ~ /^kind=/) kind = substr($i, 6)
            if ($i ~ /^pc=/) pc = substr($i, 4)
            if ($i ~ /^physical_pc=/) physical = substr($i, 13)
            if ($i ~ /^caller_pc=/) caller = substr($i, 11)
            if ($i ~ /^caller_physical_pc=/) caller_physical = substr($i, 20)
            if ($i ~ /^r28b9=/) b9 = substr($i, 7)
            if ($i ~ /^r28ba=/) ba = substr($i, 7)
        }
        if (sequence != expected_sequence || caller == "" ||
            caller_physical == "") exit 1
        if (!pending) {
            if (kind != "entry" || pc != "4667" || physical != "000d0667") exit 1
            if (have_previous && (b9 != previous_b9 || ba != previous_ba)) exit 1
            entry_caller = caller
            pending = 1
        } else {
            if (kind != "return" || pc != "467e" || physical != "000d067e" || caller != entry_caller) exit 1
            previous_b9 = b9
            previous_ba = ba
            have_previous = 1
            pending = 0
            expected_sequence++
        }
        next
    }
    { exit 1 }
    END { if (NR < 3 || pending || expected_sequence == 0) exit 1 }
' "$rng_state_trace"; then
    printf '%s\n' 'FAIL: RNG state trace is not a contiguous entry/return sequence' >&2
    exit 1
fi
if [[ "$capture_mednafen_module" == pce ]]; then
    require_snapshot_size "$vram_snapshot" 65536 'VDC VRAM' || exit 1
    require_snapshot_size "$vce_snapshot" 1024 'VCE palette RAM' || exit 1
    require_snapshot_size "$vdc_sat_snapshot" 512 'VDC sprite attribute table' || exit 1
    require_snapshot_size "$main_ram_snapshot" 8192 'PCE main RAM' || exit 1
    require_snapshot_size "$bram_snapshot" 2048 'PCE backup RAM' || exit 1
else
    require_snapshot_size "$pce_fast_main_ram_snapshot" 8192 'PCE Fast main RAM' || exit 1
    require_snapshot_size "$pce_fast_vram_snapshot" 65536 'PCE Fast VDC VRAM' || exit 1
    require_snapshot_size "$pce_fast_vce_snapshot" 1024 'PCE Fast VCE palette RAM' || exit 1
    require_snapshot_size "$pce_fast_vdc_sat_snapshot" 512 'PCE Fast VDC sprite attribute table' || exit 1
    if [[ ! -s "$pce_fast_vdc_state_snapshot" ]] ||
       ! grep -Fqx 'FIRESTAFF_THERON_PCE_FAST_VDC_STATE_V1' "$pce_fast_vdc_state_snapshot" ||
       ! grep -Fqx 'boundary=CloseGame-before-Cleanup' "$pce_fast_vdc_state_snapshot" ||
       ! grep -Fqx 'chips=1' "$pce_fast_vdc_state_snapshot" ||
       ! grep -Eq '^vce_cr=[0-9a-f]{2} dot_clock=[0-9a-f]{2} ctaddress=[0-9a-f]{3}$' "$pce_fast_vdc_state_snapshot" ||
       ! grep -Eq '^vdc=0 bxr=[0-9a-f]{4} byr=[0-9a-f]{4} mwr=[0-9a-f]{4} hsr=[0-9a-f]{4} hdr=[0-9a-f]{4} vsr=[0-9a-f]{4} vdr=[0-9a-f]{4} vcr=[0-9a-f]{4} cr=[0-9a-f]{4}$' "$pce_fast_vdc_state_snapshot"; then
        printf 'BLOCKED: PCE Fast capture lacks the close-time HuC6270 register snapshot (exit=%s)\n' "$status"
        exit 1
    fi
    pce_fast_vram_sha256=$(sha256_file "$pce_fast_vram_snapshot") || {
        printf '%s\n' 'FAIL: could not hash the PCE Fast VDC VRAM snapshot' >&2
        exit 1
    }
    pce_fast_vce_sha256=$(sha256_file "$pce_fast_vce_snapshot") || {
        printf '%s\n' 'FAIL: could not hash the PCE Fast VCE snapshot' >&2
        exit 1
    }
    pce_fast_sat_sha256=$(sha256_file "$pce_fast_vdc_sat_snapshot") || {
        printf '%s\n' 'FAIL: could not hash the PCE Fast VDC SAT snapshot' >&2
        exit 1
    }
    pce_fast_vdc_state_sha256=$(sha256_file "$pce_fast_vdc_state_snapshot") || {
        printf '%s\n' 'FAIL: could not hash the PCE Fast VDC state snapshot' >&2
        exit 1
    }
    if [[ -n "$pce_fast_frame_snapshot_frame" ]]; then
        require_snapshot_size "$pce_fast_frame_snapshot_prefix.vram" 65536 'exact-frame PCE Fast VDC VRAM' || exit 1
        require_snapshot_size "$pce_fast_frame_snapshot_prefix.vce" 1024 'exact-frame PCE Fast VCE palette RAM' || exit 1
        require_snapshot_size "$pce_fast_frame_snapshot_prefix.sat" 512 'exact-frame PCE Fast VDC SAT' || exit 1
        if [[ ! -s "$pce_fast_frame_snapshot_prefix.vdc-state" ||
              ! -s "$pce_fast_frame_snapshot_prefix.receipt" ]] ||
           ! grep -Fqx 'FIRESTAFF_THERON_VDC_STATE_V1' "$pce_fast_frame_snapshot_prefix.vdc-state" ||
           ! grep -Eq '^vdc=0 bxr=[0-9a-f]{4} byr=[0-9a-f]{4} mwr=[0-9a-f]{4} hsr=[0-9a-f]{4} hdr=[0-9a-f]{4} vsr=[0-9a-f]{4} vdr=[0-9a-f]{4} vcr=[0-9a-f]{4} cr=[0-9a-f]{4}$' "$pce_fast_frame_snapshot_prefix.vdc-state" ||
           ! grep -Fqx 'FIRESTAFF_THERON_PCE_FAST_VDC_FRAME_RECEIPT_V1' "$pce_fast_frame_snapshot_prefix.receipt" ||
           ! grep -Fqx 'capture_boundary=after_VDC_RunFrame' "$pce_fast_frame_snapshot_prefix.receipt" ||
           ! grep -Fqx "rendered_frame=$pce_fast_frame_snapshot_frame" "$pce_fast_frame_snapshot_prefix.receipt" ||
           ! grep -Fqx "input_script_frame=$pce_fast_frame_snapshot_frame" "$pce_fast_frame_snapshot_prefix.receipt" ||
           ! grep -Eq '^event_sequence=[1-9][0-9]*$' "$pce_fast_frame_snapshot_prefix.receipt" ||
           ! grep -Eq '^cpu_timestamp=[1-9][0-9]*$' "$pce_fast_frame_snapshot_prefix.receipt" ||
           ! grep -Fqx 'vdc_chips=1' "$pce_fast_frame_snapshot_prefix.receipt"; then
            printf '%s\n' 'BLOCKED: requested PCE Fast exact-frame snapshot is missing or not aligned to the input timeline' >&2
            exit 1
        fi
        surface_width=$(sed -n 's/^surface_width=//p' "$pce_fast_frame_snapshot_prefix.receipt")
        surface_height=$(sed -n 's/^surface_height=//p' "$pce_fast_frame_snapshot_prefix.receipt")
        surface_pitch=$(sed -n 's/^surface_pitchinpix=//p' "$pce_fast_frame_snapshot_prefix.receipt")
        surface_opp=$(sed -n 's/^surface_opp=//p' "$pce_fast_frame_snapshot_prefix.receipt")
        if [[ ! "$surface_width" =~ ^[1-9][0-9]{0,4}$ ||
              ! "$surface_height" =~ ^[1-9][0-9]{0,4}$ ||
              ! "$surface_pitch" =~ ^[1-9][0-9]{0,4}$ ||
              ! "$surface_opp" =~ ^(1|2|4)$ ]] ||
           (( surface_width > 8192 || surface_height > 8192 ||
              surface_pitch < surface_width )); then
            printf '%s\n' 'BLOCKED: exact-frame surface geometry or pixel format is invalid' >&2
            exit 1
        fi
        require_snapshot_size "$pce_fast_frame_snapshot_prefix.surface" \
            "$((surface_width * surface_height * surface_opp))" \
            'exact-frame PCE Fast rendered surface' || exit 1
        pce_fast_frame_snapshot_receipt_sha256=$(sha256_file "$pce_fast_frame_snapshot_prefix.receipt") || {
            printf '%s\n' 'FAIL: could not hash the exact-frame VDC receipt' >&2
            exit 1
        }
        pce_fast_frame_vram_sha256=$(sha256_file "$pce_fast_frame_snapshot_prefix.vram") || exit 1
        pce_fast_frame_vce_sha256=$(sha256_file "$pce_fast_frame_snapshot_prefix.vce") || exit 1
        pce_fast_frame_sat_sha256=$(sha256_file "$pce_fast_frame_snapshot_prefix.sat") || exit 1
        pce_fast_frame_state_sha256=$(sha256_file "$pce_fast_frame_snapshot_prefix.vdc-state") || exit 1
        pce_fast_frame_surface_sha256=$(sha256_file "$pce_fast_frame_snapshot_prefix.surface") || exit 1
    fi
    if [[ -e "$main_ram_snapshot" || -e "$bram_snapshot" ]]; then
        printf '%s\n' 'FAIL: PCE Fast capture must not mislabel PCE-only RAM snapshots' >&2
        exit 1
    fi
    pce_fast_vram_commit_trace_count=unavailable
    pce_fast_vram_commit_trace_sha256=unavailable
    if [[ "$capture_pce_fast_vram_commit_trace" == 1 ]]; then
        if [[ ! -s "$pce_fast_vram_commit_trace" ]] ||
           ! awk -v limit="$pce_fast_vram_commit_trace_limit" \
               -v filtered_prefix="$pce_fast_vram_commit_start_at_track02" \
               -v input_prefix="$(printf '%s' "$pce_fast_vram_commit_start_at_input" | tr '[:upper:]' '[:lower:]')" '
               function is_hex(value, length_expected) {
                   return length(value) == length_expected && value !~ /[^0-9a-f]/
               }
               function hex_value(value, result, position, digit) {
                   result = 0
                   for (position = 1; position <= length(value); position++) {
                       digit = index("0123456789abcdef", substr(value, position, 1)) - 1
                       result = result * 16 + digit
                   }
                   return result
               }
               NR == 1 {
                   expected_version = input_prefix != "" ? "FIRESTAFF_THERON_PCE_FAST_VRAM_COMMIT_TRACE_V5" : filtered_prefix == 1 ? "FIRESTAFF_THERON_PCE_FAST_VRAM_COMMIT_TRACE_V4" : "FIRESTAFF_THERON_PCE_FAST_VRAM_COMMIT_TRACE_V3"
                   if ($0 != expected_version) exit 1
                   next
               }
               NR == 2 { if ($0 != "source=mednafen-1.32.1-pce-fast-vdc-vwr-commit-mpr-code-window") exit 1; next }
               NR == 3 {
                   expected_scope = input_prefix != "" ? "scope=cpu-port-vwr-commits-only;dma-writes-excluded;prefix=omitted-until-controller-read-pc-raw-match" : filtered_prefix == 1 ? "scope=cpu-port-vwr-commits-only;dma-writes-excluded;prefix=omitted-until-first-source-valid-track02-read" : "scope=cpu-port-vwr-commits-only;dma-writes-excluded"
                   if ($0 != expected_scope) exit 1
                   next
               }
               /^vram_commit / {
                   if (NF != 15 || $1 != "vram_commit") exit 1
                   split($2, sequence_field, "=")
                   split($3, chip_field, "=")
                   split($4, display_counter_field, "=")
                   split($5, logical_pc_field, "=")
                   split($6, physical_pc_field, "=")
                   split($7, mpr_slot_field, "=")
                   split($8, mpr_bank_field, "=")
                   split($9, code_mpr_banks_field, "=")
                   split($10, code_bytes_field, "=")
                   split($11, address_field, "=")
                   split($12, value_field, "=")
                   split($13, low_field, "=")
                   split($14, high_field, "=")
                   split($15, event_sequence_field, "=")
                   if (sequence_field[1] != "sequence" || sequence_field[2] != count ||
                       chip_field[1] != "chip" || chip_field[2] != 0 ||
                       display_counter_field[1] != "display_counter" || display_counter_field[2] !~ /^[0-9]+$/ ||
                       logical_pc_field[1] != "logical_pc" || !is_hex(logical_pc_field[2], 4) ||
                       physical_pc_field[1] != "physical_pc" || !is_hex(physical_pc_field[2], 6) ||
                       mpr_slot_field[1] != "mpr_slot" || mpr_slot_field[2] !~ /^[0-7]$/ ||
                       mpr_bank_field[1] != "mpr_bank" || !is_hex(mpr_bank_field[2], 2) ||
                       code_mpr_banks_field[1] != "code_mpr_banks" || !is_hex(code_mpr_banks_field[2], 16) ||
                       code_bytes_field[1] != "code_bytes" || !is_hex(code_bytes_field[2], 16) ||
                       address_field[1] != "address" || !is_hex(address_field[2], 4) ||
                       value_field[1] != "value" || !is_hex(value_field[2], 4) ||
                       low_field[1] != "low" || low_field[2] != substr(value_field[2], 3, 2) ||
                       high_field[1] != "high" || high_field[2] != substr(value_field[2], 1, 2) ||
                       event_sequence_field[1] != "event_sequence" || event_sequence_field[2] !~ /^[0-9]+$/) exit 1
                   if (count > 0 && event_sequence_field[2] <= previous_event_sequence) exit 1
                   previous_event_sequence = event_sequence_field[2]
                   logical_pc_value = hex_value(logical_pc_field[2])
                   mpr_bank_value = hex_value(mpr_bank_field[2])
                   if (mpr_slot_field[2] != int(logical_pc_value / 8192) ||
                       physical_pc_field[2] != sprintf("%06x", (mpr_bank_value * 8192) + (logical_pc_value % 8192))) exit 1
                   count++
                   if (count > limit) exit 1
                   next
               }
               { exit 1 }
               END { if (NR < 4 || count == 0 || count > limit) exit 1 }
           ' "$pce_fast_vram_commit_trace"; then
            printf '%s\n' 'BLOCKED: PCE Fast capture lacks a valid bounded VRAM word-commit trace' >&2
            exit 1
        else
            pce_fast_vram_commit_trace_count=$(awk -v limit="$pce_fast_vram_commit_trace_limit" '
                /^vram_commit / { count++ }
                END { if (count <= limit) print count; else exit 1 }
            ' "$pce_fast_vram_commit_trace") || exit 1
            pce_fast_vram_commit_trace_sha256=$(sha256_file "$pce_fast_vram_commit_trace") || {
                printf '%s\n' 'FAIL: could not hash the PCE Fast VRAM commit trace' >&2
                exit 1
            }
        fi
    elif [[ -e "$pce_fast_vram_commit_trace" || -L "$pce_fast_vram_commit_trace" ]]; then
        printf '%s\n' 'FAIL: PCE Fast capture emitted an unrequested VRAM commit trace' >&2
        exit 1
    fi
fi
if [[ "$capture_mednafen_module" == pce_fast ]]; then
    pce_fast_source_graphics_event_order_status=not_requested
    pce_fast_source_graphics_event_order_count=unavailable
    pce_fast_source_graphics_event_order_sha256=unavailable
    if [[ "$capture_pce_fast_vram_commit_trace" == 1 ]]; then
        pce_fast_source_graphics_event_order_status=unavailable_missing_cd_stream
    fi
    pce_fast_vce_write_trace_count=unavailable
    pce_fast_vce_write_trace_sha256=unavailable
    pce_fast_vce_write_trace_status=not_requested
    if [[ "$capture_pce_fast_vram_commit_trace" == 1 ]]; then
        pce_fast_vce_write_trace_status=unavailable_no_color_writes
        if [[ -s "$pce_fast_vce_write_trace" ]] &&
           awk -v limit="$pce_fast_vce_write_trace_limit" '
               function is_hex(value, expected) { return length(value) == expected && value !~ /[^0-9a-f]/ }
               function hex_value(value, result, position, digit) {
                   result = 0
                   for (position = 1; position <= length(value); position++) {
                       digit = index("0123456789abcdef", substr(value, position, 1)) - 1
                       result = result * 16 + digit
                   }
                   return result
               }
               NR == 1 { if ($0 != "FIRESTAFF_THERON_PCE_FAST_VCE_WRITE_TRACE_V1") exit 1; next }
               NR == 2 { if ($0 != "source=mednafen-1.32.1-pce-fast-vdc-vce-write") exit 1; next }
               NR == 3 { if ($0 != "scope=color-table-data-writes-only;address-port-writes-excluded") exit 1; next }
               /^vce_write / {
                   if (NF != 12) exit 1
                   split($2, seq, "="); split($3, event, "="); split($4, reg, "=")
                   split($5, address, "="); split($6, input, "="); split($7, old, "=")
                   split($8, value, "="); split($9, logical, "="); split($10, physical, "=")
                   split($11, slot, "="); split($12, bank, "=")
                   if (seq[1] != "sequence" || seq[2] != count || event[1] != "event_sequence" || event[2] !~ /^[0-9]+$/ ||
                       (count > 0 && event[2] <= previous) || reg[1] != "reg" || reg[2] !~ /^(4|5)$/ ||
                       address[1] != "address" || !is_hex(address[2], 3) || hex_value(address[2]) > 511 ||
                       input[1] != "input" || !is_hex(input[2], 2) || old[1] != "old" || !is_hex(old[2], 3) ||
                       value[1] != "value" || !is_hex(value[2], 3) || logical[1] != "logical_pc" || !is_hex(logical[2], 4) ||
                       physical[1] != "physical_pc" || !is_hex(physical[2], 6) || slot[1] != "mpr_slot" || slot[2] !~ /^[0-7]$/ ||
                       bank[1] != "mpr_bank" || !is_hex(bank[2], 2) || slot[2] != int(hex_value(logical[2]) / 8192) ||
                       physical[2] != sprintf("%06x", hex_value(bank[2]) * 8192 + hex_value(logical[2]) % 8192)) exit 1
                   old_color = hex_value(old[2]); input_byte = hex_value(input[2])
                   if (reg[2] == 4) {
                       expected_color = int(old_color / 256) * 256 + input_byte
                   } else {
                       expected_color = old_color % 256 + (input_byte % 2) * 256
                   }
                   if (hex_value(value[2]) != expected_color) exit 1
                   previous = event[2]; count++; if (count > limit) exit 1; next
               }
               { exit 1 }
               END { if (NR < 4 || count == 0 || count > limit) exit 1 }
           ' "$pce_fast_vce_write_trace"; then
            pce_fast_vce_write_trace_count=$(awk '/^vce_write / { count++ } END { print count }' "$pce_fast_vce_write_trace") || exit 1
            pce_fast_vce_write_trace_sha256=$(sha256_file "$pce_fast_vce_write_trace") || exit 1
            pce_fast_vce_write_trace_status=captured
        elif [[ -e "$pce_fast_vce_write_trace" || -L "$pce_fast_vce_write_trace" ]]; then
            printf '%s\n' 'BLOCKED: PCE Fast VCE write trace failed schema validation' >&2
            exit 1
        fi
    elif [[ -e "$pce_fast_vce_write_trace" || -L "$pce_fast_vce_write_trace" ]]; then
        printf '%s\n' 'FAIL: PCE Fast capture emitted an unrequested VCE write trace' >&2
        exit 1
    fi
    if [[ "$capture_pce_fast_vram_commit_trace" == 1 &&
          -s "$cd_data_port_read_trace" && -s "$cd_ram_target_write_trace" ]]; then
        merge_source_graphics_args=(
            --cd-data-port "$cd_data_port_read_trace" \
            --cd-data-port-limit "$cd_data_read_trace_limit" \
            --cd-ram-target "$cd_ram_target_write_trace" \
            --cd-ram-target-limit "$cd_ram_target_write_trace_limit" \
            --vram-commit "$pce_fast_vram_commit_trace" \
            --vram-commit-limit "$pce_fast_vram_commit_trace_limit" \
        )
        if [[ "$pce_fast_vce_write_trace_status" == captured ]]; then
            merge_source_graphics_args+=(
                --vce-write "$pce_fast_vce_write_trace"
                --vce-write-limit "$pce_fast_vce_write_trace_limit"
            )
        fi
        if [[ -n "$huc6280_23ad_trace" ]]; then
            merge_source_graphics_args+=(
                --huc6280-23ad "$huc6280_23ad_trace"
                --huc6280-23ad-limit 2000000
            )
        fi
        merge_source_graphics_args+=(
            --exact-source-lba "${cd_exact_source_lba:-none}"
            --output "$pce_fast_source_graphics_event_order"
        )
        python3 "$script_dir/merge_theron_pce_fast_source_graphics_events.py" \
            "${merge_source_graphics_args[@]}" || exit 1
        if ! trace_files_are_line_delimited "$pce_fast_source_graphics_event_order"; then
            printf '%s\n' 'FAIL: merged source-to-VRAM event order is not line-delimited' >&2
            exit 1
        fi
        pce_fast_source_graphics_event_order_count=$(awk 'END { if (NR > 0) print NR - 1; else print 0 }' \
            "$pce_fast_source_graphics_event_order")
        pce_fast_source_graphics_event_order_sha256=$(sha256_file \
            "$pce_fast_source_graphics_event_order") || {
            printf '%s\n' 'FAIL: could not hash merged source-to-VRAM event order' >&2
            exit 1
        }
        if grep -Fq '"completeness":"possible_truncation_at_event_limit"' \
            "$pce_fast_source_graphics_event_order"; then
            pce_fast_source_graphics_event_order_status=merged_limit_reached
        else
            pce_fast_source_graphics_event_order_status=merged
        fi
    elif [[ -e "$pce_fast_source_graphics_event_order" || -L "$pce_fast_source_graphics_event_order" ]]; then
        printf '%s\n' 'FAIL: capture emitted an unrequested source-to-VRAM event-order trace' >&2
        exit 1
    fi
fi
if [[ -s "$command_ram_trace" ]]; then
    if ! awk '
        NR == 1 { if ($0 != "FIRESTAFF_THERON_COMMAND_RAM_TRACE_V1") exit 1; next }
        NR == 2 { if ($0 != "source=mednafen-pce-instrumented-command-ram") exit 1; next }
        /^input_buffer_write / {
            expected = "sequence=" (input_seen + 0) " "
            if (index($0, expected) == 0 || $0 !~ /^input_buffer_write sequence=[0-9]+ logical_address=28b[89] value=[0-9a-f][0-9a-f] writer_pc=[0-9a-f][0-9a-f][0-9a-f][0-9a-f] writer_physical_pc=[0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f]$/) exit 1
            input_seen++
            next
        }
        /^command_ram_write / {
            expected = "sequence=" (command_count + 0) " "
            if (index($0, expected) == 0 || $0 !~ /^command_ram_write sequence=[0-9]+ logical_address=[0-9a-f][0-9a-f][0-9a-f][0-9a-f] physical_address=[0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f] value=[0-9a-f][0-9a-f] writer_pc=[0-9a-f][0-9a-f][0-9a-f][0-9a-f] writer_physical_pc=[0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f]$/) exit 1
            command_seen = 1
            command_count++
            next
        }
        /^command_ram_boundary / {
            if ($0 != "command_ram_boundary sequence=65536" || command_count != 65536) exit 1
            boundary_seen = 1
            next
        }
        { exit 1 }
        END {
            if (NR < 3 || !input_seen) exit 1
            if (command_seen &&
                (command_count != 65536 || !boundary_seen ||
                 $0 != "command_ram_boundary sequence=65536")) exit 1
            if (!command_seen && boundary_seen) exit 1
        }
    ' "$command_ram_trace"; then
        printf '%s\n' 'FAIL: command RAM trace is not one atomically bounded V1 command window' >&2
        exit 1
    fi
    if grep -Fq 'command_ram_write sequence=0 ' "$command_ram_trace"; then
        require_snapshot_size "$command_code_snapshot" 65536 'command code bank' || exit 1
        require_snapshot_size "$command_ram_before_snapshot" 8192 'command-before PCE main RAM' || exit 1
        require_snapshot_size "$command_ram_after_snapshot" 8192 'command-after PCE main RAM' || exit 1
    elif [[ -e "$command_code_snapshot" || -e "$command_ram_before_snapshot" ||
            -e "$command_ram_after_snapshot" ]]; then
        printf '%s\n' 'FAIL: input-only control emitted command snapshot sidecars' >&2
        exit 1
    fi
fi
if [[ "$capture_mednafen_module" == pce ]]; then
    if [[ ! -s "$vdc_state_snapshot" ]] ||
       ! grep -Fqx 'FIRESTAFF_THERON_VDC_STATE_V1' "$vdc_state_snapshot" ||
       ! grep -Eq '^vdc=0 bxr=[0-9a-f]{4} byr=[0-9a-f]{4} mwr=[0-9a-f]{4} hsr=[0-9a-f]{4} hdr=[0-9a-f]{4} vsr=[0-9a-f]{4} vdr=[0-9a-f]{4} vcr=[0-9a-f]{4} cr=[0-9a-f]{4}$' "$vdc_state_snapshot"; then
        printf 'BLOCKED: PCE capture lacks the same-instant HuC6270 register snapshot (exit=%s)\n' "$status"
        exit 1
    fi
    if [[ ! -s "$vdc_io_trace" ]] ||
       ! grep -Fqx 'FIRESTAFF_THERON_VDC_IO_TRACE_V1' "$vdc_io_trace" ||
       ! grep -Eq "^vdc_snapshot_boundary sequence=${vdc_io_trace_limit} timestamp=[0-9]+$" "$vdc_io_trace"; then
        printf '%s\n' 'FAIL: PCE capture did not produce an atomically bounded VDC I/O/snapshot trace' >&2
        exit 1
    fi
elif [[ -e "$vram_snapshot" || -e "$vce_snapshot" ||
        -e "$vdc_state_snapshot" || -e "$vdc_sat_snapshot" ||
        -e "$vdc_io_trace" ]]; then
    printf '%s\n' 'FAIL: PCE Fast capture must not emit PCE-only VDC snapshots or traces' >&2
    exit 1
fi
# The loader receipt is separate from the later dynamic game-data handoff.
# Absence is expected for captures that do not reach this exact stage.
if ! "$script_dir/verify_theron_stage2_system_card_call_trace.sh" "$trace" >"$stage2_system_card_receipt" 2>/dev/null; then
    rm -f "$stage2_system_card_receipt"
fi
transition_input_count=$(trace_count '^pce_input_(read|write) ' "$input_trace")
transition_host_key_count=$(trace_count '^host_key_event ' "$input_trace")
transition_host_sdl_event_count=$(trace_count '^host_sdl_event ' "$input_trace")
transition_host_window_event_count=$(trace_count '^host_window_event ' "$input_trace")
transition_host_focus_state_count=$(trace_count '^host_focus_state ' "$input_trace")
transition_input_grab_chord_count=$(trace_count '^host_input_grab_chord ' "$input_trace")
transition_host_sdl_event_types=$(trace_event_types "$input_trace")
transition_irq_count=$(trace_count '^pce_cd_irq cpu_pc=' "$cd_trace")
# The low-PC register-read counter is retained as a diagnostic, but it is not
# a valid ownership test: the retail CD path may reach the FIFO through a
# banked HuC6280 routine outside that narrow address expression.  The
# authenticated ownership boundary is instead a byte-exact CD/FIFO -> RAM
# origin receipt.  See docs/source-lock/theron-disassembly/theron-runtime-spawn-capture.md
# and docs/source-lock/theron-fifo-origin-capture-2026-08-06.md.  This admits
# transport only; the RNG/AI/T700/T900 consumers remain fail-closed elsewhere.
transition_non_system_card_count=$(trace_count '^pce_cd_register_read cpu_pc=[0-9a-b][0-9a-f]{3} ' "$cd_trace")
transition_sector_count=$(trace_count '^cd_interface_raw_sector_read ' "$cd_trace")
transition_scsi_read_command_count=$(trace_count '^scsi_read_command ' "$cd_trace")
transition_scsi_sector_binding_count=$(trace_count '^scsi_read_sector_binding ' "$cd_trace")
transition_cdda_command_count=$(trace_count '^pce_cdda_command ' "$cdda_command_trace")
transition_data_destination_count=$(trace_count '^pce_cd_data_destination_candidate ' "$cd_trace")
transition_adpcm_fifo_read_count=$(trace_count '^pce_cd_fifo_read transport=adpcm ' "$cd_trace")
transition_adpcm_ram_write_count=$(trace_count '^pce_cd_adpcm_ram_write ' "$cd_trace")
transition_adpcm_ram_read_prepare_count=$(trace_count '^pce_cd_adpcm_ram_read_prepare ' "$cd_trace")
transition_adpcm_cpu_read_count=$(trace_count '^pce_cd_adpcm_cpu_read ' "$cd_trace")
transition_origin_ram_receipt_count=$(trace_count '^pce_cd_origin_ram_receipt ' "$cd_trace")
transition_authenticated_cd_ram_count=$(trace_count '^pce_cd_(origin_ram_receipt|fifo_origin_ram_receipt|origin_main_ram_receipt|fifo_origin_main_ram_receipt) ' "$cd_trace")
transition_cd_ram_target_write_count=$(trace_count '^cd_ram_target_write ' "$cd_ram_target_write_trace")
transition_cd_ram_writer_pc_write_count=$(trace_count '^cd_ram_writer_pc_write ' "$cd_ram_writer_pc_trace")
transition_cd_data_port_read_count=$(trace_count '^cd_data_port_read ' "$cd_data_port_read_trace")
transition_cd_data_port_source_bound_count=$(trace_count '^cd_data_port_read .* source_valid=1 ' "$cd_data_port_read_trace")
transition_cd_data_port_source_unbound_count=$(trace_count '^cd_data_port_read .* source_valid=0 ' "$cd_data_port_read_trace")
transition_game_main_ram_e009_count=$(trace_count '^game_main_ram_e009_dispatch ' "$trace")
transition_main_ram_loader_tii_count=$(trace_count '^main_ram_loader_block_transfer .*operation=tii ' "$main_ram_loader_trace")
transition_continuation_tii_count=$(trace_count '^main_ram_loader_block_transfer .*operation=tii source=3c80 ' "$main_ram_loader_trace")
transition_main_ram_loader_rts_count=$(trace_count '^main_ram_loader_rts ' "$main_ram_loader_trace")
transition_main_ram_loader_post_rts_count=$(trace_count '^main_ram_loader_post_rts ' "$main_ram_loader_trace")
transition_main_ram_loader_call_entry_count=$(trace_count '^main_ram_loader_call_entry ' "$main_ram_loader_trace")
transition_main_ram_loader_entry_next_count=$(trace_count '^main_ram_loader_entry_next ' "$main_ram_loader_trace")
transition_main_ram_loader_entry_successor_next_count=$(trace_count '^main_ram_loader_entry_successor_next ' "$main_ram_loader_trace")
transition_main_ram_loader_bra_count=$(trace_count '^main_ram_loader_bra ' "$main_ram_loader_trace")
transition_main_ram_loader_bra_target_count=$(trace_count '^main_ram_loader_bra_target ' "$main_ram_loader_trace")
transition_main_ram_loader_bra_target_jsr_count=$(trace_count '^main_ram_loader_bra_target_jsr ' "$main_ram_loader_trace")
transition_main_ram_loader_e009_dispatch_count=$(trace_count '^main_ram_loader_e009_dispatch ' "$main_ram_loader_trace")
transition_main_ram_e009_enter_count=$(trace_count '^main_ram_e009_enter ' "$cd_trace")
transition_main_ram_e009_data_read_count=$(trace_count '^main_ram_e009_data_read ' "$cd_trace")
transition_main_ram_e009_return_count=$(trace_count '^main_ram_e009_return ' "$cd_trace")
transition_main_ram_e009_register_write_count=$(trace_count '^main_ram_e009_register_write ' "$cd_trace")
transition_main_ram_consumer_read_count=$(trace_count '^main_ram_consumer_read ' "$main_ram_consumer_trace")
transition_main_ram_consumer_default_read_count=$(trace_count '^main_ram_consumer_read .*sample_class=main_ram ' "$main_ram_consumer_trace")
transition_main_ram_consumer_target_range_read_count=$(trace_count '^main_ram_consumer_read .*sample_class=target_range ' "$main_ram_consumer_trace")
transition_main_ram_consumer_truncated_count=$(trace_count '^main_ram_consumer_truncated=' "$main_ram_consumer_trace")
transition_main_ram_consumer_default_truncated_count=$(trace_count '^main_ram_consumer_truncated=main_ram_sample_limit ' "$main_ram_consumer_trace")
transition_main_ram_consumer_target_range_truncated_count=$(trace_count '^main_ram_consumer_truncated=target_range_sample_limit ' "$main_ram_consumer_trace")
transition_pce_fast_code_ram_write_count=$(trace_count '^pce_fast_code_ram_write ' "$pce_fast_code_ram_write_trace")
transition_pce_fast_main_ram_target_write_count=$(trace_count '^main_ram_target_write ' "$pce_fast_main_ram_target_write_trace")
transition_pce_fast_main_ram_target_write_truncated_count=$(trace_count '^main_ram_target_write_truncated=' "$pce_fast_main_ram_target_write_trace")
transition_main_ram_target_read_count=$(trace_count '^main_ram_target_read ' "$main_ram_target_trace")
transition_main_ram_target_write_count=$(trace_count '^main_ram_target_write ' "$main_ram_target_trace")
transition_ram_provenance_seed_count=$(trace_count '^theron_ram_provenance_seed ' "$ram_provenance_trace")
transition_ram_provenance_copy_count=$(trace_count '^theron_ram_provenance_copy ' "$ram_provenance_trace")
transition_ram_provenance_direct_count=$(trace_count '^theron_ram_provenance_direct ' "$ram_provenance_trace")
transition_spawn_consumer_read_count=$(trace_count '^spawn_consumer_read ' "$spawn_consumer_trace")
transition_spawn_register_sample_count=$(trace_count '^spawn_consumer_registers ' "$spawn_register_trace")
# THQUEST.ASM LB0E5 is a regular-spawn entry only when A is one of the four
# source-defined categories. The same logical address occurs in other bank
# overlays; retain their count as diagnostic address hits but never publish
# them as spawn samples.
transition_spawn_entry_b0e5_address_count=$(trace_count '^spawn_consumer_registers .* pc=b0e5 ' "$spawn_register_trace")
transition_spawn_entry_b0e5_count=$(perl -ne 'if (/^spawn_consumer_registers .* pc=b0e5 .* a=([0-9a-fA-F]+)/ && hex($1) <= 3) { $count++ } END { print $count || 0 }' "$spawn_register_trace" 2>/dev/null || printf '0')
transition_spawn_preconsumer_4644_count=$(trace_count '^spawn_consumer_registers .*preconsumer_4644=1' "$spawn_register_trace")
transition_spawn_helper_4667_count=$(trace_count '^spawn_consumer_registers .*helper_4667=1' "$spawn_register_trace")
transition_spawn_helper_4667_special_count=$(perl -ne 'if (/^spawn_consumer_registers .*helper_4667=1/ && / b3=([0-9a-fA-F]+)/ && ((hex($1) & 7) == 4)) { $count++ } END { print $count || 0 }' "$spawn_register_trace" 2>/dev/null || printf '0')
transition_rng_consumer_sample_count=$(trace_count '^rng_consumer_window ' "$rng_consumer_trace")
transition_rng_state_boundary_count=$(trace_count '^rng_state_boundary ' "$rng_state_trace")
transition_rng_generator_context_count=$(trace_count '^rng_generator_context ' "$rng_generator_context_trace")
transition_rng_code_window_count=$(trace_count '^rng_code_window ' "$rng_code_trace")
transition_scripted_input_count=$(trace_count '^scripted_pce_input_event ' "$input_trace")
mouse_trace_row_count=$(trace_count '^(guest_read|guest_write|device_)' "$mouse_trace")
pointer_c1df_trace_row_count=$(trace_count '^(pointer_pc|pointer_regs|pointer_c1df_begin|pointer_c1df_return|pointer_c1df_step_limit) ' "$mouse_trace")
pointer_ram_write_row_count=$(trace_count '^pointer_ram_write ' "$pce_fast_pointer_ram_write_trace")
transition_vdc_io_write_count=$(trace_count '^vdc_io_write ' "$vdc_io_trace")
transition_command_ram_write_count=$(trace_count '^command_ram_write ' "$command_ram_trace")
transition_command_input_write_count=$(trace_count '^input_buffer_write ' "$command_ram_trace")
transition_command_consumer_read_count=$(trace_count '^command_consumer_read ' "$command_consumer_trace")
transition_tia_start_count=0
transition_tia_byte_count=0
transition_tia_zero_page_access_count=0
transition_syscard_flag_access_count=0
transition_tia_truncated_count=0
if [[ -n "$pce_fast_tia_trace" ]]; then
    transition_tia_start_count=$(trace_count '^tia_start ' "$pce_fast_tia_trace")
    transition_tia_byte_count=$(trace_count '^tia_byte ' "$pce_fast_tia_trace")
    transition_tia_zero_page_access_count=$(trace_count '^tia_zero_page_access ' "$pce_fast_tia_trace")
    transition_syscard_flag_access_count=$(trace_count '^syscard_flag_access ' "$pce_fast_tia_trace")
    transition_tia_truncated_count=$(trace_count '^tia(_zero_page)?_truncated ' "$pce_fast_tia_trace")
fi
transition_command_consumer_source_read_count=$(if [[ -s "$command_consumer_trace" ]]; then awk '
    /^command_consumer_read / {
        for (i = 1; i <= NF; i++) {
            if ($i ~ /^logical_address=/) {
                address = substr($i, 17)
                if (address >= "2600" && address < "2800") count++
            }
        }
    }
    END { print count + 0 }
' "$command_consumer_trace"; else printf '0\n'; fi)
transition_command_consumer_post_dispatch_source_read_count=$(if [[ -s "$command_consumer_trace" ]]; then awk '
    /^command_consumer_read / {
        address = ""
        pc = ""
        for (i = 1; i <= NF; i++) {
            if ($i ~ /^logical_address=/) address = substr($i, 17)
            if ($i ~ /^reader_pc=/) pc = substr($i, 11)
        }
        if (!dispatched && address == "2905" && pc == "d34d") {
            dispatched = 1
            next
        }
        if (dispatched && address >= "2600" && address < "2800") count++
    }
    END { print count + 0 }
' "$command_consumer_trace"; else printf '0\n'; fi)
transition_dungeon_bank_da=unavailable
transition_dungeon_bank_db=unavailable
transition_runtime_2038=unavailable
transition_ram_2031=unavailable
transition_ram_203f=unavailable
transition_ram_2040=unavailable
transition_ram_2041=unavailable
transition_c852_runtime_window_rows=0
transition_c852_runtime_window_complete=0
if [[ -s "$c852_runtime_window_trace" ]]; then
    transition_c852_runtime_window_rows=$(trace_count '^theron_c852_instruction ' "$c852_runtime_window_trace")
    transition_c852_runtime_window_complete=$(trace_count '^theron_c852_window_end .*status=complete$' "$c852_runtime_window_trace")
fi
transition_main_ram_target_write_rows=0
transition_main_ram_target_write_sha256=unavailable
if [[ -n "$pce_fast_main_ram_target_write_trace" && -s "$pce_fast_main_ram_target_write_trace" ]]; then
    transition_main_ram_target_write_rows=$(trace_count '^main_ram_target_write ' "$pce_fast_main_ram_target_write_trace")
    transition_main_ram_target_write_sha256=$(sha256_file "$pce_fast_main_ram_target_write_trace") || {
        printf '%s\n' 'FAIL: could not hash the all-writer RAM trace' >&2
        exit 1
    }
fi
transition_c852_runtime_window_sha256=unavailable
if [[ -s "$c852_runtime_window_trace" ]]; then
    transition_c852_runtime_window_sha256=$(sha256_file "$c852_runtime_window_trace") || {
        printf '%s\n' 'FAIL: could not hash the C852 runtime-window trace' >&2
        exit 1
    }
fi
d349_follow_status=not_requested
d349_follow_stop_reason=not_requested
d349_follow_sha256=unavailable
if (( pce_fast_d349_follow_limit > 0 )); then
    d349_follow_status=not_observed
    d349_follow_stop_reason=incomplete
    if [[ -s "$d349_follow_trace" ]]; then
        d349_follow_sha256=$(sha256_file "$d349_follow_trace") || {
            printf '%s\n' 'FAIL: could not hash the D349 follow trace' >&2
            exit 1
        }
        if grep -Fq 'd349_follow_end ' "$d349_follow_trace"; then
            d349_follow_stop_reason=$(sed -n 's/^d349_follow_end .*status=//p' "$d349_follow_trace" | tail -n 1)
            if [[ "$d349_follow_stop_reason" == target_successor ]]; then
                d349_follow_status=complete
            else
                d349_follow_status=$d349_follow_stop_reason
            fi
        elif grep -Fq 'd349_follow_start ' "$d349_follow_trace"; then
            d349_follow_status=incomplete
        fi
    fi
fi
d334_follow_status=not_requested
d334_follow_stop_reason=not_requested
d334_follow_error=none
d334_follow_sha256=unavailable
if (( pce_fast_d334_follow_limit > 0 )); then
    d334_follow_status=not_observed
    d334_follow_stop_reason=no_trigger
    if [[ -s "$d334_follow_trace" ]]; then
        d334_follow_sha256=$(sha256_file "$d334_follow_trace") || {
            printf '%s\n' 'FAIL: could not hash the D334 follow trace' >&2
            exit 1
        }
    fi
    if grep -Fq 'FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=open' "$stderr_file"; then
        d334_follow_status=observer_error
        d334_follow_stop_reason=open
        d334_follow_error=open
    elif grep -Fq 'FIRESTAFF_THERON_D334_FOLLOW_TRACE_ERROR error=write' "$stderr_file"; then
        d334_follow_status=observer_error
        d334_follow_stop_reason=write
        d334_follow_error=write
    elif [[ -s "$d334_follow_trace" ]]; then
        if grep -Fq 'd334_follow_end ' "$d334_follow_trace"; then
            d334_follow_stop_reason=$(sed -n 's/^d334_follow_end .*status=//p' "$d334_follow_trace" | tail -n 1)
            if [[ "$d334_follow_stop_reason" == target_successor ||
                  "$d334_follow_stop_reason" == threshold_taken ||
                  "$d334_follow_stop_reason" == call_entry ||
                  "$d334_follow_stop_reason" == d4ec_branch_d4fe ||
                  "$d334_follow_stop_reason" == d4ec_branch_d515 ||
                  "$d334_follow_stop_reason" == d4ec_descriptor_d534_store_dispatched ]]; then
                d334_follow_status=complete
            else
                d334_follow_status=$d334_follow_stop_reason
            fi
        elif grep -Fq 'd334_follow_arm ' "$d334_follow_trace"; then
            d334_follow_status=incomplete
            d334_follow_stop_reason=incomplete
        fi
    fi
fi
d365_follow_status=not_requested
d365_follow_sha256=unavailable
if [[ "$pce_fast_d365_follow_enabled" == 1 ]]; then
    d365_follow_status=complete
    d365_follow_sha256=$(sha256_file "$d365_follow_trace") || {
        printf '%s\n' 'FAIL: could not hash the verified D365 follow trace' >&2
        exit 1
    }
fi
transition_c852_runtime_window_status=not_observed
if [[ "$transition_c852_runtime_window_complete" -gt 0 ]]; then
    transition_c852_runtime_window_status=complete
elif [[ "$transition_c852_runtime_window_rows" -gt 0 ]]; then
    transition_c852_runtime_window_status=incomplete
fi
transition_ram_snapshot=$main_ram_snapshot
if [[ "$capture_mednafen_module" == pce_fast ]]; then
    transition_ram_snapshot=$pce_fast_main_ram_snapshot
fi
if [[ -f "$transition_ram_snapshot" ]] &&
   [[ $(wc -c < "$transition_ram_snapshot") -eq 8192 ]]; then
    # BaseRAM is mapped at logical $2000, so snapshot offsets $DA/$DB are
    # the original engine's $20DA/$20DB dungeon-bank selectors. Reporting
    # the raw bytes is provenance only; dungeon identity is source-locked
    # separately.
    transition_dungeon_bank_da=$(od -An -tx1 -j 218 -N 1 "$transition_ram_snapshot" | tr -d '[:space:]')
    transition_dungeon_bank_db=$(od -An -tx1 -j 219 -N 1 "$transition_ram_snapshot" | tr -d '[:space:]')
    transition_runtime_2038=$(od -An -tx1 -j 56 -N 1 "$transition_ram_snapshot" | tr -d '[:space:]')
    # Keep these candidate bytes opaque until a source-backed consumer joins
    # them to level or party state. In particular, $203F also changes during
    # no-input execution and is not established as a facing-direction field.
    transition_ram_2031=$(od -An -tx1 -j 49 -N 1 "$transition_ram_snapshot" | tr -d '[:space:]')
    transition_ram_203f=$(od -An -tx1 -j 63 -N 1 "$transition_ram_snapshot" | tr -d '[:space:]')
    transition_ram_2040=$(od -An -tx1 -j 64 -N 1 "$transition_ram_snapshot" | tr -d '[:space:]')
    transition_ram_2041=$(od -An -tx1 -j 65 -N 1 "$transition_ram_snapshot" | tr -d '[:space:]')
fi
{
    printf '%s\n' 'source=authentic-mednafen-transition-receipt'
    printf 'capture_id=%s\n' "$capture_id"
    printf 'mednafen_module=%s\n' "$capture_mednafen_module"
    printf 'mednafen_binary_md5=%s\n' "$mednafen_binary_md5"
    printf 'track02_mode=%s\n' "$track02_mode"
    printf 'track02_md5=%s\n' "$track02_md5"
    printf 'track02_source_md5=%s\n' "$track02_raw_source_md5"
    printf 'track02_source_binding=%s\n' "$track02_raw_iso_projection"
    printf 'track02_index1_file_offset=%s\n' "$track02_index1_file_offset"
    printf 'track02_sector_bytes=%s\n' "$track02_sector_bytes"
    printf 'system_card_md5=%s\n' "$system_card_md5"
    printf 'system_card_runtime_md5=%s\n' "$system_card_runtime_md5"
    printf 'configured_profile_sram_files=%s\n' "$profile_sram_count"
    if [[ -s "$profile_sram_manifest" ]]; then
        sed 's/^/configured_profile_sram=/' "$profile_sram_manifest"
    fi
    printf 'autoload_state_md5=%s\n' "$autoload_state_md5"
    printf 'autoload_state_load_status=%s\n' "$autoload_state_load_status"
    if [[ "$pce_fast_code_fetch_source_verify" == 1 ]]; then
        printf 'pce_fast_code_fetch_source_verification=passed\n'
        printf 'pce_fast_code_fetch_source_report=%s\n' \
            "$pce_fast_c852_fetch_source_report"
    else
        printf 'pce_fast_code_fetch_source_verification=not_requested\n'
    fi
    printf 'c852_runtime_window_trace=%s\n' "$c852_runtime_window_trace"
    printf 'skill_rank_trace_enabled=%s\n' "$pce_fast_skill_rank_trace"
    if [[ "$pce_fast_skill_rank_trace" == 1 ]]; then
        printf 'skill_rank_trace=%s\n' "$skill_rank_trace"
        printf 'skill_rank_trace_sha256=%s\n' "$(sha256_file "$skill_rank_trace")"
        printf 'skill_rank_trace_complete_windows=%s\n' \
            "$(trace_count '^theron_skill_rank_window_end .*status=complete$' "$skill_rank_trace")"
    fi
    printf 'c852_runtime_window_rows=%s\n' "$transition_c852_runtime_window_rows"
    printf 'c852_runtime_window_complete=%s\n' "$transition_c852_runtime_window_complete"
    printf 'c852_runtime_window_status=%s\n' "$transition_c852_runtime_window_status"
    printf 'c852_runtime_window_sha256=%s\n' "$transition_c852_runtime_window_sha256"
    printf 'd349_follow_limit=%s\n' "$pce_fast_d349_follow_limit"
    printf 'd349_follow_status=%s\n' "$d349_follow_status"
    printf 'd349_follow_stop_reason=%s\n' "$d349_follow_stop_reason"
    printf 'd349_follow_trace=%s\n' "$d349_follow_trace"
    printf 'd349_follow_trace_sha256=%s\n' "$d349_follow_sha256"
    printf 'd334_follow_limit=%s\n' "$pce_fast_d334_follow_limit"
    printf 'd334_follow_status=%s\n' "$d334_follow_status"
    printf 'd334_follow_stop_reason=%s\n' "$d334_follow_stop_reason"
    printf 'd334_follow_error=%s\n' "$d334_follow_error"
    printf 'd334_follow_trace=%s\n' "$d334_follow_trace"
    printf 'd334_follow_trace_sha256=%s\n' "$d334_follow_sha256"
    printf 'd365_follow_trace_enabled=%s\n' "$pce_fast_d365_follow_enabled"
    printf 'd365_follow_status=%s\n' "$d365_follow_status"
    printf 'd365_follow_trace=%s\n' "${d365_follow_trace:-not-requested}"
    printf 'd365_follow_trace_sha256=%s\n' "$d365_follow_sha256"
    printf 'pce_fast_main_ram_target_write_rows=%s\n' \
        "$transition_main_ram_target_write_rows"
    printf 'pce_fast_main_ram_target_write_sha256=%s\n' \
        "$transition_main_ram_target_write_sha256"
    printf 'post_dungeon_overlay_replay=%s\n' "$replay_post_dungeon_overlay"
    printf 'input_transactions=%s\n' "$transition_input_count"
    printf 'input_trace_limit=%s\n' "$input_trace_limit"
    printf 'input_trace_start_frame=%s\n' "$input_trace_start_frame"
    printf 'host_key_events=%s\n' "$transition_host_key_count"
    printf 'host_sdl_events=%s\n' "$transition_host_sdl_event_count"
    printf 'host_sdl_event_types=%s\n' "$transition_host_sdl_event_types"
    printf 'host_window_events=%s\n' "$transition_host_window_event_count"
    printf 'host_focus_state_events=%s\n' "$transition_host_focus_state_count"
    printf 'input_grab_chord_events=%s\n' "$transition_input_grab_chord_count"
    printf 'cd_irq_callbacks=%s\n' "$transition_irq_count"
    printf 'non_system_card_pcecd_reads=%s\n' "$transition_non_system_card_count"
    printf 'raw_sector_spans=%s\n' "$transition_sector_count"
    printf 'scsi_read_commands=%s\n' "$transition_scsi_read_command_count"
    printf 'scsi_read_sector_bindings=%s\n' "$transition_scsi_sector_binding_count"
    printf 'cdda_commands=%s\n' "$transition_cdda_command_count"
    printf 'byte_exact_fifo_ram_destinations=%s\n' "$transition_data_destination_count"
    printf 'adpcm_fifo_reads=%s\n' "$transition_adpcm_fifo_read_count"
    printf 'adpcm_ram_writes=%s\n' "$transition_adpcm_ram_write_count"
    printf 'adpcm_ram_read_prepares=%s\n' "$transition_adpcm_ram_read_prepare_count"
    printf 'adpcm_cpu_reads=%s\n' "$transition_adpcm_cpu_read_count"
    printf 'byte_exact_origin_ram_receipts=%s\n' "$transition_origin_ram_receipt_count"
    printf 'authenticated_cd_ram_receipts=%s\n' "$transition_authenticated_cd_ram_count"
    printf 'cd_ram_target_writes=%s\n' "$transition_cd_ram_target_write_count"
    printf 'cd_ram_target_write_trace_limit=%s\n' "$cd_ram_target_write_trace_limit"
    printf 'cd_ram_writer_pc_writes=%s\n' "$transition_cd_ram_writer_pc_write_count"
    printf 'cd_ram_writer_pc_trace_limit=%s\n' "$cd_ram_writer_pc_trace_limit"
    printf 'cd_data_port_reads=%s\n' "$transition_cd_data_port_read_count"
    printf 'cd_data_port_read_trace_limit=%s\n' "$cd_data_read_trace_limit"
    printf 'cd_data_port_read_start_at_track02=%s\n' "$cd_data_read_start_at_track02"
    printf 'exact_source_lba_filter=%s\n' "${cd_exact_source_lba:-none}"
    printf 'source_bound_cd_data_port_reads=%s\n' "$transition_cd_data_port_source_bound_count"
    printf 'source_unbound_cd_data_port_reads=%s\n' "$transition_cd_data_port_source_unbound_count"
    printf 'game_main_ram_e009_dispatches=%s\n' "$transition_game_main_ram_e009_count"
    printf 'main_ram_loader_tii_transfers=%s\n' "$transition_main_ram_loader_tii_count"
    printf 'continuation_tii_source_3c80=%s\n' "$transition_continuation_tii_count"
    printf 'main_ram_loader_rts=%s\n' "$transition_main_ram_loader_rts_count"
    printf 'main_ram_loader_post_rts=%s\n' "$transition_main_ram_loader_post_rts_count"
    printf 'main_ram_loader_call_entries=%s\n' "$transition_main_ram_loader_call_entry_count"
    printf 'main_ram_loader_entry_next=%s\n' "$transition_main_ram_loader_entry_next_count"
    printf 'main_ram_loader_entry_successor_next=%s\n' "$transition_main_ram_loader_entry_successor_next_count"
    printf 'main_ram_loader_bra=%s\n' "$transition_main_ram_loader_bra_count"
    printf 'main_ram_loader_bra_targets=%s\n' "$transition_main_ram_loader_bra_target_count"
    printf 'main_ram_loader_bra_target_jsrs=%s\n' "$transition_main_ram_loader_bra_target_jsr_count"
    printf 'main_ram_loader_e009_dispatches=%s\n' "$transition_main_ram_loader_e009_dispatch_count"
    printf 'main_ram_e009_enters=%s\n' "$transition_main_ram_e009_enter_count"
    printf 'main_ram_e009_data_reads=%s\n' "$transition_main_ram_e009_data_read_count"
    printf 'main_ram_e009_returns=%s\n' "$transition_main_ram_e009_return_count"
    printf 'main_ram_e009_register_writes=%s\n' "$transition_main_ram_e009_register_write_count"
    printf 'main_ram_consumer_reads=%s\n' "$transition_main_ram_consumer_read_count"
    printf 'main_ram_consumer_default_reads=%s\n' "$transition_main_ram_consumer_default_read_count"
    printf 'main_ram_consumer_target_range_reads=%s\n' "$transition_main_ram_consumer_target_range_read_count"
    printf 'main_ram_consumer_truncated=%s\n' "$transition_main_ram_consumer_truncated_count"
    printf 'main_ram_consumer_default_truncated=%s\n' "$transition_main_ram_consumer_default_truncated_count"
    printf 'main_ram_consumer_target_range_truncated=%s\n' "$transition_main_ram_consumer_target_range_truncated_count"
    printf 'main_ram_consumer_sample_limit=%s\n' "$main_ram_consumer_sample_limit"
    printf 'pce_fast_code_ram_writes=%s\n' "$transition_pce_fast_code_ram_write_count"
    printf 'pce_fast_code_ram_write_trace_enabled=%s\n' "$pce_fast_code_ram_write_trace_enabled"
    printf 'pce_fast_code_ram_write_range=%s\n' "$pce_fast_code_ram_write_range_receipt"
    printf 'pce_fast_main_ram_target_writes=%s\n' "$transition_pce_fast_main_ram_target_write_count"
    printf 'pce_fast_main_ram_target_write_truncated=%s\n' "$transition_pce_fast_main_ram_target_write_truncated_count"
    printf 'pce_fast_main_ram_target_write_range=%s\n' "$pce_fast_main_ram_target_write_range_receipt"
    printf 'pce_fast_main_ram_target_write_sample_limit=%s\n' "$pce_fast_main_ram_target_write_sample_limit"
    printf 'pce_fast_main_ram_target_write_writer_pc_filter=%s\n' "$pce_fast_main_ram_target_write_writer_pc_filter"
    printf 'pce_fast_tia_trace_enabled=%s\n' "$pce_fast_tia_trace_enabled"
    printf 'pce_fast_tia_trace_rows=%s\n' "$transition_tia_byte_count"
    printf 'pce_fast_tia_starts=%s\n' "$transition_tia_start_count"
    printf 'pce_fast_tia_zero_page_accesses=%s\n' "$transition_tia_zero_page_access_count"
    printf 'pce_fast_syscard_wait_flag_accesses=%s\n' "$transition_syscard_flag_access_count"
    printf 'pce_fast_tia_trace_truncated=%s\n' "$transition_tia_truncated_count"
    printf 'pce_fast_tia_trace_limit=%s\n' "$pce_fast_tia_trace_limit"
    printf 'pce_fast_indirect_jump_trace_status=%s\n' "$pce_fast_indirect_jump_trace_status"
    printf 'pce_fast_indirect_jump_trace_rows=%s\n' "$pce_fast_indirect_jump_trace_rows"
    printf 'pce_fast_indirect_jump_follow_trace_status=%s\n' "$pce_fast_indirect_jump_follow_trace_status"
    printf 'pce_fast_indirect_jump_follow_trace_rows=%s\n' "$pce_fast_indirect_jump_follow_trace_rows"
    printf 'pce_fast_indirect_jump_follow_trace_windows=%s\n' "$pce_fast_indirect_jump_follow_trace_windows"
    printf 'pce_fast_indirect_jump_follow_trace_open_windows=%s\n' "$pce_fast_indirect_jump_follow_trace_open_windows"
    printf 'pce_fast_indirect_jump_follow_trace_truncated_windows=%s\n' "$pce_fast_indirect_jump_follow_trace_truncated_windows"
    printf 'pce_fast_system_card_code_follow_status=%s\n' "$system_card_code_follow_status"
    printf 'state_trace_only=%s\n' "$state_trace_only"
    printf 'pce_fast_system_card_code_follow_rows=%s\n' "$system_card_code_follow_rows"
    printf 'pce_fast_system_card_bootstrap_follow_status=%s\n' "$system_card_bootstrap_follow_status"
    printf 'pce_fast_system_card_bootstrap_follow_rows=%s\n' "$system_card_bootstrap_follow_rows"
    printf 'pce_fast_system_card_target_follow_rows=%s\n' "$system_card_target_follow_rows"
    printf 'pce_fast_system_card_decision_rows=%s\n' "${system_card_decision_rows:-0}"
    printf 'pce_fast_system_card_decision_scope=%s\n' "$pce_fast_syscard_decision_scope"
    printf 'pce_fast_system_card_exchange_operand_trace=%s\n' "$pce_fast_syscard_exchange_operand_trace"
    printf 'pce_fast_system_card_exchange_operand_rows=%s\n' "${system_card_exchange_operand_rows:-0}"
    printf 'pce_fast_system_card_branch_successor_rows=%s\n' "${system_card_branch_successor_rows:-0}"
    printf 'pce_fast_system_card_io_ram_rows=%s\n' "${system_card_io_ram_rows:-0}"
    printf 'main_ram_target_reads=%s\n' "$transition_main_ram_target_read_count"
    printf 'ram_provenance_seeds=%s\n' "$transition_ram_provenance_seed_count"
    printf 'ram_provenance_copies=%s\n' "$transition_ram_provenance_copy_count"
    printf 'ram_provenance_direct=%s\n' "$transition_ram_provenance_direct_count"
    printf 'ram_provenance_direct_enabled=%s\n' "${THERON_CAPTURE_RAM_PROVENANCE_DIRECT:-0}"
    printf 'main_ram_target_writes=%s\n' "$transition_main_ram_target_write_count"
    printf 'spawn_consumer_reads=%s\n' "$transition_spawn_consumer_read_count"
    printf 'spawn_consumer_pc_filter=%s\n' "$spawn_consumer_pc_filter"
    printf 'spawn_register_samples=%s\n' "$transition_spawn_register_sample_count"
    printf 'spawn_preconsumer_4644_samples=%s\n' "$transition_spawn_preconsumer_4644_count"
    printf 'spawn_helper_4667_samples=%s\n' "$transition_spawn_helper_4667_count"
    printf 'spawn_helper_4667_special_branch_samples=%s\n' "$transition_spawn_helper_4667_special_count"
    printf 'spawn_entry_b0e5_address_hits=%s\n' "$transition_spawn_entry_b0e5_address_count"
    printf 'spawn_entry_b0e5_samples=%s\n' "$transition_spawn_entry_b0e5_count"
    printf 'rng_consumer_samples=%s\n' "$transition_rng_consumer_sample_count"
    printf 'rng_consumer_sample_limit=%s\n' "$rng_consumer_sample_limit"
    printf 'rng_consumer_window_limit=%s\n' "$rng_consumer_window_limit"
    printf 'rng_code_windows=%s\n' "$transition_rng_code_window_count"
    printf 'rng_state_boundaries=%s\n' "$transition_rng_state_boundary_count"
    printf 'rng_generator_contexts=%s\n' "$transition_rng_generator_context_count"
    printf 'dungeon_bank_20da=%s\n' "$transition_dungeon_bank_da"
    printf 'dungeon_bank_20db=%s\n' "$transition_dungeon_bank_db"
    printf 'runtime_byte_2038=%s\n' "$transition_runtime_2038"
    printf 'ram_2031=%s\n' "$transition_ram_2031"
    printf 'ram_203f=%s\n' "$transition_ram_203f"
    printf 'ram_2040=%s\n' "$transition_ram_2040"
    printf 'ram_2041=%s\n' "$transition_ram_2041"
    printf 'scripted_pce_input_events=%s\n' "$transition_scripted_input_count"
    printf 'pce_input_device=%s\n' "$capture_input_device"
    printf 'mouse_trace_rows=%s\n' "$mouse_trace_row_count"
    printf 'pointer_c1df_trace_requested=%s\n' "$capture_pointer_c1df_trace"
    printf 'pointer_c1df_trace_rows=%s\n' "$pointer_c1df_trace_row_count"
    printf 'pointer_ram_write_trace_rows=%s\n' "$pointer_ram_write_row_count"
    if [[ "$capture_mednafen_module" == pce ]]; then
        printf 'vdc_vram_snapshot_bytes=65536\n'
        printf 'main_ram_snapshot_bytes=8192\n'
        printf 'bram_snapshot_bytes=2048\n'
        printf 'vce_palette_snapshot_bytes=1024\n'
    else
        printf 'pce_fast_main_ram_snapshot_bytes=8192\n'
        printf 'pce_fast_vdc_vram_snapshot_bytes=65536\n'
        printf 'pce_fast_vce_palette_snapshot_bytes=1024\n'
        printf 'pce_fast_vdc_sat_snapshot_bytes=512\n'
        printf 'pce_fast_vdc_snapshot_boundary=CloseGame-before-Cleanup\n'
        printf 'pce_fast_vdc_vram_sha256=%s\n' "$pce_fast_vram_sha256"
        printf 'pce_fast_vce_sha256=%s\n' "$pce_fast_vce_sha256"
        printf 'pce_fast_vdc_sat_sha256=%s\n' "$pce_fast_sat_sha256"
        printf 'pce_fast_vdc_state_sha256=%s\n' "$pce_fast_vdc_state_sha256"
        printf 'pce_fast_frame_snapshot_requested=%s\n' "$([[ -n "$pce_fast_frame_snapshot_frame" ]] && printf 1 || printf 0)"
        if [[ -n "$pce_fast_frame_snapshot_frame" ]]; then
            printf 'pce_fast_frame_snapshot_frame=%s\n' "$pce_fast_frame_snapshot_frame"
            printf 'pce_fast_frame_snapshot_receipt_sha256=%s\n' "$pce_fast_frame_snapshot_receipt_sha256"
            printf 'pce_fast_frame_snapshot_vram_sha256=%s\n' "$pce_fast_frame_vram_sha256"
            printf 'pce_fast_frame_snapshot_vce_sha256=%s\n' "$pce_fast_frame_vce_sha256"
            printf 'pce_fast_frame_snapshot_sat_sha256=%s\n' "$pce_fast_frame_sat_sha256"
            printf 'pce_fast_frame_snapshot_state_sha256=%s\n' "$pce_fast_frame_state_sha256"
            printf 'pce_fast_frame_snapshot_surface_sha256=%s\n' "$pce_fast_frame_surface_sha256"
            printf 'pce_fast_frame_snapshot_surface_width=%s\n' "$surface_width"
            printf 'pce_fast_frame_snapshot_surface_height=%s\n' "$surface_height"
            printf 'pce_fast_frame_snapshot_surface_opp=%s\n' "$surface_opp"
        fi
        printf 'pce_fast_vram_commit_trace_requested=%s\n' "$capture_pce_fast_vram_commit_trace"
        printf 'pce_fast_vram_commit_start_at_track02=%s\n' "$pce_fast_vram_commit_start_at_track02"
        printf 'pce_fast_vram_commit_start_at_input=%s\n' "$pce_fast_vram_commit_start_at_input"
        printf 'pce_fast_vram_commit_trace_limit=%s\n' "$pce_fast_vram_commit_trace_limit"
        printf 'pce_fast_vram_commit_trace_count=%s\n' "$pce_fast_vram_commit_trace_count"
        printf 'pce_fast_vram_commit_trace_sha256=%s\n' "$pce_fast_vram_commit_trace_sha256"
        printf 'pce_fast_vce_write_trace_status=%s\n' "$pce_fast_vce_write_trace_status"
        printf 'pce_fast_vce_write_trace_count=%s\n' "$pce_fast_vce_write_trace_count"
        printf 'pce_fast_vce_write_trace_sha256=%s\n' "$pce_fast_vce_write_trace_sha256"
        printf 'pce_fast_source_graphics_event_order_count=%s\n' \
            "$pce_fast_source_graphics_event_order_count"
        printf 'pce_fast_source_graphics_event_order_status=%s\n' \
            "$pce_fast_source_graphics_event_order_status"
        printf 'pce_fast_source_graphics_event_order_sha256=%s\n' \
            "$pce_fast_source_graphics_event_order_sha256"
    fi
    if [[ "$capture_mednafen_module" == pce ]]; then
        printf 'vdc_io_writes=%s\n' "$transition_vdc_io_write_count"
        printf 'vdc_io_trace_limit=%s\n' "$vdc_io_trace_limit"
    else
        printf 'vdc_io_writes=unavailable\n'
        printf 'vdc_io_trace_limit=unavailable\n'
    fi
    printf 'command_ram_writes=%s\n' "$transition_command_ram_write_count"
    printf 'command_input_buffer_writes=%s\n' "$transition_command_input_write_count"
    printf 'command_consumer_reads=%s\n' "$transition_command_consumer_read_count"
    printf 'command_consumer_source_reads=%s\n' "$transition_command_consumer_source_read_count"
    printf 'command_consumer_post_dispatch_source_reads=%s\n' \
        "$transition_command_consumer_post_dispatch_source_read_count"
    if [[ "$transition_command_ram_write_count" -gt 0 ]]; then
        printf 'command_code_snapshot_bytes=65536\n'
        printf 'command_before_ram_snapshot_bytes=8192\n'
        printf 'command_after_ram_snapshot_bytes=8192\n'
    fi
    trace_input_order_receipt "$input_trace"
    if [[ "$host_input_requested" == 1 ]]; then
        if [[ -n "$host_key_sequence" ]]; then
            printf 'requested_host_key_sequence=%s\n' "$host_key_sequence"
        else
            printf 'requested_host_key=%s\n' "$host_key"
        fi
        printf 'host_input_target_pid=%s\n' "$mednafen_ui_pid"
        printf 'host_input_backend=%s\n' "$host_input_backend"
        if [[ "$host_input_backend" == xdotool_x11 ]]; then
            printf 'host_input_focus=x11_window:%s\n' "$mednafen_window_id"
            printf '%s\n' 'host_input_delivery=xdotool_x11_key_down_up'
        else
            printf 'host_input_focus=screen_click:%s,%s\n' "$host_focus_x" "$host_focus_y"
            printf 'host_input_delivery=quartz_%s_key_down_up\n' "$input_route"
        fi
        printf '%s\n' 'host_input_schedule_origin=trace_ready'
        printf 'host_input_startup_grace_seconds=%s\n' "$capture_startup_grace"
        if [[ -n "$host_key_sequence" ]]; then
            printf 'host_input_delivery_key_code=sequence\n'
        else
            printf 'host_input_delivery_key_code=%s\n' "$host_key_code"
        fi
        printf 'host_input_delivery_attempts=%s\n' "$host_key_repeats"
        printf 'requested_host_key_hold_seconds=%s\n' "$host_key_hold"
        if [[ -n "$host_key_holds" ]]; then
            printf 'requested_host_key_holds_seconds=%s\n' "$host_key_holds"
        fi
        printf 'requested_host_key_repeats=%s\n' "$host_key_repeats"
        if [[ -n "$host_key_delays" ]]; then
            printf 'requested_host_key_delays=%s\n' "$host_key_delays"
        fi
    fi
    if [[ -n "$replay_input_script" ]]; then
        printf 'input_delivery=scripted_pce_replay\n'
        printf 'scripted_pce_input_plan=%s\n' "$replay_input_script"
        printf 'scripted_pce_input_port=%s\n' "$replay_input_port"
    fi
    if [[ "$transition_input_count" -gt 0 && "$transition_irq_count" -gt 0 &&
          "$transition_authenticated_cd_ram_count" -gt 0 && "$transition_sector_count" -gt 0 &&
          "$transition_scsi_read_command_count" -gt 0 && "$transition_scsi_sector_binding_count" -gt 0 ]]; then
        printf '%s\n' 'transition=observed'
    else
        printf '%s\n' 'transition=missing'
    fi
} >"$transition_receipt"
if ! verify_scripted_input_masks; then
    exit 1
fi
if [[ -n "$replay_input_script" ]]; then
    if ! "$scripted_input_consumption_verifier" \
        "$input_trace" "$replay_input_script" "$input_trace_limit" \
        "$replay_input_port" \
        >"$scripted_input_consumption_receipt"; then
        cat "$scripted_input_consumption_receipt" >&2
        exit 1
    fi
    cat "$scripted_input_consumption_receipt" >>"$transition_receipt"
fi
if [[ "$host_input_requested" == 1 && "$transition_host_key_count" -eq 0 ]]; then
    printf 'BLOCKED: requested host key was not observed by Mednafen SDL dispatch; sdl_events=%s window_events=%s focus_events=%s (exit=%s)\n' "$transition_host_sdl_event_count" "$transition_host_window_event_count" "$transition_host_focus_state_count" "$status"
    exit 1
fi
if [[ "$state_trace_only" != 1 ]]; then
if ! grep -Fq 'dynamic_cd_read_transaction ' "$trace" ||
   ! grep -Fq 'dynamic_cd_read_controller_state ' "$trace" ||
   ! grep -Fq 'dynamic_cd_read_destination_span pc=4093 destination=3800 bytes=32 fnv1a=' "$trace" ||
   ! grep -Fq 'dynamic_huc6260_palette_store ' "$trace"; then
    # Some authentic runs expose the retail CD/FIFO transfer as an origin
    # receipt without the optional high-level dynamic-CD markers.  Do not
    # reject that lower-level, source-bound transport evidence merely because
    # the marker-producing probe was not active.
    if [[ "$transition_sector_count" -gt 0 &&
          "$transition_scsi_read_command_count" -gt 0 &&
          "$transition_scsi_sector_binding_count" -gt 0 &&
          "$transition_authenticated_cd_ram_count" -gt 0 &&
          "$transition_input_count" -gt 0 && "$transition_irq_count" -gt 0 ]]; then
        printf 'INFO: high-level dynamic markers absent; accepting authenticated CD->RAM origin receipts as transport evidence (main_ram_e009_dispatches=%s main_ram_consumer_reads=%s)\n' "$transition_game_main_ram_e009_count" "$transition_main_ram_consumer_read_count" >&2
    else
        if [[ "$transition_sector_count" -gt 0 ]]; then
            printf 'BLOCKED: loader reached authentic raw sectors but no authenticated CD->RAM origin receipt was observed; host_keys=%s input=%s irq=%s authenticated_cd_ram=%s raw_sectors=%s main_ram_e009_dispatches=%s main_ram_e009_enters=%s main_ram_e009_data_reads=%s main_ram_e009_register_writes=%s (exit=%s)\n' "$transition_host_key_count" "$transition_input_count" "$transition_irq_count" "$transition_authenticated_cd_ram_count" "$transition_sector_count" "$transition_main_ram_loader_e009_dispatch_count" "$transition_main_ram_e009_enter_count" "$transition_main_ram_e009_data_read_count" "$transition_main_ram_e009_register_write_count" "$status"
            exit 1
        fi
        if grep -Fqx 'post_latch_cd_baseline_pc=c897 cd_1800=d0 cd_1801=00 cd_1802=00 cd_1803=02 cd_1804=00' "$trace" &&
           grep -Eq '^c860_window_pc=c8c4 .*instruction=LDA \$222D  @ \$222D = \$00( |$)' "$trace" &&
           grep -Eq '^c860_window_pc=c8c7 .*instruction=CMP #\$08' "$trace" &&
           grep -Eq '^c860_window_pc=c8cb .*instruction=CMP #\$04' "$trace" &&
           grep -Eq '^c860_window_pc=c8cd .*instruction=BNE \$C897' "$trace"; then
            printf 'BLOCKED: System Card wait; host_keys=%s input=%s input_after_first_host=%s irq=%s authenticated_cd_ram=%s (exit=%s)\n' "$transition_host_key_count" "$transition_input_count" "$(awk -F= '/^pce_input_transactions_after_first_host=/{print $2}' "$transition_receipt")" "$transition_irq_count" "$transition_authenticated_cd_ram_count" "$status"
            exit 1
        fi
        printf 'BLOCKED: dynamic receipts absent; host_keys=%s input=%s irq=%s authenticated_cd_ram=%s (exit=%s)\n' "$transition_host_key_count" "$transition_input_count" "$transition_irq_count" "$transition_authenticated_cd_ram_count" "$status"
        exit 1
    fi
fi
if ! grep -Eq '^cd_interface_raw_sector_read lba=[0-9]+ bytes=2352 sector_fnv1a=[0-9a-f]{8} span_offset=0 span_bytes=32 span_fnv1a=[0-9a-f]{8}$' "$cd_trace"; then
    printf 'BLOCKED: dynamic CPU receipts lack a complete authentic raw-sector receipt (exit=%s)\n' "$status"
    exit 1
fi
if [[ "$transition_input_count" -eq 0 || "$transition_irq_count" -eq 0 ||
      "$transition_authenticated_cd_ram_count" -eq 0 ]]; then
    printf 'BLOCKED: raw sector span lacks input, CDIRQ, and authenticated CD->RAM origin receipts (exit=%s)\n' "$status"
    exit 1
fi
if ! awk '
    /^cd_interface_raw_sector_read / { reached_sector = 1 }
    /^pce_cd_(origin_ram_receipt|fifo_origin_ram_receipt|origin_main_ram_receipt|fifo_origin_main_ram_receipt) / {
        if (reached_sector) saw_origin = 1
    }
    END { exit !(reached_sector && saw_origin) }
' "$cd_trace"; then
    printf 'BLOCKED: raw sector span lacks a following authenticated CD->RAM origin receipt (exit=%s)\n' "$status"
    exit 1
fi
fi

if [[ "$state_trace_only" == 1 ]]; then
    printf 'PASS: bounded PCE Fast save-state reference traces validated; cold-start and CD handoff are not claimed (exit=%s)\n' "$status"
else
    printf 'PASS: live trace contains combined CD/controller/HuC6260 and raw-sector span receipts (exit=%s)\n' "$status"
fi
