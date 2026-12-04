#!/usr/bin/env bash
set -euo pipefail

repo=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
patch_file=$repo/scripts/mednafen_1.32.1_theron_irq2_trace.patch
cd_register_patch_file=$repo/scripts/mednafen_1.32.1_theron_pcecd_trace.patch
input_patch_file=$repo/scripts/mednafen_1.32.1_theron_input_trace.patch
scripted_input_patch_file=$repo/scripts/mednafen_1.32.1_theron_scripted_pce_input.patch
state_patch_file=$repo/scripts/mednafen_1.32.1_theron_pcecd_state_trace.patch
input_state_patch_file=$repo/scripts/mednafen_1.32.1_theron_input_state_trace.patch
host_input_patch_file=$repo/scripts/mednafen_1.32.1_theron_host_input_trace.patch
transfer_patch_file=$repo/scripts/mednafen_1.32.1_theron_cd_transfer_trace.patch
transfer_owner_patch_file=$repo/scripts/mednafen_1.32.1_theron_cd_transfer_owner_trace.patch
caller_patch_file=$repo/scripts/mednafen_1.32.1_theron_cd_caller_trace.patch
execution_patch_file=$repo/scripts/mednafen_1.32.1_theron_post_stage2_execution_trace.patch
e009_patch_file=$repo/scripts/mednafen_1.32.1_theron_post_stage2_e009_trace.patch
e00f_patch_file=$repo/scripts/mednafen_1.32.1_theron_post_stage2_e00f_trace.patch
later_raw_patch_file=$repo/scripts/mednafen_1.32.1_theron_later_raw_sector_trace.patch
later_fifo_patch_file=$repo/scripts/mednafen_1.32.1_theron_later_fifo_generation_trace.patch
generation7_receipt_patch_file=$repo/scripts/mednafen_1.32.1_theron_generation7_fifo_ram_receipt.patch
main_ram_loader_patch_file=$repo/scripts/mednafen_1.32.1_theron_main_ram_loader_trace.patch
main_ram_e009_window_patch_file=$repo/scripts/mednafen_1.32.1_theron_main_ram_e009_window_trace.patch
main_ram_e009_critical_patch_file=$repo/scripts/mednafen_1.32.1_theron_main_ram_e009_critical_trace.patch
main_ram_e009_register_patch_file=$repo/scripts/mednafen_1.32.1_theron_main_ram_e009_register_trace.patch
main_ram_consumer_patch_file=$repo/scripts/mednafen_1.32.1_theron_main_ram_consumer_read_trace.patch
main_ram_consumer_write_patch_file=$repo/scripts/mednafen_1.32.1_theron_main_ram_consumer_write_trace.patch
fifo_origin_v2_patch_file=$repo/scripts/mednafen_1.32.1_theron_fifo_origin_main_ram_consumer_v2.patch
ram_provenance_patch_file=$repo/scripts/mednafen_1.32.1_theron_ram_provenance_trace.patch
ram_provenance_guard_patch_file=$repo/scripts/mednafen_1.32.1_theron_ram_provenance_guard.patch
vdc_instruction_pc_patch_file=$repo/scripts/mednafen_1.32.1_theron_pce_vdc_instruction_pc.patch
vram_vce_snapshot_patch_file=$repo/scripts/mednafen_1.32.1_theron_vram_vce_snapshot.patch
file_select_vdc_patch_file=$repo/scripts/mednafen_1.32.1_theron_file_select_vdc_snapshot.patch
file_select_scroll_driver_patch_file=$repo/scripts/mednafen_1.32.1_theron_file_select_scroll_driver_trace.patch
adpcm_fifo_ram_patch_file=$repo/scripts/mednafen_1.32.1_theron_adpcm_fifo_ram_trace.patch
adpcm_fifo_direct_read_patch_file=$repo/scripts/mednafen_1.32.1_theron_adpcm_fifo_direct_read_origin_fix.patch
main_ram_e009_dispatch_patch_file=$repo/scripts/mednafen_1.32.1_theron_main_ram_e009_dispatch_trace.patch
main_ram_e009_fifo_patch_file=$repo/scripts/mednafen_1.32.1_theron_main_ram_e009_fifo_trace.patch
g4_main_ram_read_patch_file=$repo/scripts/mednafen_1.32.1_theron_g4_main_ram_read_trace.patch
main_ram_e009_owner_patch_file=$repo/scripts/mednafen_1.32.1_theron_main_ram_e009_owner_trace.patch
main_ram_loader_write_patch_file=$repo/scripts/mednafen_1.32.1_theron_main_ram_loader_write_trace.patch
control_window_patch_file=$repo/scripts/mednafen_1.32.1_theron_main_ram_control_window_trace.patch
game_window_patch_file=$repo/scripts/mednafen_1.32.1_theron_main_ram_game_window_trace.patch
parameter_window_patch_file=$repo/scripts/mednafen_1.32.1_theron_parameter_window_trace.patch
fifo_origin_main_ram_receipt_patch_file=$repo/scripts/mednafen_1.32.1_theron_fifo_origin_main_ram_receipt.patch
fifo_origin_main_ram_consumer_patch_file=$repo/scripts/mednafen_1.32.1_theron_fifo_origin_main_ram_consumer.patch
main_ram_e009_return_patch_file=$repo/scripts/mednafen_1.32.1_theron_main_ram_e009_return_trace.patch
fifo_origin_patch_file=$repo/scripts/mednafen_1.32.1_theron_fifo_origin_trace.patch
later_generation_filter_patch_file=$repo/scripts/mednafen_1.32.1_theron_later_generation_filter.patch
origin_ram_receipt_patch_file=$repo/scripts/mednafen_1.32.1_theron_all_generation_origin_ram_receipt.patch
game_owned_origin_ram_receipt_patch_file=$repo/scripts/mednafen_1.32.1_theron_game_owned_origin_ram_receipt.patch
build_script=$repo/scripts/build_mednafen_theron_irq2_trace.sh
fast_ram_snapshot_patch_file=$repo/scripts/mednafen_1.32.1_theron_pce_fast_main_ram_snapshot.patch
fast_vdc_snapshot_patch_file=$repo/scripts/mednafen_1.32.1_theron_pce_fast_vdc_snapshot.patch
capture_script=$repo/scripts/capture_theron_mednafen_live_trace.sh
rng_consumer_patch_file=$repo/scripts/mednafen_1.32.1_theron_rng_consumer_trace.patch
vdc_io_patch_file=$repo/scripts/mednafen_1.32.1_theron_vdc_io_trace.patch

if ! grep -Fq 'i:29) printf' "$capture_script" ||
   ! grep -Fq 'ii:27) printf' "$capture_script" ||
   ! grep -Fq 'i:54) printf' "$capture_script" ||
   ! grep -Fq 'ii:55) printf' "$capture_script"; then
    printf 'FAIL: capture helper must support stable Z/X and explicit comma/period profiles\n' >&2
    exit 1
fi

if ! grep -Fq 'system_card_controller_result_memory_write logical=222d physical=%08x value=%02x' "$patch_file" ||
   ! grep -Fq 'cd_interface_raw_sector_read lba=%d bytes=2352 sector_fnv1a=%08x span_offset=0 span_bytes=32 span_fnv1a=%08x' "$patch_file" ||
   ! grep -Fq 'stage2_4090=%02x%02x%02x stage2_fc=%02x' "$patch_file" ||
   ! grep -Fq 'stage2_system_card_call pc=%04x return_pc=%04x target=%04x a=%02x x=%02x y=%02x p=%02x' "$patch_file" ||
   ! grep -Fq 'mpr0=%02x table=%02x%02x%02x%02x' "$patch_file" ||
   ! grep -Fq 'stage2_system_card_return pc=%04x call_pc=%04x a=%02x x=%02x y=%02x p=%02x' "$patch_file" ||
   ! grep -Fq 'logical_pc == 0x40cd || logical_pc == 0x40a4' "$patch_file" ||
   ! grep -Fq 'logical_pc == 0x40d0 || logical_pc == 0x40a7' "$patch_file" ||
   ! grep -Fq 'stage2_disassembly_pc=%04x instruction=%s' "$patch_file"; then
    printf 'FAIL: Mednafen patch no longer retains bounded System Card and Stage-2 evidence\n' >&2
    exit 1
fi

# A C escape in the patch must contain one backslash. Two produce a literal
# `\\n` in the capture and concatenate otherwise independent trace records.
if grep -Fq '\\n' "$patch_file"; then
    printf 'FAIL: Theron IRQ2 trace patch contains literal backslash-n output\n' >&2
    exit 1
fi

if ! grep -Fq 'trace_regs->Regs[6 + (logical_pc >> 13)]' "$patch_file" ||
   ! grep -Fq 'const uint32 trace_physical_pc = (trace_mpr << 13) | (logical_pc & 0x1fff)' "$patch_file" ||
   ! grep -Fq 'game_main_ram_e009_dispatch sequence=%u logical_pc=%04x physical_pc=%06x target=e009 a=%02x x=%02x y=%02x' "$patch_file" ||
   ! grep -Fq 'trace_physical_pc >= 0x1f0000 && trace_physical_pc < 0x1f8000' "$patch_file" ||
   grep -Fq 'if(PC >= 0x1f0000 && PC < 0x1f8000' "$patch_file" ||
   ! grep -Fq 'TheronIrq2TraceGameMainRamE009DispatchCount < 32' "$patch_file" ||
   ! grep -Fq 'MemPeek(logical_pc + 2, 1, true, true) & 0xff) == 0xe0' "$patch_file"; then
    printf 'FAIL: Mednafen patch no longer retains bounded game-main-RAM E009 control-edge evidence\n' >&2
    exit 1
fi

if ! grep -Fq 'pce_cd_register_read cpu_pc=%04x physical=%08x data=%02x peek=%u' "$state_patch_file" ||
   ! grep -Fq 'pce_cd_irq cpu_pc=%04x type=%04x port2=%02x port3=%02x' "$state_patch_file" ||
   ! grep -Fq '!PeekMode && (A & 0xf) <= 4' "$state_patch_file" ||
   ! grep -Fq 'source=mednafen-pce-instrumented-cd-state' "$state_patch_file"; then
    printf 'FAIL: Mednafen state patch no longer retains raw PCECD read/IRQ evidence\n' >&2
    exit 1
fi

if ! grep -Fq 'source=mednafen-pce-instrumented-input' "$input_patch_file" ||
   ! grep -Fq 'pce_input_port0 raw=%04x' "$input_patch_file" ||
   ! grep -Fq 'MDFN_de16lsb(data_ptr[0])' "$input_patch_file"; then
    printf 'FAIL: Mednafen input patch no longer retains raw port-0 evidence\n' >&2
    exit 1
fi
if ! grep -Fq 'TheronIrq2TraceRngWindowStep++, logical_pc, trace_physical_pc' "$rng_consumer_patch_file" ||
   grep -Fq 'TheronIrq2TraceRngWindowStep++, logical_pc, PC' "$rng_consumer_patch_file"; then
    printf 'FAIL: RNG consumer trace must use the MPR-derived physical HuC6280 PC\n' >&2
    exit 1
fi
if ! grep -Fq 'source=mednafen-pce-instrumented-rng-generator-context-v1' "$rng_consumer_patch_file" ||
   ! grep -Fq 'bytes=8192 hex=' "$rng_consumer_patch_file" ||
   ! grep -Fq 'caller_bytes=32 caller_hex=' "$rng_consumer_patch_file" ||
   ! grep -Fq 'MemPeek(0x2000u + ram_offset' "$rng_consumer_patch_file"; then
    printf 'FAIL: RNG capture patch must preserve the full authentic main-RAM context at each entry\n' >&2
    exit 1
fi
if ! grep -Fq 'FIRESTAFF_THERON_REPLAY_INPUT_SCRIPT' "$scripted_input_patch_file" ||
   ! grep -Fq 'source=mednafen-pce-scripted-input' "$scripted_input_patch_file" ||
   ! grep -Fq 'scripted_pce_input_plan valid=%u events=%u' "$scripted_input_patch_file" ||
   ! grep -Fq 'scripted_pce_input_event frame=%u key=%s mask=%04x' "$scripted_input_patch_file" ||
   ! grep -Fq 'scripted_pce_input_apply frame=%u physical=%04x scripted=%04x combined=%04x' "$scripted_input_patch_file" ||
   ! grep -Fq 'theron_script_trace_frame = ++theron_script_frame;' "$scripted_input_patch_file" ||
   ! grep -Fq 'theron_script_trace_frame == start' "$scripted_input_patch_file" ||
   ! grep -Fq 'cursor = next ? next + 1 : at + strlen(at);' "$scripted_input_patch_file" ||
   ! grep -Fq 'devices[i]->Update(data_ptr[i]);' "$scripted_input_patch_file" ||
   ! grep -Fq 'MDFN_en16lsb(data_ptr[0], physical_mask | scripted_mask);' "$scripted_input_patch_file" ||
   ! grep -Fq 'MDFN_en16lsb(data_ptr[0], physical_mask);' "$scripted_input_patch_file"; then
    printf 'FAIL: scripted PCE input patch no longer retains explicit replay provenance\n' >&2
    exit 1
fi

update_line=$(grep -nF 'devices[i]->Update(data_ptr[i]);' "$scripted_input_patch_file" | head -n1 | cut -d: -f1)
overlay_line=$(grep -nF 'MDFN_en16lsb(data_ptr[0], physical_mask | scripted_mask);' "$scripted_input_patch_file" | head -n1 | cut -d: -f1)
restore_line=$(grep -nF 'MDFN_en16lsb(data_ptr[0], physical_mask);' "$scripted_input_patch_file" | head -n1 | cut -d: -f1)
apply_trace_line=$(grep -nF 'scripted_pce_input_apply frame=%u physical=%04x scripted=%04x combined=%04x' "$scripted_input_patch_file" | head -n1 | cut -d: -f1)
if [[ -z $update_line || -z $overlay_line || -z $restore_line ||
      -z $apply_trace_line || $overlay_line -ge $update_line ||
      $restore_line -le $update_line || $apply_trace_line -le $update_line ]]; then
    printf 'FAIL: scripted PCE input must be latched by the device update and restored afterward\n' >&2
    exit 1
fi
if ! grep -Fq "key[0] == 'i') return 0x0001" "$scripted_input_patch_file" ||
   ! grep -Fq 'strncmp(key, "ii", 2)) return 0x0002' "$scripted_input_patch_file" ||
   ! grep -Fq 'strncmp(key, "select", 6)) return 0x0004' "$scripted_input_patch_file" ||
   ! grep -Fq 'strncmp(key, "run", 3)) return 0x0008' "$scripted_input_patch_file" ||
   ! grep -Fq 'strncmp(key, "up", 2)) return 0x0010' "$scripted_input_patch_file" ||
   ! grep -Fq 'strncmp(key, "right", 5)) return 0x0020' "$scripted_input_patch_file" ||
   ! grep -Fq 'strncmp(key, "down", 4)) return 0x0040' "$scripted_input_patch_file" ||
   ! grep -Fq 'strncmp(key, "left", 4)) return 0x0080' "$scripted_input_patch_file" ||
   ! grep -Fq 'strncmp(key, "run", 3)) return 0x0008' "$scripted_input_patch_file" ||
   grep -Fq "key[0] == 'i') return 0x1000" "$scripted_input_patch_file"; then
    printf 'FAIL: scripted PCE input masks must follow Mednafen PCE_GamepadIDII vector order\n' >&2
    exit 1
fi
if ! grep -Fq 'pce_input_read frame=%u cpu_pc=%04x register=%04x raw=%04x sel=%u clr=%u index=%u' "$input_state_patch_file" ||
   ! grep -Fq 'pce_input_write frame=%u cpu_pc=%04x register=%04x data=%02x sel_before=%u clr_before=%u index=%u' "$input_state_patch_file"; then
    printf 'FAIL: Mednafen input-state patch no longer retains raw port transaction evidence\n' >&2
    exit 1
fi

input_read_hunk_lines=$(awk '
    /^@@ -268,0 \+269,36 @@$/ { in_hunk = 1; next }
    in_hunk && /^@@/ { exit }
    in_hunk && /^\+/ { count++ }
    END { print count + 0 }
' "$input_state_patch_file")
if [[ "$input_read_hunk_lines" != 36 ]]; then
    printf 'FAIL: Mednafen input-state read hunk must declare and contain 36 added lines\n' >&2
    exit 1
fi

input_write_hunk_lines=$(awk '
    /^@@ -294,0 \+323,32 @@$/ { in_hunk = 1; next }
    in_hunk && /^@@/ { exit }
    in_hunk && /^\+/ { count++ }
    END { print count + 0 }
' "$input_state_patch_file")
if [[ "$input_write_hunk_lines" != 32 ]]; then
    printf 'FAIL: Mednafen input-state write hunk must declare and contain 32 added lines\n' >&2
    exit 1
fi
if ! grep -Fq 'source=mednafen-host-input-events' "$host_input_patch_file" ||
   ! grep -Fq 'host_sdl_event type=%u' "$host_input_patch_file" ||
   ! grep -Fq 'host_window_event event=%u' "$host_input_patch_file" ||
   ! grep -Fq 'host_focus_state have=%u' "$host_input_patch_file" ||
   ! grep -Fq 'host_key_event type=%s scancode=%u repeat=%u' "$host_input_patch_file" ||
   ! grep -Fq 'TheronHostInputTraceCount >= 4096' "$host_input_patch_file"; then
    printf 'FAIL: Mednafen host-input patch no longer retains raw SDL key-event evidence\n' >&2
    exit 1
fi
if ! grep -Fq 'scsi_read_command generation=%u start_lba=%u sector_count=%u' "$transfer_patch_file" ||
   ! grep -Fq 'scsi_read_sector_binding generation=%u start_lba=%u sector_count=%u lba=%d sector_index=%u' "$transfer_patch_file" ||
   ! grep -Fq 'pce_cd_data_read cpu_pc=%04x data=%02x' "$transfer_patch_file" ||
   ! grep -Fq 'pce_cd_data_destination_candidate reader_pc=%04x writer_pc=%04x logical_destination=%04x physical=%08x read_value=%02x stored_value=%02x' "$transfer_patch_file" ||
   ! grep -Fq 'if(read_value != stored_value)' "$transfer_patch_file" ||
   ! grep -Fq 'TheronPCECDTraceDiscardDataReadOnNonMainRAMWrite' "$transfer_patch_file" ||
   ! grep -Fq 'TheronPCECDTraceTakeDataRead' "$transfer_patch_file"; then
    printf 'FAIL: Mednafen transfer patch no longer retains bounded SCSI/FIFO/RAM receipts\n' >&2
    exit 1
fi
if ! grep -Fq 'pce_cd_fifo_read transport=adpcm source_lba=%u source_offset=%u' "$adpcm_fifo_ram_patch_file" ||
   ! grep -Fq 'pce_cd_adpcm_ram_write source_lba=%u source_offset=%u' "$adpcm_fifo_ram_patch_file" ||
   ! grep -Fq 'pce_cd_adpcm_ram_read_prepare source_lba=%u source_offset=%u' "$adpcm_fifo_ram_patch_file" ||
   ! grep -Fq 'pce_cd_adpcm_cpu_read source_lba=%u source_offset=%u' "$adpcm_fifo_ram_patch_file" ||
   ! grep -Fq 'TheronPCECDAdpcmDMAReadActive = true' "$adpcm_fifo_ram_patch_file"; then
    printf 'FAIL: ADPCM FIFO/RAM patch no longer retains byte-exact CD-to-game transfer evidence\n' >&2
    exit 1
fi
if ! grep -Fq 'TheronPCECDDataReadHasOrigin = SCSICD_GetLastDataOrigin' "$adpcm_fifo_direct_read_patch_file" ||
   ! grep -Fq 'TheronPCECDDataReadFifoSequence' "$adpcm_fifo_direct_read_patch_file"; then
    printf 'FAIL: direct PCE-CD data reads must retain authenticated FIFO origin\n' >&2
    exit 1
fi
if ! grep -Fq 'scsi_read_command generation=%u opcode=%02x cdb=%02x%02x%02x%02x%02x%02x start_lba=%u sector_count=%u' "$caller_patch_file" ||
   ! grep -Fq 'pce_cd_register_write cpu_pc=%04x physical=%08x data=%02x' "$caller_patch_file" ||
   ! grep -Fq '(physAddr & 0xf) == 1 && theron_cd_register_trace_count < 4096' "$caller_patch_file"; then
    printf 'FAIL: Mednafen caller patch no longer retains CDB and CPU-PC evidence\n' >&2
    exit 1
fi
if ! grep -Fq 'post_stage2_execution_page logical_pc=%04x physical_pc=%08x physical_page=%04x' "$execution_patch_file" ||
   ! grep -Fq 'TheronIrq2TracePostStage2PhysicalPageSeen[8192]' "$execution_patch_file"; then
    printf 'FAIL: Mednafen execution patch no longer retains bounded post-stage2 physical-page evidence\n' >&2
    exit 1
fi
if ! grep -Fq 'stage2_callee_sample sequence=%u pc=%04x physical_pc=%08x mpr=%02x' "$execution_patch_file" ||
   ! grep -Fq 'TheronIrq2TraceStage2CalleeSamples < 4096' "$execution_patch_file" ||
   ! grep -Fq 'FIRESTAFF_THERON_STAGE2_CALLEE_TRACE' "$execution_patch_file" ||
   ! grep -Fq 'source=mednafen-pce-instrumented-stage2-callee-v1' "$execution_patch_file" ||
   ! grep -Fq 'fprintf(TheronIrq2TraceStage2CalleeTrace' "$execution_patch_file" ||
   ! grep -Fq 'if(TheronIrq2TraceStage2CalleeTrace &&' "$execution_patch_file" ||
   grep -Fq 'TheronIrq2Trace->print_format("stage2_callee_sample' "$execution_patch_file" ||
   ! grep -Fq 'MemPeek(0x58e0u + buffer_offset' "$execution_patch_file" ||
   ! grep -Fq 'ram_5e16_5e29=' "$execution_patch_file" ||
   ! grep -Fq 'return_pc=%04x status_3b69=%02x' "$execution_patch_file"; then
    printf 'FAIL: Mednafen execution patch must retain bounded Stage-2 callee RAM/buffer provenance\n' >&2
    exit 1
fi
if ! grep -Fq 'post_stage2_non_system_card_e009_call caller_pc=%04x physical_pc=%08x record=%06x destination=%04x destination_mode=%02x' "$e009_patch_file" ||
   ! grep -Fq 'TheronIrq2TracePostStage2NonSystemCardE009Count < 16' "$e009_patch_file"; then
    printf 'FAIL: Mednafen e009 patch no longer retains bounded non-System-Card caller evidence\n' >&2
    exit 1
fi
if ! grep -Fq 'post_stage2_non_system_card_e00f_call caller_pc=%04x physical_pc=%08x a=%02x x=%02x y=%02x record=%06x destination=%04x destination_mode=%02x' "$e00f_patch_file" ||
   ! grep -Fq 'TheronIrq2TracePostStage2NonSystemCardE00FCount < 16' "$e00f_patch_file"; then
    printf 'FAIL: Mednafen e00f patch no longer retains bounded non-System-Card caller evidence\n' >&2
    exit 1
fi
if ! grep -Fq 'if(ok && trace_count < 4096)' "$later_raw_patch_file"; then
    printf 'FAIL: later raw-sector patch no longer retains the bounded extended SCSI witness window\n' >&2
    exit 1
fi
if ! grep -Fq 'FIRESTAFF_THERON_FILE_SELECT_VDC_TRACE' "$file_select_vdc_patch_file" ||
   ! grep -Fq 'fclose(sat_file);' "$vram_vce_snapshot_patch_file" ||
   ! grep -Fq 'if(ram_file) fclose(ram_file);' "$vram_vce_snapshot_patch_file" ||
   grep -Fq '+ fclose(sat_file);' "$file_select_vdc_patch_file" ||
   grep -Fq '+ if(ram_file) fclose(ram_file);' "$file_select_vdc_patch_file" ||
   ! grep -Fq 'TheronGraphicsSnapshotFrameEnd = ~0U;' "$file_select_vdc_patch_file" ||
   ! grep -Fq 'const unsigned sequence = file_select_vdc_count++;' "$file_select_vdc_patch_file" ||
   ! grep -Fq 'if(file_select_vdc_count == 525)' "$file_select_vdc_patch_file" ||
   ! grep -Fq 'TheronFileSelectVDCSnapshotPending = true' "$file_select_vdc_patch_file" ||
   ! grep -Fq 'TheronGraphicsSnapshotDumped = false' "$file_select_vdc_patch_file" ||
   ! grep -Fq 'FIRESTAFF_THERON_FRAME_END_SNAPSHOT_FRAME' "$file_select_vdc_patch_file" ||
   ! grep -Fq 'snapshot_frame_end=%u' "$file_select_vdc_patch_file" ||
   ! grep -Fq 'TheronMaybeDumpFrameEndSnapshot();' "$file_select_vdc_patch_file" ||
   ! grep -Fq 'mednafen_1.32.1_theron_file_select_vdc_snapshot.patch' \
       "$repo/scripts/build_mednafen_theron_irq2_trace.sh"; then
    printf 'FAIL: file-select VDC patch no longer composes with the shared snapshot helper\n' >&2
    exit 1
fi
if ! grep -Fq 'FIRESTAFF_THERON_FILE_SELECT_DRIVER_CODE_SNAPSHOT' "$file_select_scroll_driver_patch_file" ||
   ! grep -Fq 'FIRESTAFF_THERON_FILE_SELECT_DRIVER_RAM_SNAPSHOT' "$file_select_scroll_driver_patch_file" ||
   ! grep -Fq 'FIRESTAFF_THERON_FILE_SELECT_SCROLL_RAM_TRACE' "$file_select_scroll_driver_patch_file" ||
   ! grep -Fq 'FIRESTAFF_THERON_FILE_SELECT_SCROLL_CONTROL_TRACE' "$file_select_scroll_driver_patch_file" ||
   ! grep -Fq 'mednafen_1.32.1_theron_file_select_scroll_driver_trace.patch' "$build_script"; then
    printf 'FAIL: file-select scroll-driver patch no longer retains code, RAM, and countdown evidence\n' >&2
    exit 1
fi
if ! grep -Fq 'pce_cd_data_read cpu_pc=%04x data=%02x scsi_generation=%u' "$later_fifo_patch_file" ||
   ! grep -Fq 'TheronSCSITraceCurrentReadGeneration' "$later_fifo_patch_file"; then
    printf 'FAIL: later FIFO patch no longer binds data reads to SCSI generations\n' >&2
    exit 1
fi
if ! grep -Fq 'pce_cd_fifo_read generation=%u fifo_sequence=%llu reader_pc=%04x value=%02x' "$generation7_receipt_patch_file" ||
   ! grep -Fq 'pce_cd_fifo_destination_receipt generation=%u fifo_sequence=%llu reader_pc=%04x logical_destination=%04x physical_destination=%06x value=%02x' "$generation7_receipt_patch_file" ||
   ! grep -Fq 'TheronPCECDTraceDataWrite(address, physical_address, V);' "$generation7_receipt_patch_file" ||
   ! grep -Fq 'TheronPCECDTraceDiscardDataReadOnNonMainRAMWrite(physical_address);' "$generation7_receipt_patch_file" ||
   ! grep -Fq 'pce_cd_fifo_store_mismatch generation=%u fifo_sequence=%llu' "$generation7_receipt_patch_file" ||
   ! grep -Fq 'TheronPCECDTracePostGeneration7RAMWrite(address, physical_address, V, writer_pc,' "$generation7_receipt_patch_file" ||
   ! grep -Fq 'generation7_fifo_window_complete fifo_sequence=%llu' "$generation7_receipt_patch_file" ||
   ! grep -Fq 'post_generation7_main_ram_write writer_pc=%04x writer_physical_pc=%06x' "$generation7_receipt_patch_file" ||
   ! grep -Fq 'TheronPCECDFifoReceiptCapacity = 65536' "$generation7_receipt_patch_file" ||
   ! grep -Fq 'TheronSCSITraceCurrentReadGeneration() >= 7' "$generation7_receipt_patch_file" ||
   ! grep -Fq 'TheronSCSITraceCurrentReadGeneration() <= 10' "$generation7_receipt_patch_file"; then
    printf 'FAIL: later FIFO receipt patch no longer preserves an untruncated CPU-write binding\n' >&2
    exit 1
fi
if ! grep -Fq 'main_ram_loader_jsr logical_pc=%04x physical_pc=%06x target=%04x a=%02x x=%02x y=%02x' "$main_ram_loader_patch_file" ||
   ! grep -Fq 'main_ram_loader_e009_dispatch logical_pc=%04x physical_pc=%06x a=%02x x=%02x y=%02x' "$main_ram_loader_patch_file" ||
   ! grep -Fq 'if(first == 0xe009)' "$main_ram_loader_patch_file" ||
   ! grep -Fq 'main_ram_loader_call_entry caller_logical_pc=%04x caller_physical_pc=%06x target=%04x logical_pc=%04x physical_pc=%06x opcode=%02x' "$main_ram_loader_patch_file" ||
   ! grep -Fq 'main_ram_loader_entry_next entry_logical_pc=%04x entry_physical_pc=%06x logical_pc=%04x physical_pc=%06x opcode=%02x' "$main_ram_loader_patch_file" ||
   ! grep -Fq 'main_ram_loader_entry_successor_next successor_logical_pc=%04x successor_physical_pc=%06x logical_pc=%04x physical_pc=%06x opcode=%02x' "$main_ram_loader_patch_file" ||
   ! grep -Fq 'main_ram_loader_bra logical_pc=%04x physical_pc=%06x target=%04x displacement=%02x' "$main_ram_loader_patch_file" ||
   ! grep -Fq 'main_ram_loader_bra_target source_logical_pc=%04x source_physical_pc=%06x target=%04x logical_pc=%04x physical_pc=%06x opcode=%02x' "$main_ram_loader_patch_file" ||
   ! grep -Fq 'main_ram_loader_bra_target_jsr branch_target=%04x branch_target_physical_pc=%06x logical_pc=%04x physical_pc=%06x target=%04x' "$main_ram_loader_patch_file" ||
   ! grep -Fq 'main_ram_loader_rts logical_pc=%04x physical_pc=%06x' "$main_ram_loader_patch_file" ||
   ! grep -Fq 'main_ram_loader_post_rts source_logical_pc=%04x source_physical_pc=%06x logical_pc=%04x physical_pc=%06x opcode=%02x' "$main_ram_loader_patch_file" ||
   ! grep -Fq 'main_ram_loader_block_transfer logical_pc=%04x physical_pc=%06x operation=%s source=%04x destination=%04x length=%04x' "$main_ram_loader_patch_file" ||
   ! grep -Fq 'source=mednafen-pce-instrumented-main-ram-loader' "$main_ram_loader_patch_file" ||
   ! grep -Fq 'FIRESTAFF_THERON_MAIN_RAM_LOADER_TRACE' "$main_ram_loader_patch_file" ||
   ! grep -Fq 'physical_pc >= 0x1f0000 && physical_pc < 0x1f8000' "$main_ram_loader_patch_file"; then
    printf 'FAIL: main-RAM loader patch no longer retains bounded executed control evidence\n' >&2
    exit 1
fi
if grep -Fq 'source=mednafen-pce-instrumented-main-ram-loader\\n' "$main_ram_loader_patch_file" ||
   grep -Fq 'main_ram_loader_bra_target source_logical_pc=%04x source_physical_pc=%06x target=%04x logical_pc=%04x physical_pc=%06x opcode=%02x\\n' "$main_ram_loader_patch_file" ||
   grep -Fq 'main_ram_loader_bra_target_jsr branch_target=%04x branch_target_physical_pc=%06x logical_pc=%04x physical_pc=%06x target=%04x\\n' "$main_ram_loader_patch_file"; then
    printf 'FAIL: main-RAM loader trace patch contains literal backslash-n output\n' >&2
    exit 1
fi
if ! grep -Fq 'main_ram_e009_enter sequence=%u logical_pc=%04x physical_pc=%06x return_pc=%04x a=%02x x=%02x y=%02x' "$main_ram_e009_window_patch_file" ||
   ! grep -Fq 'main_ram_e009_data_read sequence=%u cpu_pc=%04x physical_pc=%06x data=%02x' "$main_ram_e009_window_patch_file" ||
   ! grep -Fq 'main_ram_e009_return sequence=%u expected_return_pc=%04x logical_pc=%04x physical_pc=%06x matched=%u' "$main_ram_e009_window_patch_file" ||
   ! grep -Fq 'if(lastop == 0x20 && first == 0xe009)' "$main_ram_e009_window_patch_file" ||
   ! grep -Fq 'TheronPCECDTraceMainRAME009MainRAMStep(PC, physical_pc)' "$main_ram_e009_window_patch_file"; then
    printf 'FAIL: main-RAM e009 window patch no longer retains bounded PCECD read and return evidence\n' >&2
    exit 1
fi
if grep -Fq '\\n' "$main_ram_e009_window_patch_file"; then
    printf 'FAIL: main-RAM e009 window patch contains literal backslash-n output\n' >&2
    exit 1
fi
if ! grep -Fq 'TheronPCECDCriticalTraceCount >= 128' "$main_ram_e009_critical_patch_file" ||
   ! grep -Fq 'TheronTracePCECDCriticalState("main_ram_e009_enter' "$main_ram_e009_critical_patch_file" ||
   ! grep -Fq 'TheronTracePCECDCriticalState("main_ram_e009_data_read' "$main_ram_e009_critical_patch_file" ||
   ! grep -Fq 'TheronTracePCECDCriticalState("main_ram_e009_return' "$main_ram_e009_critical_patch_file"; then
    printf 'FAIL: main-RAM e009 priority trace no longer bypasses the generic CD-state cap\n' >&2
    exit 1
fi
if ! grep -Fq 'TheronPCECDMainRAME009Active && (physAddr & 0xf) <= 4' "$main_ram_e009_register_patch_file" ||
   ! grep -Fq 'main_ram_e009_register_write sequence=%u cpu_pc=%04x physical_pc=%06x port=%u data=%02x' "$main_ram_e009_register_patch_file" ||
   ! grep -Fq 'TheronPCECDMainRAME009Sequence' "$main_ram_e009_register_patch_file"; then
    printf 'FAIL: main-RAM e009 register trace no longer preserves call-bounded CD-control provenance\n' >&2
    exit 1
fi
if ! grep -Fq 'main_ram_loader_e009_dispatch sequence=%u logical_pc=%04x physical_pc=%06x a=%02x x=%02x y=%02x' "$main_ram_e009_dispatch_patch_file" ||
   ! grep -Fq 'if(lastop == 0x20 && first == 0xe009)' "$main_ram_e009_dispatch_patch_file" ||
   ! grep -Fq 'TheronPCECDTraceMainRAMLoaderE009Call' "$main_ram_e009_dispatch_patch_file"; then
    printf 'FAIL: main-RAM e009 dispatch patch no longer retains direct PCECD receipt\n' >&2
    exit 1
fi
if ! grep -Fq 'main_ram_e009_fifo_read dispatch_sequence=%u generation=%u fifo_sequence=%llu reader_pc=%04x value=%02x' "$main_ram_e009_fifo_patch_file" ||
   ! grep -Fq 'if(TheronPCECDMainRAMLoaderE009Active)' "$main_ram_e009_fifo_patch_file"; then
    printf 'FAIL: main-RAM e009 FIFO patch no longer retains dispatch-bounded FIFO evidence\n' >&2
    exit 1
fi
if ! grep -Fq 'g4_main_ram_read sequence=%u logical_address=%04x physical_address=%06x value=%02x reader_pc=%04x reader_physical_pc=%06x' "$g4_main_ram_read_patch_file" ||
   ! grep -Fq 'physical_address >= 0x1f0256 && physical_address <= 0x1f0259' "$g4_main_ram_read_patch_file"; then
    printf 'FAIL: G4 main-RAM read patch no longer retains exact CPU-read evidence\n' >&2
    exit 1
fi
if ! grep -Fq 'main_ram_e009_fifo_destination dispatch_sequence=%u generation=%u fifo_sequence=%llu' "$main_ram_e009_owner_patch_file" ||
   ! grep -Fq 'writer_physical_pc=%06x' "$main_ram_e009_owner_patch_file"; then
    printf 'FAIL: main-RAM e009 owner patch no longer retains writer provenance\n' >&2
    exit 1
fi
if ! grep -Fq 'main_ram_loader_write sequence=%u dispatch_sequence=%u logical_destination=%04x physical_destination=%06x value=%02x writer_pc=%04x writer_physical_pc=%06x' "$main_ram_loader_write_patch_file" ||
   ! grep -Fq 'writer_physical_pc < 0x1f0000 || writer_physical_pc >= 0x1f8000' "$main_ram_loader_write_patch_file"; then
    printf 'FAIL: main-RAM loader write patch no longer retains game-code ownership evidence\n' >&2
    exit 1
fi
if ! grep -Fq 'main_ram_control_read sequence=%u logical_address=%04x physical_address=%06x value=%02x reader_pc=%04x reader_physical_pc=%06x' "$control_window_patch_file" ||
   ! grep -Fq 'physical_address >= 0x1f01f7 && physical_address <= 0x1f01fb' "$control_window_patch_file" ||
   ! grep -Fq 'main_ram_game_window_read sequence=%u logical_address=%04x physical_address=%06x value=%02x reader_pc=%04x reader_physical_pc=%06x' "$game_window_patch_file" ||
   ! grep -Fq 'physical_address >= 0x1f1000 && physical_address <= 0x1f1007' "$game_window_patch_file"; then
    printf 'FAIL: main-RAM window patches no longer retain bounded reader provenance\n' >&2
    exit 1
fi
if ! grep -Fq 'main_ram_parameter_window_read sequence=%u logical_address=%04x physical_address=%06x value=%02x reader_pc=%04x reader_physical_pc=%06x' "$parameter_window_patch_file" ||
   ! grep -Fq 'physical_address >= 0x1f01e5 && physical_address <= 0x1f01e7' "$parameter_window_patch_file" ||
   ! grep -Fq 'TheronPCECDParameterWindowReadCount >= 128' "$parameter_window_patch_file"; then
    printf 'FAIL: parameter-window patch no longer retains bounded lookup provenance\n' >&2
    exit 1
fi
if ! grep -Fq 'pce_cd_fifo_origin_main_ram_receipt generation=%u source_lba=%u source_offset=%u' "$fifo_origin_main_ram_receipt_patch_file" ||
   ! grep -Fq 'receipt->source_known = TheronPCECDDataReadHasOrigin' "$fifo_origin_main_ram_receipt_patch_file" ||
   ! grep -Fq 'physical_destination >= 0x1f0000 && physical_destination < 0x1f8000' "$fifo_origin_main_ram_receipt_patch_file"; then
    printf 'FAIL: FIFO-origin main-RAM receipt patch no longer retains byte-exact CPU provenance\n' >&2
    exit 1
fi
if ! grep -Fq 'pce_cd_fifo_origin_main_ram_consumer sequence=%u generation=%u source_lba=%u source_offset=%u' "$fifo_origin_main_ram_consumer_patch_file" ||
   ! grep -Fq 'reader_physical_pc < 0x1f0000 || reader_physical_pc >= 0x1f8000' "$fifo_origin_main_ram_consumer_patch_file" ||
   ! grep -Fq 'origin->valid = false' "$fifo_origin_main_ram_consumer_patch_file"; then
    printf 'FAIL: FIFO-origin consumer patch no longer requires a fresh game-owned reader\n' >&2
    exit 1
fi
if ! grep -Fq 'main_ram_loader_e009_return sequence=%u logical_pc=%04x physical_pc=%06x' "$main_ram_e009_return_patch_file" ||
   ! grep -Fq 'TheronPCECDMainRAMLoaderE009ReturnLogicalPC = logical_pc + 3' "$main_ram_e009_return_patch_file" ||
   ! grep -Fq 'TheronPCECDTraceMainRAMLoaderE009Return(PC, physical_pc)' "$main_ram_e009_return_patch_file"; then
    printf 'FAIL: main-RAM e009 return patch no longer retains exact CPU continuity\n' >&2
    exit 1
fi
if ! grep -Fq 'pce_cd_data_origin sequence=%u cpu_pc=%04x port=%04x source_generation=%u source_lba=%u source_offset=%u data=%02x' "$fifo_origin_patch_file" ||
   ! grep -Fq 'TheronSCSITraceCurrentDataOrigin' "$fifo_origin_patch_file" ||
   ! grep -Fq 'TheronSCSITraceQueueDataOrigin(true, source_lba' "$fifo_origin_patch_file"; then
    printf 'FAIL: FIFO origin patch no longer retains source LBA provenance\n' >&2
    exit 1
fi
if ! grep -Fq 'FIRESTAFF_THERON_FIFO_MIN_GENERATION' "$later_generation_filter_patch_file" ||
   ! grep -Fq 'TheronPCECDTraceSelectedGeneration' "$later_generation_filter_patch_file" ||
   ! grep -Fq 'TheronPCECDMainRAMLoaderE009Active &&' "$later_generation_filter_patch_file"; then
    printf 'FAIL: later-generation trace filtering is missing\n' >&2
    exit 1
fi
if ! grep -Fq 'pce_cd_origin_ram_receipt generation=%u source_lba=%u source_offset=%u' "$origin_ram_receipt_patch_file" ||
   ! grep -Fq 'TheronPCECDDataReadHasOrigin' "$origin_ram_receipt_patch_file" ||
   ! grep -Fq 'TheronSCSITraceCurrentDataOrigin' "$origin_ram_receipt_patch_file" ||
   ! grep -Fq 'return TheronPCECDDataReadHasOrigin;' "$origin_ram_receipt_patch_file"; then
    printf 'FAIL: all-generation source-to-RAM receipt patch is missing raw-sector provenance\n' >&2
    exit 1
fi
if ! grep -Fq 'pce_cd_origin_main_ram_receipt sequence=%u generation=%u source_lba=%u' "$game_owned_origin_ram_receipt_patch_file" ||
   ! grep -Fq 'writer_physical_pc=%06x' "$game_owned_origin_ram_receipt_patch_file" ||
   ! grep -Fq 'TheronPCECDOriginRAMPending' "$game_owned_origin_ram_receipt_patch_file" ||
   ! grep -Fq 'physical_destination >= 0x1f0000 && physical_destination < 0x1f8000' "$game_owned_origin_ram_receipt_patch_file"; then
    printf 'FAIL: game-owned source-to-RAM receipt patch is missing exact writer provenance\n' >&2
    exit 1
fi
if ! grep -Fq 'theron_ram_provenance_seed sequence=%u source_lba=%u source_offset=%u' "$ram_provenance_patch_file" ||
   ! grep -Fq 'theron_ram_provenance_copy sequence=%u source_lba=%u source_offset=%u' "$ram_provenance_patch_file" ||
   ! grep -Fq 'TheronPCECDTraceMainRAMProvenanceRead' "$ram_provenance_patch_file" ||
   ! grep -Fq 'TheronPCECDProvenanceRegisterStoreMatches' "$ram_provenance_patch_file" ||
   ! grep -Fq 'TheronPCEVDCInstructionPC == TheronPCECDPendingRAMNextPC' "$ram_provenance_patch_file" ||
   ! grep -Fq 'TheronPCECDDataReadInstructionOpcode = TheronPCEVDCInstructionOpcode;' "$ram_provenance_patch_file" ||
   ! grep -Fq 'reader_opcode=%02x writer_opcode=%02x' "$ram_provenance_patch_file" ||
   ! awk '
       /^(FIRESTAFF_PATCH_TAB_CONTEXT INLINE uint8| [[:space:]]*INLINE uint8) RdOp\(unsigned int address\)/ { rdop = NR }
       /^\+[[:space:]]+const bool previous_fetch = TheronPCEVDCInstructionFetchInProgress;/ { if (!saved) saved = NR }
       /^\+[[:space:]]+TheronPCEVDCInstructionFetchInProgress = true;/ { if (!opened) opened = NR }
       /^\+[[:space:]]+const uint8 ret = RdMem\(address\);/ { if (!read) read = NR }
       /^\+[[:space:]]+TheronPCEVDCInstructionFetchInProgress = previous_fetch;/ { if (!restored) restored = NR }
       /^\+[[:space:]]+return ret;/ { if (!returned) returned = NR }
       END {
           if (!(rdop && saved > rdop && opened > saved && read > opened &&
                 restored > read && returned > restored)) exit 1
       }
   ' "$vdc_instruction_pc_patch_file" ||
  ! awk '
       /^FIRESTAFF_PATCH_TAB_CONTEXT if\(!TheronPCEVDCInstructionFetchInProgress &&/ { filtered_consumer = NR }
       /^FIRESTAFF_PATCH_TAB_CONTEXT    \(\(physical_address >= 0x1f0000/ { address_filter = NR }
       /^(\+|FIRESTAFF_PATCH_TAB_CONTEXT)[[:space:]]+const uint8 reader_mpr = MPR\[reader_pc >> 13\];/ { reader_mpr = NR }
       /^\+[[:space:]]+TheronPCECDTraceMainRAMProvenanceRead/ { provenance = NR }
       /^\+[[:space:]]+TheronPCECDTraceRecordWatchRead/ { record_watch = NR }
       /^\+[[:space:]]+if\(!TheronPCEVDCInstructionFetchInProgress\)$/ { standalone_guard = NR }
       END {
           if (!(filtered_consumer && address_filter > filtered_consumer &&
                 reader_mpr > address_filter && provenance > reader_mpr &&
                 record_watch > provenance && !standalone_guard)) exit 1
       }
   ' "$ram_provenance_patch_file" ||
   ! grep -Fq 'ram_provenance_trace="${trace}.ram-provenance"' "$capture_script" ||
   ! grep -Fq 'ram_provenance_trace.patch' "$build_script"; then
    printf '%s\n' 'FAIL: RAM provenance chain capture is missing or not wired into the live trace' >&2
    exit 1
fi
if ! grep -Fq 'FIRESTAFF_THERON_COMMAND_CONSUMER_TRACE' "$main_ram_consumer_patch_file" ||
   ! grep -Fq 'command_consumer_read sequence=%u' "$main_ram_consumer_patch_file" ||
   ! grep -Fq 'command_consumer_boundary sequence=%u' "$main_ram_consumer_patch_file" ||
   ! grep -Fq 'logical_address >= 0x2000 && logical_address < 0x4000' "$main_ram_consumer_patch_file" ||
   ! grep -Fq 'instruction_pc = TheronPCEVDCInstructionPC' "$main_ram_consumer_patch_file" ||
   ! grep -Fq 'instruction_physical_pc = TheronPCEVDCInstructionPhysicalPC' "$main_ram_consumer_patch_file" ||
   ! grep -Fq 'instruction_opcode = TheronPCEVDCInstructionOpcode' "$main_ram_consumer_patch_file" ||
   ! grep -Fq 'instruction_physical_pc=%06x instruction_opcode=%02x' "$main_ram_consumer_patch_file" ||
   ! grep -Fq 'TheronPCEVDCInstructionOpcode = lastop' "$vdc_instruction_pc_patch_file" ||
   ! grep -Fq 'FIRESTAFF_THERON_COMMAND_CONSUMER_TRACE="$command_consumer_trace"' "$capture_script"; then
    printf '%s\n' 'FAIL: atomic command consumer trace lacks accurate instruction-start provenance or is unwired' >&2
    exit 1
fi
indirect_target_patch_file=$repo/scripts/mednafen_1.32.1_theron_3879_indirect_target_trace.patch
pce_fast_indirect_target_patch_file=$repo/scripts/mednafen_1.32.1_theron_pce_fast_3879_indirect_target_trace.patch
runtime_code_window_patch_file=$repo/scripts/mednafen_1.32.1_theron_pce_fast_44d2_runtime_code_window.patch
cd_ram_runtime_window_patch_file=$repo/scripts/mednafen_1.32.1_theron_pce_fast_cd_ram_runtime_window_trace.patch
cd_ram_target_write_patch_file=$repo/scripts/mednafen_1.32.1_theron_pce_fast_cd_ram_target_write_trace.patch
cd_shared_event_patch_file=$repo/scripts/mednafen_1.32.1_theron_pce_fast_cd_shared_event_sequence.patch
pce_fast_main_ram_consumer_patch_file=$repo/scripts/mednafen_1.32.1_theron_pce_fast_main_ram_consumer_read.patch
if ! grep -Fq 'theron_3879_indirect_target_trace.patch' "$build_script" ||
   ! awk '
       /^theron_3879_trace_patch=/ { in_block = 1 }
       in_block && index($0, "s/^ FIRESTAFF_PATCH_TAB_CONTEXT") { prefixed_marker = 1 }
       in_block && index($0, "s/^FIRESTAFF_PATCH_TAB_CONTEXT") { plain_marker = 1 }
       in_block && /--fuzz=0/ { strict_fuzz = 1 }
       in_block && index($0, "< \"$theron_3879_trace_rendered\"") {
           if (prefixed_marker && plain_marker && strict_fuzz) found = 1
           in_block = 0
       }
       END { if (!found) exit 1 }
   ' "$build_script" ||
   ! grep -Fq 'theron_pce_fast_3879_indirect_target_trace.patch' "$build_script" ||
   ! grep -Fq '/TheronTraceStage2MPR1\(GetRealPC/ {' "$build_script" ||
   ! grep -Fq 'pce_fast_3879_trace_rendered="$build_root/theron-pce-fast-3879-indirect-target.rendered.patch"' "$build_script" ||
   ! grep -Fq 'indirect_target_trace="${trace}.3879-indirect-target"' "$capture_script" ||
   ! grep -Fq 'FIRESTAFF_THERON_3879_TRACE="$indirect_target_trace"' "$capture_script" ||
   ! grep -Fq 'RdMem(0x2003)' "$indirect_target_patch_file" ||
   ! grep -Fq 'RdMem(0x2004)' "$indirect_target_patch_file" ||
   ! grep -Fq 'target_physical' "$indirect_target_patch_file" ||
   ! grep -Fq 'Theron3879TargetStepsRemaining = 128' "$indirect_target_patch_file" ||
   ! grep -Fq '(PC >= 0xc852 && PC <= 0xc85e)' "$indirect_target_patch_file" ||
   ! grep -Fq 'PC == 0xc852 && !Theron3879C852WindowStarted' "$indirect_target_patch_file" ||
   ! grep -Fq 'theron_trace_physical_pc = (MPR[PC >> 13]' "$indirect_target_patch_file" ||
   ! grep -Fq 'PC, theron_trace_physical_pc, lastop' "$indirect_target_patch_file" ||
   ! grep -Fq 'RdMem(0x2003)' "$pce_fast_indirect_target_patch_file" ||
   ! grep -Fq 'RdMem(0x2004)' "$pce_fast_indirect_target_patch_file" ||
   ! grep -Fq 'mapped_opcode=%02x operand1_mapped=%02x operand2_mapped=%02x' "$pce_fast_indirect_target_patch_file" ||
   ! grep -Fq 'Theron3879FastTraceMappedOpcode = HuCPU.PCERead' "$pce_fast_indirect_target_patch_file" ||
   ! grep -Fq 'Theron3879FastTargetStepsRemaining = 128' "$pce_fast_indirect_target_patch_file" ||
   ! grep -Fq '(TheronTraceInstructionPC >= 0xc852 && TheronTraceInstructionPC <= 0xc85e)' "$pce_fast_indirect_target_patch_file" ||
   ! grep -Fq 'TheronTraceInstructionPC == 0xc852 && !Theron3879FastC852WindowStarted' "$pce_fast_indirect_target_patch_file" ||
   ! grep -Fq 'TheronTraceInstructionPhysicalPC = (HuCPU.MPR[TheronTraceInstructionPC >> 13]' "$pce_fast_indirect_target_patch_file" ||
   ! grep -Fq 'FIRESTAFF_PATCH_TAB_CONTEXT  TheronTraceStage2MPR1(GetRealPC()' "$pce_fast_indirect_target_patch_file" ||
   ! grep -Fq '+static char Theron3879FastRuntimeCodeWindow[27];' "$pce_fast_indirect_target_patch_file" ||
   ! grep -Fq 'mednafen_1.32.1_theron_pce_fast_44d2_runtime_code_window.patch' "$build_script" ||
   ! grep -Fq 'TheronTraceInstructionPC == 0x44d2' "$runtime_code_window_patch_file" ||
   ! grep -Fq 'FIRESTAFF_THERON_DISABLE_44D2_TRACE' "$runtime_code_window_patch_file" ||
   ! grep -Fq 'Theron44D2FastCodeWindowCount < 64' "$runtime_code_window_patch_file" ||
   ! grep -Fq 'FIRESTAFF_THERON_44D2_FOLLOW_LIMIT' "$runtime_code_window_patch_file" ||
   ! grep -Fq 'parsed >= 1 && parsed <= 2048' "$runtime_code_window_patch_file" ||
   ! grep -Fq 'Theron44D2FastFollowStepsRemaining = Theron44D2FastFollowLimit()' "$runtime_code_window_patch_file" ||
   ! grep -Fq 'Theron44D2FastFollowCount < Theron44D2FastFollowLimit()' "$runtime_code_window_patch_file" ||
   ! grep -Fq 'theron_44d2_follow step=%u logical_pc=%04x physical_pc=%06x opcode=%02x' "$runtime_code_window_patch_file" ||
   ! grep -Fq 'theron_runtime_code_window pc=%04x physical_pc=%06x byte0=%02x byte0_mpr=%02x byte0_physical=%06x byte1=%02x byte1_mpr=%02x byte1_physical=%06x byte2=%02x byte2_mpr=%02x byte2_physical=%06x' "$runtime_code_window_patch_file" ||
   ! grep -Fq 'Theron3879FastTraceMappedOpcode, HuCPU.MPR[TheronTraceInstructionPC >> 13]' "$runtime_code_window_patch_file" ||
   ! grep -Fq '(HuCPU.MPR[TheronTraceInstructionPC >> 13] << 13) | (TheronTraceInstructionPC & 0x1fff)' "$runtime_code_window_patch_file" ||
   ! grep -Fq 'Theron3879FastTraceMappedOperand1, HuCPU.MPR[(TheronTraceInstructionPC + 1) >> 13]' "$runtime_code_window_patch_file" ||
   ! grep -Fq '(HuCPU.MPR[(TheronTraceInstructionPC + 1) >> 13] << 13) | ((TheronTraceInstructionPC + 1) & 0x1fff)' "$runtime_code_window_patch_file" ||
   ! grep -Fq 'Theron3879FastTraceMappedOperand2, HuCPU.MPR[(TheronTraceInstructionPC + 2) >> 13]' "$runtime_code_window_patch_file" ||
   ! grep -Fq '(HuCPU.MPR[(TheronTraceInstructionPC + 2) >> 13] << 13) | ((TheronTraceInstructionPC + 2) & 0x1fff)' "$runtime_code_window_patch_file" ||
   ! grep -Fq 'FIRESTAFF_THERON_C852_RUNTIME_WINDOW_TRACE' "$runtime_code_window_patch_file" ||
   ! grep -Fq 'extern uint32 TheronTraceCDSharedEventSequence;' "$runtime_code_window_patch_file" ||
   ! grep -Fq 'const uint32 event_sequence = TheronTraceCDSharedEventSequence++;' "$runtime_code_window_patch_file" ||
   ! grep -Fq 'source=mednafen-pce-fast-theron-c852-runtime-window-v3 event_sequence_source=TheronTraceCDSharedEventSequence capture_id=%s' "$runtime_code_window_patch_file" ||
   ! grep -Fq 'theron_c852_instruction window=%u step=%u event_sequence=%u logical_pc=%04x physical_pc=%06x' "$runtime_code_window_patch_file" ||
   ! grep -Fq 'NF != 22' "$capture_script" ||
   ! grep -Fq 'event_sequence <= previous_event_sequence' "$capture_script" ||
   ! grep -Fq 'theron_c852_window_end window=%u rows=%u status=complete' "$runtime_code_window_patch_file" ||
   ! grep -Fq 'TheronC852FastWindowStepsRemaining)' "$runtime_code_window_patch_file" ||
   ! grep -Fq 'FIRESTAFF_THERON_C852_RUNTIME_WINDOW_TRACE="$c852_runtime_window_trace"' "$capture_script" ||
   ! grep -Fq 'FIRESTAFF_THERON_CAPTURE_ID="$capture_id"' "$capture_script" ||
   ! grep -Fq 'capture_id=%s range=%06x-%06x sample_limit=%u' "$repo/scripts/mednafen_1.32.1_theron_pce_fast_main_ram_target_write_trace.patch" ||
   ! grep -Fq 'source=mednafen-pce-fast-main-ram-target-write-v2' "$repo/scripts/mednafen_1.32.1_theron_pce_fast_main_ram_target_write_trace.patch" ||
   ! grep -Fq 'pce_fast_main_ram_target_write_sha256=%s' "$capture_script" ||
   ! grep -Fq 'c852_runtime_window_sha256=%s' "$capture_script" ||
   ! grep -Fq 'pce_fast_main_ram_target_write_range=%s' "$capture_script" ||
   ! grep -Fq 'c852_runtime_window_complete=%s' "$capture_script" ||
   ! grep -Fq '"$indirect_target_trace"' "$capture_script" ||
   ! grep -Fq 'THERON_CAPTURE_PCE_FAST_44D2_FOLLOW_LIMIT' "$capture_script" ||
   ! grep -Fq 'FIRESTAFF_THERON_44D2_FOLLOW_LIMIT="$pce_fast_44d2_follow_limit"' "$capture_script"; then
    printf '%s\n' 'FAIL: bounded PCE Fast code trace is missing or not wired into the live capture'
    exit 1
fi
if ! grep -Fq 'theron_pce_fast_cd_ram_runtime_window_trace.patch' "$build_script" ||
   ! grep -Fq 'theron_3879_runtime_window' "$cd_ram_runtime_window_patch_file" ||
   ! grep -Fq 'const unsigned logical = 0x489f + i;' "$cd_ram_runtime_window_patch_file" ||
   ! grep -Fq 'HuCPU.PCERead[mpr](physical)' "$cd_ram_runtime_window_patch_file" ||
   ! grep -Fq 'Theron3879FastRuntimeCodeWindow' "$cd_ram_runtime_window_patch_file"; then
    printf '%s\n' 'FAIL: runtime source window for the PCE Fast CD RAM caller is missing or unwired' >&2
    exit 1
fi
if grep -Fq '\\n' "$runtime_code_window_patch_file"; then
    printf '%s\n' 'FAIL: runtime code-window patch emits a literal backslash-n sequence'
    exit 1
fi
if ! awk '
    /pce_fast_3879_trace_rendered"/ { indirect_patch = NR }
    /theron_pce_fast_44d2_runtime_code_window\.patch/ {
        if (!indirect_patch || indirect_patch >= NR) exit 1
        found = 1
    }
    END { if (!found) exit 1 }
' "$build_script"; then
    printf '%s\n' 'FAIL: runtime code-window patch must follow the PCE Fast instruction-PC trace patch'
    exit 1
fi
if ! grep -Fq 'instrument_mednafen_theron_pce_fast_d349_follow_trace.py' "$build_script" ||
   ! grep -Fq 'THERON_CAPTURE_PCE_FAST_D349_FOLLOW_LIMIT' "$capture_script" ||
   ! grep -Fq 'FIRESTAFF_THERON_D349_FOLLOW_TRACE="$d349_follow_trace"' "$capture_script" ||
   ! grep -Fq 'd349_follow_trace_sha256=%s' "$capture_script" ||
   ! grep -Fq 'instrument_mednafen_theron_pce_fast_d334_follow_trace.py' "$build_script" ||
   ! grep -Fq 'THERON_CAPTURE_PCE_FAST_D334_FOLLOW_LIMIT' "$capture_script" ||
   ! grep -Fq 'FIRESTAFF_THERON_D334_FOLLOW_TRACE="$d334_follow_trace"' "$capture_script" ||
   ! grep -Fq 'd334_follow_trace_sha256=%s' "$capture_script"; then
    printf '%s\n' 'FAIL: source-gated D349/D334 follow traces are missing from the capture path' >&2
    exit 1
fi
if ! grep -Fq 'theron_pce_fast_cd_ram_target_write_trace.patch' "$build_script" ||
   ! grep -Fq 'theron_pce_fast_cd_shared_event_sequence.patch' "$build_script" ||
   ! grep -Fq 'extern uint32 TheronTraceCDSharedEventSequence;' "$cd_shared_event_patch_file" ||
   ! grep -Fq 'TheronTraceCDSharedEventSequence = 0' "$cd_shared_event_patch_file" ||
   ! grep -Fq 'event_sequence=%u' "$cd_shared_event_patch_file" ||
   ! grep -Fq 'cd_ram_target_write sequence=%u physical_address=%06x' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'block_move=%u bmt_src=%04x bmt_source_physical=%06x bmt_dest=%04x bmt_length=%04x' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'HuCPU.in_block_move, HuCPU.bmt_src' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'FIRESTAFF_THERON_PCE_FAST_CD_DATA_READ_TRACE' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'uint8 ret = PCECD_Drive_GetDB();' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'source_lba >= track02_start_lba && source_lba < track02_end_lba' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'FIRESTAFF_THERON_PCE_FAST_EXACT_SOURCE_LBA' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'FIRESTAFF_THERON_PCE_FAST_VRAM_COMMIT_START_AT_TRACK02' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'TheronTracePCEFastVWRTraceGateOpen = true' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'bool TheronTracePCEFastVWRTraceGateOpen = false' "$cd_shared_event_patch_file" ||
   ! grep -Fq 'static void TheronTraceCDDataPortRead(uint16 cpu_pc, uint32 source_lba' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'PCECD_Drive_GetLastRawSectorDataOrigin(&source_lba, &user_data_offset, &raw_sector_offset)' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'PCECD_Drive_GetTrack02StartLBA()' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'track02_index1_file_offset=%u track02_sector_bytes=%u track02_raw_file_offset=%llu' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'FIRESTAFF_THERON_PCE_FAST_TRACK02_INDEX1_FILE_OFFSET' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'FIRESTAFF_THERON_PCE_FAST_TRACK02_SECTOR_BYTES' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'const uint32 stage2_first = 0x80 * 8192;' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'const uint32 stage2_last = stage2_first + 0x10;' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'const uint32 pose_candidate_first = 0x82 * 8192 + 0x1d5f;' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'const uint32 pose_candidate_last = pose_candidate_first + 63;' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq '!pose_candidate_target && !fetch_mismatch_target' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'pose_candidate_target ? address - pose_candidate_first : address - 0x68 * 8192,' "$cd_shared_event_patch_file" ||
   ! grep -Fq 'TheronTraceCDRAMTargetWrite(A, V);' "$cd_ram_target_write_patch_file" ||
   grep -Fq '\\n' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'cd_data_port_read sequence=%u cpu_pc=%04x address=1808 value=%02x reader_pc=%04x reader_physical_pc=%06x reader_mpr_slot=%u reader_mpr0=%02x' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'track02_raw_file_offset=%llu event_sequence=%u' "$cd_shared_event_patch_file" ||
   ! grep -Fq 'reader_mpr7=%02x source_valid=%u' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'reader_physical_pc = ((uint32)reader_mpr << 13) | (cpu_pc & 0x1fff)' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'TheronTraceCDDataPortRead(TheronTraceInstructionPC, source_lba' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'FIRESTAFF_THERON_PCE_FAST_CD_DATA_READ_TRACE_LIMIT' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'FIRESTAFF_THERON_PCE_FAST_CD_DATA_READ_START_AT_TRACK02' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'parsed <= 1048576UL' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'if(count >= trace_limit)' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'if(start_at_track02 && (!source_valid || source_lba < track02_start_lba' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'TheronTraceInstructionPC >= 0xEA80' "$pce_fast_main_ram_consumer_patch_file" ||
   ! grep -Fq 'per_offset[offset] >= 16 && !target_writer_read' "$pce_fast_main_ram_consumer_patch_file" ||
   ! grep -Fq 'PCECD_Drive_GetREQ() && !PCECD_Drive_GetACK() && !PCECD_Drive_GetCD() && PCECD_Drive_GetIO()' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'TheronRawSectorDataFifoLBA = SectorAddr;' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'TheronLastRawSectorDataOffset = TheronRawSectorDataFifoRawStartOffset + TheronRawSectorDataFifoReadOffset;' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'uint32 PCECD_Drive_GetTrack02StartLBA(void)' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'uint32 PCECD_Drive_GetTrack02EndLBA(void)' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'static void TheronTraceCDDataPortRead(uint16 cpu_pc, uint32 source_lba' "$cd_ram_target_write_patch_file" ||
   ! grep -Fq 'FIRESTAFF_THERON_PCE_FAST_CD_RAM_TARGET_WRITE_TRACE' "$capture_script" ||
   ! grep -Fq 'FIRESTAFF_THERON_PCE_FAST_CD_DATA_READ_TRACE="$cd_data_port_read_trace"' "$capture_script" ||
   ! grep -Fq 'FIRESTAFF_THERON_PCE_FAST_CD_DATA_READ_TRACE_LIMIT="$cd_data_read_trace_limit"' "$capture_script" ||
   ! grep -Fq 'FIRESTAFF_THERON_PCE_FAST_CD_DATA_READ_START_AT_TRACK02="$cd_data_read_start_at_track02"' "$capture_script" ||
   ! grep -Fq 'THERON_CAPTURE_PCE_FAST_CD_DATA_READ_TRACE_LIMIT' "$capture_script" ||
   ! grep -Fq 'THERON_CAPTURE_PCE_FAST_CD_DATA_READ_START_AT_TRACK02' "$capture_script" ||
   ! grep -Fq 'FIRESTAFF_THERON_PCE_FAST_TRACK02_INDEX1_FILE_OFFSET="$track02_index1_file_offset"' "$capture_script" ||
   ! grep -Fq 'FIRESTAFF_THERON_PCE_FAST_TRACK02_SECTOR_BYTES="$track02_sector_bytes"' "$capture_script" ||
   ! grep -Fq 'track02_index1_file_offset=$((track02_index1_sector * track02_sector_bytes))' "$capture_script" ||
   ! grep -Fq 'track02_index1_file_offset=%s' "$capture_script" ||
   ! grep -Fq 'cd_data_port_read_trace="${trace}.cd-data-port-read"' "$capture_script" ||
   ! grep -Fq '"$cd_data_port_read_trace"' "$capture_script" ||
   ! grep -Fq 'cd_data_port_reads=%s' "$capture_script" ||
   ! grep -Fq 'source_bound_cd_data_port_reads=%s' "$capture_script" ||
   ! grep -Fq 'source_unbound_cd_data_port_reads=%s' "$capture_script" ||
   ! grep -Fq 'cd_ram_target_write_trace="${trace}.cd-ram-target-write"' "$capture_script" ||
   ! grep -Fq '"$cd_ram_target_write_trace"' "$capture_script"; then
    printf '%s\n' 'FAIL: PCE Fast CD RAM target-write provenance trace is missing or not wired into live capture' >&2
    exit 1
fi
if ! awk '
    /static void TheronTraceCDDataPortRead\(/ { in_reader = 1 }
    in_reader && /TheronTracePCEFastVWRTraceGateOpen = true/ { gate = NR }
    in_reader && /if\(exact_source_lba_requested &&/ {
        if (!gate || gate >= NR) exit 1
        exact_filter = NR
    }
    in_reader && /if\(count >= trace_limit\)/ {
        if (!gate || gate >= NR) exit 1
        count_limit = NR
    }
    in_reader && /^ static INLINE uint8 read_1808/ { in_reader = 0 }
    END { if (!exact_filter || !count_limit) exit 1 }
' "$cd_ram_target_write_patch_file"; then
    printf '%s\n' 'FAIL: trace filters must not prevent the Track 02 VRAM gate from opening' >&2
    exit 1
fi
if ! grep -Fq 'trace_files_are_line_delimited "$trace" "$cd_trace"' "$capture_script" ||
   ! grep -Fq '"$indirect_target_trace"' "$capture_script"; then
    printf '%s\n' 'FAIL: PCE Fast runtime window trace is not checked for line-delimited records' >&2
    exit 1
fi
if ! grep -Fq 'FIRESTAFF_THERON_3879_TRACE="$indirect_target_trace"' "$capture_script" ||
   ! grep -Fq 'index($_, chr(92) . "n")' "$capture_script" ||
   ! grep -Fq '"$indirect_target_trace"' "$capture_script"; then
    printf '%s\n' 'FAIL: PCE Fast runtime window trace is not wired into capture verification' >&2
    exit 1
fi
if ! grep -Fq 'FIRESTAFF_MEDNAFEN_SDL2_PREFIX' "$build_script" ||
   ! grep -Fq 'FIRESTAFF_MEDNAFEN_BUILD_JOBS' "$build_script" ||
   ! grep -Fq 'FIRESTAFF_MEDNAFEN_PATCH_ONLY' "$build_script" ||
   ! grep -Fq 'PASS: complete Theron Mednafen patch set applied' "$build_script" ||
   ! grep -Fq 'make -j"$build_jobs"' "$build_script" ||
   ! grep -Fq 'verify_theron_mednafen_sdl2_runtime.sh' "$build_script" ||
   ! grep -Fq 'fifo_origin_main_ram_consumer_v2.patch' "$build_script" ||
   ! grep -Fq 'TheronSCSIQueueDataOrigin' "$fifo_origin_v2_patch_file" ||
   ! grep -Fq 'SCSICD_GetLastDataOrigin' "$fifo_origin_v2_patch_file" ||
   ! grep -Fq 'TheronPCECDExactLBAAllowed(source_lba)' "$fifo_origin_v2_patch_file" ||
   ! grep -Fq 'FIRESTAFF_THERON_PCE_FAST_EXACT_SOURCE_LBA' "$fifo_origin_v2_patch_file" ||
   ! grep -Fq 'pce_cd_origin_ram_receipt source_lba=%u source_offset=%u' "$fifo_origin_v2_patch_file"; then
    printf 'FAIL: trace build no longer gates capture on a real SDL2 runtime\n' >&2
    exit 1
fi
if ! grep -Fq 'autoload_state_magic=$(od -An -tx1 -N4' "$capture_script" ||
   ! grep -Fq "== '4855424d'" "$capture_script" ||
   grep -Fq 'dd if="$autoload_state" bs=1 count=4' "$capture_script"; then
    printf '%s\n' 'FAIL: binary savestate magic must be checked without storing raw NUL bytes in a shell variable' >&2
    exit 1
fi
if ! grep -Fq 'mednafen_1.32.1_theron_pce_vdc_instruction_pc.patch' "$build_script" ||
   ! grep -Fq 'TheronPCEVDCInstructionPC = PC' "$vdc_instruction_pc_patch_file" ||
   ! grep -Fq 'TheronPCEVDCInstructionPhysicalPC = physical_pc' "$vdc_instruction_pc_patch_file" ||
   ! grep -Fq 'TheronPCEVDCInstructionFetchInProgress = true' "$vdc_instruction_pc_patch_file" ||
   ! grep -Fq 'TheronPCEVDCInstructionFetchInProgress = false' "$vdc_instruction_pc_patch_file" ||
   ! grep -Fq 'TheronPCECDTraceOpcodeProvenance(PC, physical_pc, lastop)' "$vdc_instruction_pc_patch_file" ||
   ! grep -Fq 'if(!TheronPCEVDCInstructionFetchInProgress &&' "$main_ram_consumer_patch_file" ||
   ! grep -Fq 'theron_opcode_provenance_fetch sequence=%u source_lba=%u source_offset=%u' "$ram_provenance_patch_file" ||
   ! grep -Fq 'else if(!direct_origin_seeded)' "$ram_provenance_patch_file" ||
   ! grep -Fq 'mednafen_1.32.1_theron_ram_provenance_guard.patch' "$build_script" ||
   ! grep -Fq 'if(read_value != stored_value)' "$ram_provenance_guard_patch_file" ||
   ! grep -Fq '+ {' "$ram_provenance_guard_patch_file" ||
   ! grep -Fq 'writer_pc = TheronPCEVDCInstructionPC' "$vdc_io_patch_file" ||
   ! grep -Fq 'writer_physical_pc = TheronPCEVDCInstructionPhysicalPC' "$vdc_io_patch_file" ||
   ! awk '
       /mednafen_1\.32\.1_theron_save_manager_code_dump\.patch/ { save_manager = NR }
       /mednafen_1\.32\.1_theron_pce_vdc_instruction_pc\.patch/ { exact_pc = NR }
       END { if (!(save_manager && exact_pc > save_manager)) exit 1 }
   ' "$build_script" ||
   ! awk '
       /physical_pc = \(MPR\[PC >> 13\]/ { physical = NR }
       /TheronPCEVDCInstructionPC = PC/ { logical = NR }
       /TheronPCEVDCInstructionPhysicalPC = physical_pc/ { mapped = NR }
       /TheronPCEVDCInstructionFetchInProgress = true/ { fetch_begin = NR }
       /lastop = RdOp\(PC\)/ { opcode_fetch = NR }
       /TheronPCEVDCInstructionFetchInProgress = false/ { fetch_end = NR }
       /TheronPCEVDCInstructionOpcode = lastop/ { opcode_latch = NR }
       /TheronPCECDTraceOpcodeProvenance\(PC, physical_pc, lastop\)/ { trace = NR }
       /if\(physical_pc >= 0x1f0000/ { following = NR }
       END { if (!(logical && physical > logical && mapped > physical &&
                   fetch_begin > mapped && opcode_fetch > fetch_begin &&
                   fetch_end > opcode_fetch && opcode_latch > fetch_end &&
                   trace > opcode_latch && following > trace)) exit 1 }
   ' "$vdc_instruction_pc_patch_file" ||
   ! grep -Fq 'mednafen_1.32.1_theron_pce_fast_vdc_snapshot.patch' "$build_script" ||
   ! grep -Fq 's/^FIRESTAFF_PATCH_BLANK_CONTEXT$/ /' "$build_script" ||
   ! grep -Fq 'FIRESTAFF_PATCH_BLANK_CONTEXT' "$fast_vdc_snapshot_patch_file" ||
   ! grep -Fq 'TheronWritePCEFastLE16Snapshot(vram_path, vdc->VRAM, VRAM_Size)' "$fast_vdc_snapshot_patch_file" ||
   ! grep -Fq 'TheronWritePCEFastLE16Snapshot(sat_path, vdc->SAT, 0x100)' "$fast_vdc_snapshot_patch_file" ||
   ! grep -Fq 'TheronWritePCEFastLE16Snapshot(vce_path, vce.color_table, 0x200)' "$fast_vdc_snapshot_patch_file" ||
   ! grep -Fq 'const uint8 bytes[2] = { (uint8)(values[i] & 0xFF)' "$fast_vdc_snapshot_patch_file" ||
   ! grep -Fq '(uint8)(values[i] >> 8)' "$fast_vdc_snapshot_patch_file" ||
   ! grep -Fq 'boundary=CloseGame-before-Cleanup' "$fast_vdc_snapshot_patch_file" ||
   ! grep -Fq 'FIRESTAFF_THERON_PCE_FAST_VRAM_SNAPSHOT' "$capture_script" ||
   ! grep -Fq 'FIRESTAFF_THERON_PCE_FAST_VCE_SNAPSHOT' "$capture_script" ||
   ! grep -Fq 'FIRESTAFF_THERON_PCE_FAST_SAT_SNAPSHOT' "$capture_script" ||
   ! grep -Fq 'require_snapshot_size "$pce_fast_vram_snapshot" 65536' "$capture_script" ||
   ! grep -Fq 'require_snapshot_size "$pce_fast_vce_snapshot" 1024' "$capture_script" ||
   ! grep -Fq 'require_snapshot_size "$pce_fast_vdc_sat_snapshot" 512' "$capture_script" ||
   ! grep -Fq 'FIRESTAFF_THERON_PCE_FAST_VDC_STATE_V1' "$capture_script" ||
   ! grep -Fq "refusing to overwrite existing PCE Fast snapshot" "$capture_script" ||
   ! grep -Fq "! grep -Fqx 'chips=1'" "$capture_script" ||
   ! grep -Fq 'pce_fast_vdc_vram_sha256=%s' "$capture_script" ||
   ! grep -Fq 'pce_fast_vce_sha256=%s' "$capture_script" ||
   ! grep -Fq 'pce_fast_vdc_sat_sha256=%s' "$capture_script" ||
   ! grep -Fq 'pce_fast_vdc_state_sha256=%s' "$capture_script" ||
   ! grep -Fq '(unsigned)current->BXR' "$fast_vdc_snapshot_patch_file" ||
   ! grep -Fq 'VDC_TotalChips != 1' "$fast_vdc_snapshot_patch_file"; then
    printf '%s\n' 'FAIL: PCE Fast snapshots must retain bounded raw VDC/VCE data and identify their terminal capture boundary' >&2
    exit 1
fi

if ! grep -Fq "s/^ FIRESTAFF_PATCH_BLANK_CONTEXT\$/ /" "$build_script" ||
   ! grep -Fq "s/^ FIRESTAFF_PATCH_TAB_CONTEXT/ \\t/" "$build_script" ||
   ! grep -Fq "s/^FIRESTAFF_PATCH_TAB_CONTEXT/ \\t/" "$build_script" ||
   ! grep -Fq 'TheronPCECDTraceMainRAMLoaderWrite(' "$main_ram_consumer_write_patch_file" ||
   ! grep -Fq 'TheronPCECDTraceMainRAMConsumerWrite(' "$main_ram_consumer_write_patch_file"; then
    printf 'FAIL: consumer trace hooks must apply with the provenance patch context\n' >&2
    exit 1
fi
if ! grep -Fq 'FIRESTAFF_THERON_PCE_FAST_MAIN_RAM_SNAPSHOT_SUPPORT' "$build_script" ||
   ! grep -Fq 'theron_pce_fast_main_ram_snapshot.patch' "$build_script" ||
   ! grep -Fq 'configure_pce_fast=(--enable-pce-fast)' "$build_script" ||
   ! grep -Fq 'configure_pce_fast=(--disable-pce-fast)' "$build_script" ||
   ! grep -Fq 'FIRESTAFF_THERON_PCE_FAST_MAIN_RAM_SNAPSHOT' "$fast_ram_snapshot_patch_file" ||
   ! grep -Fq 'fwrite(BaseRAM, 1, 8192, snapshot) == 8192' "$fast_ram_snapshot_patch_file" ||
   ! grep -Fq '!IsSGX' "$fast_ram_snapshot_patch_file" ||
   grep -Fq 'PCE_PeekMainRAM' "$fast_ram_snapshot_patch_file"; then
    printf '%s\n' 'FAIL: pce_fast snapshot must capture only bounded non-SGX raw main RAM' >&2
    exit 1
fi
stage2_mpr1_probe_patch_file=$repo/scripts/mednafen_1.32.1_theron_stage2_mpr1_probe.patch
if ! grep -Fq 'mednafen_1.32.1_theron_stage2_mpr1_probe.patch' "$build_script" ||
   ! grep -Fq 'logical_pc == 0x4ec9 || logical_pc == 0x3a2e' "$stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'trace_regs->Regs[7].id' "$stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'stage2_mpr1_probe sequence=%u pc=%04x physical_pc=%08x mpr1=%02x target_physical_pc=%08x bytes=%s' "$stage2_mpr1_probe_patch_file"; then
    printf '%s\n' 'FAIL: stage-two MPR1 probe must be bounded and record the target mapping evidence'
    exit 1
fi
pce_fast_stage2_mpr1_probe_patch_file=$repo/scripts/mednafen_1.32.1_theron_pce_fast_stage2_mpr1_probe.patch
pce_fast_stage2_selector_pc_patch_file=$repo/scripts/mednafen_1.32.1_theron_pce_fast_stage2_selector_pc_trace.patch
l4c46_mpr1_probe_patch_file=$repo/scripts/mednafen_1.32.1_theron_l4c46_mpr1_target_probe.patch
stage2_mpr1_apply_line=$(grep -nF 'mednafen_1.32.1_theron_pce_fast_stage2_mpr1_probe.patch' "$build_script" | head -n 1 | cut -d: -f1)
l4c46_mpr1_apply_line=$(grep -nF 'mednafen_1.32.1_theron_l4c46_mpr1_target_probe.patch' "$build_script" | head -n 1 | cut -d: -f1)
if [[ -z "$stage2_mpr1_apply_line" || -z "$l4c46_mpr1_apply_line" ||
      "$l4c46_mpr1_apply_line" -le "$stage2_mpr1_apply_line" ]] ||
   ! grep -Fq 'stage2_probe_pc == 0x4c46' "$l4c46_mpr1_probe_patch_file" ||
   ! grep -Fq 'stage2_probe_pc == 0x3221 && stage2_mpr1_l4c46_pending' "$l4c46_mpr1_probe_patch_file" ||
   ! grep -Fq 'stage2_mpr1_l4c46_sequence < 32' "$l4c46_mpr1_probe_patch_file"; then
    printf '%s\n' 'FAIL: bounded L4C46 MPR1 probe must be included in the instrumented build' >&2
    exit 1
fi
if ! grep -Fq 'mednafen_1.32.1_theron_pce_fast_stage2_mpr1_probe.patch' "$build_script" ||
   ! grep -Fq 'GetRealPC()' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'static void TheronTraceStage2MPR1(const uint16 stage2_probe_pc,' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'static int stage2_mpr1_trace_initialized;' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'if(!stage2_mpr1_trace_initialized)' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'TheronTraceStage2MPR1(GetRealPC(), X_local, Y_local, P_local,' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'if(stage2_probe_pc == 0x3a2e && stage2_mpr1_call_pending)' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'stage2_mpr1_candidate sequence=%u pc=%04x physical_pc=%08x mpr2=%02x mpr1=%02x callsite_bytes=%02x%02x%02x linked=%u' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'stage2_mpr1_caller_physical_pc, caller_mpr2,' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'stage2_mpr1_candidate_sequence < 32' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'stage2_mpr1_dispatch sequence=%u observation=%u pc=40dc physical_pc=%08x mpr2=%02x stream_id=%02x stream_id_high=%02x target=%04x target_mpr=%02x target_physical_pc=%08x table_physical_address=%08x table_bytes=%02x%02x' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'stage2_mpr1_dispatch_observation_sequence < 1048576' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'stage2_mpr1_dispatch_sequence < 32' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'stream_id != stage2_mpr1_dispatch_last_id' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'target != stage2_mpr1_dispatch_last_target' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'HuCPU.MPR[target >> 13]' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq '(0x010d + table_offset), target_low, target_high' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'const uint8 *stream = (const uint8 *)(HuCPU.FastPageR[0] + 0x1c);' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'const uint8 *table = (const uint8 *)(HuCPU.FastPageR[2] + 0x410d);' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'const uint16 table_offset = stream_id * 2;' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'table[table_offset + 1]' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'TheronTraceStage2MPR1(GetRealPC(), X_local, Y_local, P_local,' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'if(stage2_mpr1_trace && stage2_mpr1_call_pending &&' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'stage2_mpr1_call_sequence < 32)' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'if(stage2_mpr1_trace && stage2_mpr1_sequence < 32)' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'stage2_mpr1_call_sequence < 32' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'if(stage2_probe_pc == 0x4ed4)' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   grep -Fq 'if(stage2_probe_pc == 0x4ed2)' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'stage2_mpr1_call_pending' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'stage2_mpr1_caller_bytes[0] == 0x20' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'stage2_mpr1_caller_bytes[1] == 0x2e' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'stage2_mpr1_caller_bytes[2] == 0x3a' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'HuCPU.MPR[1]' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'HuCPU.FastPageR[1] + stage2_probe_pc' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'stage2_mpr1_lookup_sequence < 64' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'stage2_mpr1_lookup sequence=%u pc=4ec9 mpr2=%02x selector=%02x key=%02x slot=%04x slot_bytes=%02x%02x' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'stage2_mpr1_root sequence=%u pc=4ed4 selector=%02x key=%02x root=%04x count=%02x' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'const uint8 *zero_page = (const uint8 *)(HuCPU.Page1);' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'stage2_mpr1_search sequence=%u iteration=%u pointer=%04x candidate=%02x key=%02x search_steps=%02x field_37cc=%02x x=%02x p=%02x znflags=%08x' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'stage2_mpr1_result sequence=%u pc=4ed7 selector=%02x key=%02x search_steps=%02x carry=%u field_37ce=%02x field_37cf=%02x field_37d0=%02x field_37d1=%02x a=%02x x=%02x y=%02x p=%02x znflags=%08x' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'TheronTraceStage2MPR1(GetRealPC(), X_local, Y_local, P_local,' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'stage2_mpr1_call sequence=%u pc=%04x physical_pc=%08x mpr1=%02x target_physical_pc=%08x callsite_bytes=%02x%02x%02x linked=%u' "$pce_fast_stage2_mpr1_probe_patch_file" ||
   ! grep -Fq 'stage2_mpr1_exec sequence=%u pc=%04x physical_pc=%08x mpr1=%02x caller_pc=4ed4 caller_physical_pc=%08x caller_mpr1=%02x call_target_physical_pc=%08x linked=%u callsite_bytes=%02x%02x%02x bytes=%s' "$pce_fast_stage2_mpr1_probe_patch_file"; then
    printf '%s\n' 'FAIL: pce_fast MPR1 probe must link target execution to the authenticated caller instruction'
    exit 1
fi

if ! grep -Fq 'mednafen_1.32.1_theron_pce_fast_stage2_selector_pc_trace.patch' "$build_script" ||
   ! grep -Fq 'case 0x528c:' "$pce_fast_stage2_selector_pc_patch_file" ||
   ! grep -Fq 'case 0x5800:' "$pce_fast_stage2_selector_pc_patch_file" ||
   ! grep -Fq 'stage2_selector_pc sequence=%u pc=%04x physical_pc=%08x mpr1=%02x mpr2=%02x a=%02x x=%02x y=%02x p=%02x bytes=%s' "$pce_fast_stage2_selector_pc_patch_file" ||
   ! grep -Fq 'HuCPU.FastPageR[bank] + stage2_probe_pc' "$pce_fast_stage2_selector_pc_patch_file"; then
    printf '%s\n' 'FAIL: source-byte-identified Stage-2 selector PC trace patch is missing or unwired'
    exit 1
fi

if [[ -z ${MEDNAFEN_SOURCE:-} ]]; then
    printf 'SKIP: MEDNAFEN_SOURCE is required for patch dry-run\n'
    exit 0
fi

scratch_root=${THERON_CAPTURE_SCRATCH_ROOT:-"$repo/.codex-scratch"}
mkdir -p "$scratch_root"
scratch=$(mktemp -d "$scratch_root/firestaff-theron-controller-patch.XXXXXX")
trap 'rm -rf "$scratch"' EXIT
FIRESTAFF_MEDNAFEN_BUILD_ROOT="$scratch/build" \
FIRESTAFF_MEDNAFEN_ENABLE_PCE_FAST=1 \
FIRESTAFF_MEDNAFEN_PATCH_ONLY=1 \
    "$build_script" "$MEDNAFEN_SOURCE"
