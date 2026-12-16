#!/usr/bin/env bash
set -euo pipefail

if [ "$#" -gt 1 ]; then
    printf 'usage: %s [MEDNAFEN_1.32.1_SOURCE]\n' "$0" >&2
    exit 2
fi

repo=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
# The original source is licensed third-party material.  Require its location
# explicitly instead of silently assuming a shared temporary directory.
source_root=${1:-${FIRESTAFF_MEDNAFEN_SOURCE_ROOT:-}}
sdl2_prefix=${FIRESTAFF_MEDNAFEN_SDL2_PREFIX:-}
patch_only=${FIRESTAFF_MEDNAFEN_PATCH_ONLY:-0}
pce_fast_snapshot=${FIRESTAFF_THERON_PCE_FAST_MAIN_RAM_SNAPSHOT_SUPPORT:-0}
pce_fast_enabled=${FIRESTAFF_MEDNAFEN_ENABLE_PCE_FAST:-0}
pce_fast_vram_commit_trace=${FIRESTAFF_THERON_PCE_FAST_VRAM_COMMIT_TRACE_SUPPORT:-0}
pce_fast_pointer_trace=${FIRESTAFF_THERON_PCE_FAST_POINTER_TRACE_SUPPORT:-0}
pce_fast_huc6280_23ad_trace=${FIRESTAFF_THERON_HUC6280_23AD_TRACE_SUPPORT:-0}
pce_fast_code_ram_write_trace=${FIRESTAFF_THERON_PCE_FAST_CODE_RAM_WRITE_TRACE_SUPPORT:-0}
pce_fast_tia_trace=${FIRESTAFF_THERON_PCE_FAST_TIA_TRACE_SUPPORT:-0}
pce_fast_causal_trace=${FIRESTAFF_THERON_PCE_FAST_CAUSAL_TRACE_SUPPORT:-0}
# An explicit build root keeps parallel local investigations from reusing an
# instrumented binary produced from a different patch revision.
build_root=${FIRESTAFF_MEDNAFEN_BUILD_ROOT:-"$repo/.codex-scratch/mednafen-firestaff-irq2-trace"}
prefix="$build_root/install"

if [[ "$patch_only" != 0 && "$patch_only" != 1 ]]; then
    printf 'FAIL: FIRESTAFF_MEDNAFEN_PATCH_ONLY must be 0 or 1\n' >&2
    exit 2
fi
if [[ "$pce_fast_enabled" != 0 && "$pce_fast_enabled" != 1 ]]; then
    printf 'FAIL: FIRESTAFF_MEDNAFEN_ENABLE_PCE_FAST must be 0 or 1\n' >&2
    exit 2
fi
if [[ -z "$source_root" ]]; then
    printf 'FAIL: provide MEDNAFEN_1.32.1_SOURCE or FIRESTAFF_MEDNAFEN_SOURCE_ROOT\n' >&2
    exit 2
fi
if [[ "$pce_fast_snapshot" != 0 && "$pce_fast_snapshot" != 1 ]]; then
    printf 'FAIL: FIRESTAFF_THERON_PCE_FAST_MAIN_RAM_SNAPSHOT_SUPPORT must be 0 or 1\n' >&2
    exit 2
fi
if [[ "$pce_fast_vram_commit_trace" != 0 && "$pce_fast_vram_commit_trace" != 1 ]]; then
    printf 'FAIL: FIRESTAFF_THERON_PCE_FAST_VRAM_COMMIT_TRACE_SUPPORT must be 0 or 1\n' >&2
    exit 2
fi
if [[ "$pce_fast_pointer_trace" != 0 && "$pce_fast_pointer_trace" != 1 ]]; then
    printf 'FAIL: FIRESTAFF_THERON_PCE_FAST_POINTER_TRACE_SUPPORT must be 0 or 1\n' >&2
    exit 2
fi
if [[ "$pce_fast_huc6280_23ad_trace" != 0 && "$pce_fast_huc6280_23ad_trace" != 1 ]]; then
    printf 'FAIL: FIRESTAFF_THERON_HUC6280_23AD_TRACE_SUPPORT must be 0 or 1\n' >&2
    exit 2
fi
if [[ "$pce_fast_code_ram_write_trace" != 0 && "$pce_fast_code_ram_write_trace" != 1 ]]; then
    printf 'FAIL: FIRESTAFF_THERON_PCE_FAST_CODE_RAM_WRITE_TRACE_SUPPORT must be 0 or 1\n' >&2
    exit 2
fi
if [[ "$pce_fast_tia_trace" != 0 && "$pce_fast_tia_trace" != 1 ]]; then
    printf 'FAIL: FIRESTAFF_THERON_PCE_FAST_TIA_TRACE_SUPPORT must be 0 or 1\n' >&2
    exit 2
fi
if [[ "$pce_fast_causal_trace" != 0 && "$pce_fast_causal_trace" != 1 ]]; then
    printf 'FAIL: FIRESTAFF_THERON_PCE_FAST_CAUSAL_TRACE_SUPPORT must be 0 or 1\n' >&2
    exit 2
fi
if [[ "$pce_fast_causal_trace" == 1 && "$pce_fast_vram_commit_trace" != 1 ]]; then
    printf 'FAIL: causal trace support requires PCE Fast VRAM commit trace support\n' >&2
    exit 2
fi
if [ ! -f "$source_root/src/drivers/debugger.cpp" ] ||
   [ ! -f "$repo/scripts/mednafen_1.32.1_theron_irq2_trace.patch" ]; then
    printf 'FAIL: expected Mednafen 1.32.1 source tree and Firestaff patch\n' >&2
    exit 1
fi
if [[ -n "$sdl2_prefix" ]]; then
    if [[ ! -f "$sdl2_prefix/lib/pkgconfig/sdl2.pc" ]]; then
        printf 'FAIL: FIRESTAFF_MEDNAFEN_SDL2_PREFIX must contain lib/pkgconfig/sdl2.pc\n' >&2
        exit 1
    fi
    export PKG_CONFIG_PATH="$sdl2_prefix/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
fi

case "$build_root" in
    /|"$repo"|"$source_root")
        printf 'FAIL: FIRESTAFF_MEDNAFEN_BUILD_ROOT is not a safe dedicated build directory\n' >&2
        exit 2
        ;;
esac
if [[ -e "$build_root" ]]; then
    if [[ "${FIRESTAFF_MEDNAFEN_ALLOW_REBUILD:-0}" != 1 ]]; then
        printf 'FAIL: build root already exists; set FIRESTAFF_MEDNAFEN_ALLOW_REBUILD=1 to replace it\n' >&2
        exit 2
    fi
    rm -rf -- "$build_root"
fi
mkdir -p "$build_root"
cp -R "$source_root/." "$build_root/source"
# The supplied Mednafen release source is an exported source tree, not a Git
# checkout. git apply silently skips patches when their paths are absent from
# an index, so create one inside this disposable copy before applying hooks.
git -C "$build_root/source" init --quiet
git -C "$build_root/source" add --all --force
# macOS's BSD patch rejects the large debugger hunk despite a clean 1.32.1
# source tree; git apply validates that hunk exactly. The smaller trace
# patches retain their original BSD-patch format.
git -C "$build_root/source" apply --recount --whitespace=nowarn \
    "$repo/scripts/mednafen_1.32.1_theron_irq2_trace.patch"
post_stage2_execution_patch="$repo/scripts/mednafen_1.32.1_theron_post_stage2_execution_trace.patch"
post_stage2_execution_rendered="$build_root/theron-post-stage2-execution.rendered.patch"
sed 's/^FIRESTAFF_PATCH_BLANK_CONTEXT$/ /' \
    "$post_stage2_execution_patch" > "$post_stage2_execution_rendered"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$post_stage2_execution_rendered"
git -C "$build_root/source" apply --recount --whitespace=nowarn \
    "$repo/scripts/mednafen_1.32.1_theron_rng_consumer_trace.patch"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_pcecd_trace.patch"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_input_trace.patch"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_input_grab_trace.patch"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_pcecd_state_trace.patch"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_input_state_trace.patch"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_input_result_trace.patch"
pce_fast_input_trace_patch="$repo/scripts/mednafen_1.32.1_theron_pce_fast_input_trace.patch"
pce_fast_input_trace_rendered="$build_root/theron-pce-fast-input-trace.rendered.patch"
sed \
    -e 's/^FIRESTAFF_PATCH_BLANK_CONTEXT$/ /' \
    -e $'s/^FIRESTAFF_PATCH_TAB_CONTEXT/ \\t/' \
    "$pce_fast_input_trace_patch" > "$pce_fast_input_trace_rendered"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$pce_fast_input_trace_rendered"
scripted_pce_input_patch="$repo/scripts/mednafen_1.32.1_theron_scripted_pce_input.patch"
scripted_pce_input_rendered="$build_root/theron-scripted-pce-input.rendered.patch"
sed -e 's/^FIRESTAFF_PATCH_BLANK_CONTEXT$/ /' \
    "$scripted_pce_input_patch" > "$scripted_pce_input_rendered"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$scripted_pce_input_rendered"
scripted_pce_fast_input_patch="$repo/scripts/mednafen_1.32.1_theron_scripted_pce_fast_input.patch"
scripted_pce_fast_input_rendered="$build_root/theron-scripted-pce-fast-input.rendered.patch"
sed 's/^FIRESTAFF_PATCH_BLANK_CONTEXT$/ /' \
    "$scripted_pce_fast_input_patch" > "$scripted_pce_fast_input_rendered"
git -C "$build_root/source" apply --recount --whitespace=nowarn \
    "$scripted_pce_fast_input_rendered"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_host_input_trace.patch"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_cd_transfer_trace.patch"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_cd_transfer_owner_trace.patch"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_cd_caller_trace.patch"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_main_ram_loader_trace.patch"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_main_ram_e009_window_trace.patch"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_main_ram_e009_critical_trace.patch"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_main_ram_e009_register_trace.patch"
adpcm_context_patch="$repo/scripts/mednafen_1.32.1_theron_adpcm_fifo_ram_trace_context.patch"
adpcm_context_rendered="$build_root/theron-adpcm-fifo-ram-trace.rendered.patch"
# The checked-in patch uses a visible token for unified-diff blank context so
# the repository's trailing-whitespace gate cannot erase the context byte.
sed 's/^FIRESTAFF_PATCH_BLANK_CONTEXT$/ /' "$adpcm_context_patch" > "$adpcm_context_rendered"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$adpcm_context_rendered"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_adpcm_playback_trace.patch"
main_ram_consumer_read_patch="$repo/scripts/mednafen_1.32.1_theron_main_ram_consumer_read_trace.patch"
main_ram_consumer_read_rendered="$build_root/theron-main-ram-consumer-read.rendered.patch"
sed 's/^FIRESTAFF_PATCH_BLANK_CONTEXT$/ /' "$main_ram_consumer_read_patch" \
    > "$main_ram_consumer_read_rendered"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$main_ram_consumer_read_rendered"
patch -d "$build_root/source" -p1 --batch --forward \
    < <(sed 's/^ FIRESTAFF_PATCH_BLANK_CONTEXT$/ /' \
        "$repo/scripts/mednafen_1.32.1_theron_main_ram_consumer_write_trace.patch")
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_e009_destination_consumer_trace.patch"
git -C "$build_root/source" apply --recount --whitespace=nowarn \
    "$repo/scripts/mednafen_1.32.1_theron_e009_destination_consumer_read.patch"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_e009_consumer_code_snapshot.patch"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_fifo_origin_main_ram_consumer_v2.patch"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_adpcm_fifo_direct_read_origin_fix.patch"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_state_autoload.patch"
git -C "$build_root/source" apply --recount --whitespace=nowarn \
    "$repo/scripts/mednafen_1.32.1_theron_vram_vce_snapshot.patch"
loader_write_patch="$repo/scripts/mednafen_1.32.1_theron_main_ram_loader_write_trace_v3.patch"
loader_write_rendered="$build_root/theron-main-ram-loader-write.rendered.patch"
sed \
    -e 's/^FIRESTAFF_PATCH_BLANK_CONTEXT$/ /' \
    -e $'s/^FIRESTAFF_PATCH_TAB_CONTEXT/ \t/' \
    "$loader_write_patch" > "$loader_write_rendered"
git -C "$build_root/source" apply --recount --whitespace=nowarn \
    "$loader_write_rendered"
ram_provenance_patch="$repo/scripts/mednafen_1.32.1_theron_ram_provenance_trace.patch"
ram_provenance_rendered="$build_root/theron-ram-provenance.rendered.patch"
sed \
    -e 's/^ FIRESTAFF_PATCH_BLANK_CONTEXT$/ /' \
    -e $'s/^ FIRESTAFF_PATCH_TAB_CONTEXT/ \t/' \
    -e $'s/^FIRESTAFF_PATCH_TAB_CONTEXT/ \t/' \
    "$ram_provenance_patch" \
    > "$ram_provenance_rendered"
git -C "$build_root/source" apply --recount --whitespace=nowarn \
    "$ram_provenance_rendered"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_ram_provenance_guard.patch"
single_write_patch="$repo/scripts/mednafen_1.32.1_theron_single_logical_write_fix.patch"
single_write_rendered="$build_root/theron-single-logical-write.rendered.patch"
if [[ "$pce_fast_enabled" != 1 ]]; then
    sed $'s/^FIRESTAFF_PATCH_TAB_CONTEXT/ \t/' "$single_write_patch" > "$single_write_rendered"
    patch -d "$build_root/source" -p1 --batch --forward --fuzz=0 \
        < "$single_write_rendered"
fi
vdc_io_patch="$repo/scripts/mednafen_1.32.1_theron_vdc_io_trace.patch"
vdc_io_rendered="$build_root/theron-vdc-io-trace.rendered.patch"
sed \
    -e 's/^FIRESTAFF_PATCH_BLANK_CONTEXT$/ /' \
    -e $'s/^FIRESTAFF_PATCH_VDC_WRITE_CONTEXT$/ \t       vce->WriteVDC(A \\& 0x80001FFF, V);/' \
    -e $'s/^FIRESTAFF_PATCH_VDC_BREAK_CONTEXT$/ \t       break;/' \
    "$vdc_io_patch" > "$vdc_io_rendered"
patch -d "$build_root/source" -p1 --batch --forward < "$vdc_io_rendered"
git -C "$build_root/source" apply --recount --whitespace=nowarn \
    "$repo/scripts/mednafen_1.32.1_theron_scsi_generation_vdc_trace.patch"
git -C "$build_root/source" apply \
    "$repo/scripts/mednafen_1.32.1_theron_file_select_vdc_snapshot.patch"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_file_select_scroll_driver_trace.patch"
git -C "$build_root/source" apply --recount --whitespace=nowarn \
    "$repo/scripts/mednafen_1.32.1_theron_game_main_ram_e009_destination_receipt.patch"
git -C "$build_root/source" apply --recount --whitespace=nowarn \
    "$repo/scripts/mednafen_1.32.1_theron_post_dungeon_ordinal_research.patch"
git -C "$build_root/source" apply --recount --whitespace=nowarn \
    "$repo/scripts/mednafen_1.32.1_theron_title_wait_input_research.patch"
git -C "$build_root/source" apply --recount --whitespace=nowarn \
    "$repo/scripts/mednafen_1.32.1_theron_drator_menu_route_research.patch"
git -C "$build_root/source" apply --recount --whitespace=nowarn \
    "$repo/scripts/mednafen_1.32.1_theron_save_manager_code_dump.patch"
instruction_pc_patch="$repo/scripts/mednafen_1.32.1_theron_pce_vdc_instruction_pc.patch"
instruction_pc_rendered="$build_root/theron-pce-vdc-instruction-pc.rendered.patch"
sed $'s/^FIRESTAFF_PATCH_TAB_CONTEXT/ \t/' "$instruction_pc_patch" \
    > "$instruction_pc_rendered"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$instruction_pc_rendered"
python3 "$repo/scripts/instrument_mednafen_theron_pce_vdc_instruction_pc.py" \
    "$build_root/source"
git -C "$build_root/source" apply --recount --whitespace=nowarn \
    "$repo/scripts/mednafen_1.32.1_theron_selected_record_consumer_trace.patch"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_cdda_command_trace.patch"
pce_fast_snapshot_patch="$repo/scripts/mednafen_1.32.1_theron_pce_fast_main_ram_snapshot.patch"
pce_fast_snapshot_rendered="$build_root/theron-pce-fast-main-ram-snapshot.rendered.patch"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_pce_fast_instruction_pc_trace.patch"
python3 "$repo/scripts/instrument_mednafen_theron_pce_fast_instruction_pc.py" \
    "$build_root/source"
if [[ "$pce_fast_vram_commit_trace" == 1 ]]; then
    pce_fast_vram_commit_patch="$repo/scripts/mednafen_1.32.1_theron_pce_fast_vram_commit_trace.patch"
    pce_fast_vram_commit_rendered="$build_root/theron-pce-fast-vram-commit.rendered.patch"
    sed $'s/^FIRESTAFF_PATCH_TAB_CONTEXT/ \\t/' \
        "$pce_fast_vram_commit_patch" > "$pce_fast_vram_commit_rendered"
    patch -d "$build_root/source" -p1 --batch --forward \
        < "$pce_fast_vram_commit_rendered"
fi
python3 "$repo/scripts/instrument_mednafen_theron_pce_fast_stage2_mpr1_probe.py" \
    "$build_root/source" \
    "$repo/scripts/mednafen_1.32.1_theron_pce_fast_stage2_mpr1_probe.patch"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_l4c46_mpr1_target_probe.patch"
sed 's/^ FIRESTAFF_PATCH_BLANK_CONTEXT$/ /' "$pce_fast_snapshot_patch" \
    > "$pce_fast_snapshot_rendered"
patch -d "$build_root/source" -p1 --batch --forward --fuzz=3 \
    < "$pce_fast_snapshot_rendered"
python3 "$repo/scripts/instrument_mednafen_theron_pce_fast_party_trace_budget.py" \
    "$build_root/source"
pce_fast_consumer_read_patch="$repo/scripts/mednafen_1.32.1_theron_pce_fast_main_ram_consumer_read.patch"
pce_fast_consumer_read_rendered="$build_root/theron-pce-fast-main-ram-consumer-read.rendered.patch"
sed 's/^FIRESTAFF_PATCH_BLANK_CONTEXT$/ /' "$pce_fast_consumer_read_patch" \
    > "$pce_fast_consumer_read_rendered"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$pce_fast_consumer_read_rendered"
bmt_write_patch="$repo/scripts/mednafen_1.32.1_theron_pce_fast_a1b7_bmt_write_trace.patch"
python3 "$repo/scripts/instrument_mednafen_theron_pce_fast_a1b7_bmt_write_trace.py" \
    "$build_root/source" "$bmt_write_patch"
git -C "$build_root/source" apply --recount --whitespace=nowarn \
    "$repo/scripts/mednafen_1.32.1_theron_stage2_mpr1_probe.patch"
git -C "$build_root/source" apply --recount --whitespace=nowarn \
    "$repo/scripts/mednafen_1.32.1_theron_pce_fast_stage2_selector_pc_trace.patch"
stage2_opcode_fetch_patch="$repo/scripts/mednafen_1.32.1_theron_pce_fast_stage2_opcode_fetch_trace.patch"
stage2_opcode_fetch_rendered="$build_root/theron-pce-fast-stage2-opcode-fetch.rendered.patch"
sed -e 's/^FIRESTAFF_PATCH_BLANK_CONTEXT$/ /' \
    -e $'s/^FIRESTAFF_PATCH_TAB_CONTEXT/ \\t/' "$stage2_opcode_fetch_patch" \
    > "$stage2_opcode_fetch_rendered"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$stage2_opcode_fetch_rendered"
pce_fast_3879_trace_patch="$repo/scripts/mednafen_1.32.1_theron_pce_fast_3879_indirect_target_trace.patch"
pce_fast_3879_trace_rendered="$build_root/theron-pce-fast-3879-indirect-target.rendered.patch"
sed $'s/^FIRESTAFF_PATCH_TAB_CONTEXT/ \\t/' "$pce_fast_3879_trace_patch" \
    > "$pce_fast_3879_trace_rendered"
git -C "$build_root/source" apply --recount --whitespace=nowarn \
    "$pce_fast_3879_trace_rendered"
git -C "$build_root/source" apply --recount --whitespace=nowarn \
    "$repo/scripts/mednafen_1.32.1_theron_pce_fast_44d2_runtime_code_window.patch"
python3 "$repo/scripts/instrument_mednafen_theron_pce_fast_skill_rank_trace.py" \
    "$build_root/source"
git -C "$build_root/source" apply --unidiff-zero --recount --whitespace=nowarn \
    "$repo/scripts/mednafen_1.32.1_theron_pce_fast_cd_ram_runtime_window_trace.patch"
target_write_patch="$repo/scripts/mednafen_1.32.1_theron_pce_fast_cd_ram_target_write_trace.patch"
target_write_rendered="$build_root/theron-pce-fast-cd-ram-target-write.rendered.patch"
sed 's/^FIRESTAFF_PATCH_BLANK_CONTEXT$/ /' "$target_write_patch" \
    > "$target_write_rendered"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$target_write_rendered"
shared_event_patch="$repo/scripts/mednafen_1.32.1_theron_pce_fast_cd_shared_event_sequence.patch"
shared_event_rendered="$build_root/theron-pce-fast-cd-shared-event.rendered.patch"
sed 's/^FIRESTAFF_PATCH_BLANK_CONTEXT$/ /' "$shared_event_patch" \
    > "$shared_event_rendered"
git -C "$build_root/source" apply --recount --whitespace=nowarn \
    "$shared_event_rendered"
writer_pc_trace_patch="$repo/scripts/mednafen_1.32.1_theron_pce_fast_cd_ram_writer_pc_trace.patch"
writer_pc_trace_rendered="$build_root/theron-pce-fast-cd-ram-writer-pc.rendered.patch"
sed 's/^ FIRESTAFF_PATCH_BLANK_CONTEXT$/ /' "$writer_pc_trace_patch" \
    > "$writer_pc_trace_rendered"
git -C "$build_root/source" apply --recount --whitespace=nowarn \
    "$writer_pc_trace_rendered"
fast_vdc_snapshot_patch="$repo/scripts/mednafen_1.32.1_theron_pce_fast_vdc_snapshot.patch"
fast_vdc_snapshot_rendered="$build_root/theron-pce-fast-vdc-snapshot.rendered.patch"
sed 's/^FIRESTAFF_PATCH_BLANK_CONTEXT$/ /' "$fast_vdc_snapshot_patch" \
    > "$fast_vdc_snapshot_rendered"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$fast_vdc_snapshot_rendered"
if ! awk '
    /TheronTraceInstructionPhysicalPC =/ { physical_pc_update = NR }
    /if\(Theron3879FastTargetStepsRemaining \|\|/ {
        if(!physical_pc_update || NR - physical_pc_update > 64) exit 1
        hook = NR
    }
    /TheronTraceStage2MPR1\(GetRealPC/ {
        if(hook && NR > hook) found = 1
    }
    END { if(!found) exit 1 }
' "$build_root/source/src/pce_fast/huc6280.cpp"; then
    printf '%s\n' 'FAIL: PCE Fast $3879 hook must follow the current instruction physical-PC update' >&2
    exit 1
fi
if ! awk '
    /Theron3879FastTargetOpcode =/ { in_target_trace = 1 }
    in_target_trace && /snprintf\(Theron3879FastRuntimeCodeWindow/ { sampled_runtime_window = NR }
    in_target_trace && /theron_3879_runtime_window logical_pc=/ {
        if (!sampled_runtime_window || sampled_runtime_window >= NR) exit 1
        runtime_window_logged = NR
    }
    in_target_trace && /theron_3879_step sequence=/ {
        if (!runtime_window_logged || runtime_window_logged >= NR) exit 1
        found = 1
        exit
    }
    END { if (!found) exit 1 }
' "$build_root/source/src/pce_fast/huc6280.cpp"; then
    printf '%s\n' 'FAIL: runtime code-window sampling is not inside the instruction trace record path' >&2
    exit 1
fi
theron_3879_trace_patch="$repo/scripts/mednafen_1.32.1_theron_3879_indirect_target_trace.patch"
theron_3879_trace_rendered="$build_root/theron-3879-indirect-target-trace.rendered.patch"
sed \
    -e $'s/^ FIRESTAFF_PATCH_TAB_CONTEXT/ \t/' \
    -e $'s/^FIRESTAFF_PATCH_TAB_CONTEXT/ \t/' \
    "$theron_3879_trace_patch" \
    > "$theron_3879_trace_rendered"
patch -d "$build_root/source" -p1 --batch --forward --fuzz=0 \
    < "$theron_3879_trace_rendered"

python3 "$repo/scripts/instrument_mednafen_theron_mouse_trace.py" \
    "$build_root/source"
python3 "$repo/scripts/instrument_mednafen_theron_movement_data_read_trace.py" \
    "$build_root/source"
if [[ "$pce_fast_snapshot" == 1 || "$pce_fast_vram_commit_trace" == 1 ]]; then
    python3 "$repo/scripts/instrument_mednafen_theron_pce_fast_movement_context_trace.py" \
        "$build_root/source"
fi
if [[ "$pce_fast_enabled" == 1 || "$pce_fast_snapshot" == 1 ||
      "$pce_fast_vram_commit_trace" == 1 || "$pce_fast_pointer_trace" == 1 ||
      "$pce_fast_huc6280_23ad_trace" == 1 ||
      "$pce_fast_code_ram_write_trace" == 1 || "$pce_fast_tia_trace" == 1 ]]; then
    python3 "$repo/scripts/instrument_mednafen_theron_pce_fast_frame_snapshot.py" \
        "$build_root/source"
fi
python3 "$repo/scripts/instrument_mednafen_theron_pce_fast_a1a9_init_trace.py" \
    "$build_root/source"
python3 "$repo/scripts/instrument_mednafen_theron_pce_fast_c852_fetch_trace.py" \
    "$build_root/source"
python3 "$repo/scripts/instrument_mednafen_theron_pce_fast_d349_follow_trace.py" \
    "$build_root/source"
python3 "$repo/scripts/instrument_mednafen_theron_pce_fast_d334_follow_trace.py" \
    "$build_root/source"
python3 "$repo/scripts/instrument_mednafen_theron_pce_fast_d365_follow_trace.py" \
    "$build_root/source"
if [[ "$pce_fast_huc6280_23ad_trace" == 1 ]]; then
    python3 "$repo/scripts/apply_mednafen_theron_huc6280_23ad_trace.py" \
        "$build_root/source"
fi
if ! awk '
    index($0, "b1 = RdAtPC();") { opcode_fetch = NR }
    index($0, "ADDCYC(CycTable[b1]);") { dispatch_cycle = NR }
    index($0, "a1a9_init_instruction sequence=") {
        trace_record = NR
    }
    END {
        if (!opcode_fetch || !dispatch_cycle || !trace_record ||
            opcode_fetch >= trace_record || trace_record >= dispatch_cycle) exit 1
    }
' "$build_root/source/src/pce_fast/huc6280.cpp"; then
    printf '%s\n' 'FAIL: A1A9 trace must sample the fetched opcode after existing trace calls and before dispatch' >&2
    exit 1
fi
if ! awk '
    index($0, "b1 = RdAtPC();") { opcode_fetch = NR }
    index($0, "const bool is_c852 = TheronTraceInstructionPC == 0xC852;") {
        trace_record = NR
    }
    index($0, "ADDCYC(CycTable[b1]);") { dispatch_cycle = NR }
    END {
        if (!opcode_fetch || !dispatch_cycle || !trace_record ||
            opcode_fetch >= trace_record || trace_record >= dispatch_cycle) exit 1
    }
' "$build_root/source/src/pce_fast/huc6280.cpp"; then
    printf '%s\n' 'FAIL: C852 trace must sample the fetched opcode after fetch and before dispatch' >&2
    exit 1
fi
python3 "$repo/scripts/instrument_mednafen_theron_pce_fast_drator_route.py" \
    "$build_root/source"
python3 "$repo/scripts/instrument_mednafen_theron_system_card_dispatch_trace.py" \
    "$build_root/source"
python3 "$repo/scripts/instrument_mednafen_theron_syscard_service_follow.py" \
    "$build_root/source"
python3 "$repo/scripts/instrument_mednafen_theron_syscard_compare_operands.py" \
    "$build_root/source"
python3 "$repo/scripts/instrument_mednafen_theron_syscard_return_follow.py" \
    "$build_root/source"
python3 "$repo/scripts/instrument_mednafen_theron_syscard_bootstrap_follow.py" \
    "$build_root/source"
python3 "$repo/scripts/instrument_mednafen_theron_syscard_decision_trace.py" \
    "$build_root/source"
python3 "$repo/scripts/instrument_mednafen_theron_syscard_status_trace.py" \
    "$build_root/source"
python3 "$repo/scripts/instrument_mednafen_theron_pce_fast_code_ram_write_trace.py" \
    "$build_root/source" \
    "$repo/scripts/mednafen_1.32.1_theron_pce_fast_code_ram_write_trace.patch"
python3 "$repo/scripts/instrument_mednafen_theron_pce_fast_main_ram_target_write_trace.py" \
    "$build_root/source" \
    "$repo/scripts/mednafen_1.32.1_theron_pce_fast_main_ram_target_write_trace.patch"
python3 "$repo/scripts/instrument_mednafen_theron_pce_fast_fifo_origin_receipt.py" \
    "$build_root/source"
patch -d "$build_root/source" -p1 --batch --forward \
    < "$repo/scripts/mednafen_1.32.1_theron_pce_fast_tia_transfer_trace.patch"
if [[ "$pce_fast_tia_trace" == 1 ]]; then
    patch -d "$build_root/source" -p1 --batch --forward \
        < "$repo/scripts/mednafen_1.32.1_theron_pce_fast_tia_zero_page_trace.patch"
    python3 "$repo/scripts/instrument_mednafen_theron_syscard_wait_flag_trace.py" \
        "$build_root/source"
fi
python3 "$repo/scripts/instrument_mednafen_theron_pce_fast_main_ram_consumer_direct_page.py" \
    "$build_root/source"
python3 "$repo/scripts/instrument_mednafen_theron_pce_fast_indirect_jump_trace.py" \
    "$build_root/source" \
    "$repo/scripts/mednafen_1.32.1_theron_pce_fast_indirect_jump_trace.patch"
python3 "$repo/scripts/instrument_mednafen_theron_pce_fast_indirect_jump_follow_trace.py" \
    "$build_root/source" \
    "$repo/scripts/theron_pce_fast_indirect_jump_follow_helpers.inc"
python3 "$repo/scripts/instrument_mednafen_theron_syscard_branch_successor.py" \
    "$build_root/source"
python3 "$repo/scripts/instrument_mednafen_theron_syscard_exchange_operands.py" \
    "$build_root/source"
python3 "$repo/scripts/instrument_mednafen_theron_syscard_callback_state_trace.py" \
    "$build_root/source"
python3 "$repo/scripts/instrument_mednafen_theron_syscard_io_ram_trace.py" \
    "$build_root/source"

if [[ "$pce_fast_causal_trace" == 1 ]]; then
    causal_rendered="$build_root/theron-pce-fast-causal-tia-vwr.rendered.patch"
    sed -e 's/^FIRESTAFF_PATCH_BLANK_CONTEXT$/ /' \
        -e 's/FIRESTAFF_PATCH_TRAILING_SPACE$/ /' \
        "$repo/scripts/mednafen_1.32.1_theron_pce_fast_causal_tia_vwr_trace.patch" \
        > "$causal_rendered"
    patch -d "$build_root/source" -p1 --batch --forward --fuzz=0 < "$causal_rendered"
fi

if [[ "$patch_only" == 1 ]]; then
    # Tests use the exact production patch order without paying for a rebuild.
    printf 'PASS: complete Theron Mednafen patch set applied to isolated source copy\n'
    exit 0
fi

# The FIFO-origin extension is capture-only. It carries raw LBA/offset/FIFO
# provenance into the CD-transfer receipt; it does not assign level, object,
# tile, palette, or viewport semantics and does not authorize runtime drawing.
# Older G4/FIFO-origin extensions target a different debugger hook and remain
# research-only.

# The released Mednafen tree carries generated Makefile.in files. Copying it
# into a fresh trace root can make make try to regenerate them, which would
# require the historical automake-1.16 toolchain. Keep the shipped generated
# inputs authoritative for this instrumented build. The source copy also makes
# configure.ac newer than the shipped configure, so preserve that generated
# input before running configure below.
# cp -R assigns the copy timestamp to every source file. In the shipped
# release tree that can make aclocal.m4 appear older than acinclude.m4, so
# make tries to regenerate both Autotools outputs even though this build has
# no Autotools toolchain installed. Treat the release-generated aclocal file
# as authoritative, then advance Makefile.in after its dependencies.
touch "$build_root/source/aclocal.m4"
touch "$build_root/source/configure"
find "$build_root/source" -name Makefile.in -exec touch {} +

cd "$build_root/source"
# The Firestaff hook reads PCE registers through Mednafen's debugger API.
# Enabling the legacy PCECD_DEBUG printf path breaks current 1.32.1 builds
# because that path does not include the HuCPU declaration.
if [[ "$(uname -s)" == Darwin && -n "$sdl2_prefix" ]]; then
    export LDFLAGS="${LDFLAGS:-} -Wl,-rpath,$sdl2_prefix/lib"
fi
configure_pce_fast=(--disable-pce-fast)
if [[ "$pce_fast_enabled" == 1 || "$pce_fast_snapshot" == 1 || "$pce_fast_vram_commit_trace" == 1 ||
      "$pce_fast_pointer_trace" == 1 ]]; then
    configure_pce_fast=(--enable-pce-fast)
fi
if [[ "$pce_fast_huc6280_23ad_trace" == 1 ]]; then
    configure_pce_fast=(--enable-pce-fast)
fi
if [[ "$pce_fast_code_ram_write_trace" == 1 || "$pce_fast_tia_trace" == 1 ]]; then
    configure_pce_fast=(--enable-pce-fast)
fi
# The PCE interpreter's unoptimized frame exceeds the default macOS emulator
# thread stack and faults in the stack probe on Apple Silicon. Keep an
# explicit caller-provided CXXFLAGS, but make ordinary capture builds usable.
mednafen_cxxflags=${CXXFLAGS:--O2}
if [[ "$pce_fast_vram_commit_trace" == 1 ]]; then
    mednafen_cxxflags="$mednafen_cxxflags -DFIRESTAFF_THERON_PCE_FAST_VRAM_COMMIT_TRACE_SUPPORT"
fi
CXXFLAGS="$mednafen_cxxflags" ./configure --prefix="$prefix" --disable-apple2 --disable-gb --disable-gba \
    --disable-lynx --disable-md --disable-nes --disable-ngp \
    "${configure_pce_fast[@]}" \
    --disable-pcfx --disable-psx --disable-sasplay --disable-sms --disable-snes \
    --disable-snes-faust --disable-ss --disable-ssfplay --disable-vb --disable-wswan \
    --without-libflac
build_jobs=1
if [[ -n ${FIRESTAFF_MEDNAFEN_BUILD_JOBS:-} ]]; then
    if [[ ! $FIRESTAFF_MEDNAFEN_BUILD_JOBS =~ ^[1-9][0-9]*$ ]]; then
        printf 'FAIL: FIRESTAFF_MEDNAFEN_BUILD_JOBS must be a positive integer\n' >&2
        exit 2
    fi
    build_jobs=$FIRESTAFF_MEDNAFEN_BUILD_JOBS
fi
build_jobs=${build_jobs:-1}
make -j"$build_jobs"
make install
"$repo/scripts/verify_theron_mednafen_sdl2_runtime.sh" "$prefix/bin/mednafen"
printf '%s\n' "$prefix/bin/mednafen"
