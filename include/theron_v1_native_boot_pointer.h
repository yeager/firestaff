#ifndef THERON_V1_NATIVE_BOOT_POINTER_H
#define THERON_V1_NATIVE_BOOT_POINTER_H
#include "theron_v1_scene_cold_host.h"

/* Execute one source instruction in the first $40B7 -> $4814 pointer
 * setup. The caller clocks the returned cycles and owns IRQ arbitration.
 * The final JSR leaves $4840 on the stack and PC at $383E. */
bool theron_v1_native_boot_pointer_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
/* One instruction of the first $4841 return through $40CF. The caller
 * owns clock/IRQ arbitration and routes $40CF to the CD service owner.
 * The RAM trampoline is checked against the authentic game instruction
 * stream, with its source/destination operands written by the game. */
bool theron_v1_native_boot_return_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_native_boot_return_owns(uint16_t pc);
/* Post-joy test and indexed stage dispatch. The caller clocks each
 * instruction and owns IRQ arbitration. The final JMP leaves the live
 * selected stage address in PC without changing the stack. */
bool theron_v1_native_joy_dispatch_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_native_joy_dispatch_owns(uint16_t pc);
/* Stage zero reads its next pointer from the live game stream, then
 * advances it and loops back to the joy scan. */
bool theron_v1_native_stage_zero_owns(uint16_t pc);
bool theron_v1_native_stage_zero_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
/* Stage one compares a live stream value against the game work table.
 * Stage zero's pointer reader also serves the second BSR. */
bool theron_v1_native_stage_one_owns(uint16_t pc);
bool theron_v1_native_stage_one_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
/* Stage $4319 calls a live stream pointer through the game's
 * stack trampoline. Stops after the indirect JMP at the target. */
bool theron_v1_native_stage_call_owns(uint16_t pc);
bool theron_v1_native_stage_call_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
/* Stage $6138 installs the joy retry jump, returns through the
 * stack trampoline and advances the caller's saved stream. */
bool theron_v1_native_stage_install_owns(uint16_t pc);
bool theron_v1_native_stage_install_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
/* Live $6148 retry resets the hardware stack and returns to the
 * game's initial stream. The caller clocks SEI/CLI and arbitrates IRQs. */
bool theron_v1_native_stage_restart_owns(uint16_t pc);
bool theron_v1_native_stage_restart_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
/* Stage $4214 copies one stream parameter into the tile work area,
 * executes the shared transfer helper and advances the stream. */
bool theron_v1_native_stage_tile_owns(uint16_t pc);
bool theron_v1_native_stage_tile_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
/* Stage $4916 clears the selected work record through $4F11. */
bool theron_v1_native_stage_work_clear_owns(uint16_t pc);
bool theron_v1_native_stage_work_clear_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
/* Stage $4647/$464F use the RAM far-call trampoline. */
bool theron_v1_native_stage_far_owns(uint16_t pc);
bool theron_v1_native_stage_far_cursor_frame(TheronV1SceneColdMappedBus *,
    uint8_t sp,unsigned off,uint16_t wrapper);
bool theron_v1_native_stage_far_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_native_stage_scan_entry_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_native_stage_descriptor_owns(uint16_t pc);
bool theron_v1_native_stage_descriptor_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_native_stage_root_frame(TheronV1SceneColdMappedBus *,uint8_t sp,unsigned off);
bool theron_v1_native_stage_far_work_owns(uint16_t pc);
bool theron_v1_native_stage_far_work_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_native_stage_flags_owns(uint16_t pc);
bool theron_v1_native_stage_flags_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_native_stage_49d3_owns(uint16_t pc);
bool theron_v1_native_stage_49d3_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *);
bool theron_v1_native_stage_3879_owns(uint16_t pc);
bool theron_v1_native_stage_3879_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *);
bool theron_v1_native_stage_48ac_owns(uint16_t pc);
bool theron_v1_native_stage_48ac_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *);
bool theron_v1_native_stage_4409_owns(uint16_t pc);
bool theron_v1_native_stage_4409_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif

bool theron_v1_native_stage_4433_owns(uint16_t pc);
bool theron_v1_native_stage_4433_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);

bool theron_v1_native_stage_bank82_init_owns(uint16_t pc);
bool theron_v1_native_stage_bank82_init_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);

bool theron_v1_native_stage_4696_owns(uint16_t pc);
bool theron_v1_native_stage_4696_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);

bool theron_v1_native_stage_406d_owns(uint16_t pc);
bool theron_v1_native_stage_406d_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);

bool theron_v1_native_stage_45ca_owns(uint16_t pc);
bool theron_v1_native_stage_45ca_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);

bool theron_v1_native_stage_4c16_owns(uint16_t pc);
bool theron_v1_native_stage_4c16_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);

bool theron_v1_native_stage_4259_owns(uint16_t pc);
bool theron_v1_native_stage_4259_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);

bool theron_v1_native_stage_dynamic_owns(uint16_t pc);
bool theron_v1_native_stage_dynamic_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);

bool theron_v1_native_stage_3a2e_owns(uint16_t pc);
bool theron_v1_native_stage_3a2e_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);

bool theron_v1_native_stage_4497_owns(uint16_t pc);
bool theron_v1_native_stage_4497_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);

bool theron_v1_native_stage_45b1_owns(uint16_t pc);
bool theron_v1_native_stage_45b1_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);

bool theron_v1_native_stage_4552_owns(uint16_t pc);
bool theron_v1_native_stage_4552_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);

bool theron_v1_native_stage_458e_owns(uint16_t pc);
bool theron_v1_native_stage_458e_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);

bool theron_v1_native_stage_424b_owns(uint16_t pc);
bool theron_v1_native_stage_424b_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);

bool theron_v1_native_stage_4250_owns(uint16_t pc);
bool theron_v1_native_stage_4250_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);

bool theron_v1_native_stage_4267_owns(uint16_t pc);
bool theron_v1_native_stage_4267_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);

bool theron_v1_native_stage_4278_owns(uint16_t pc);
bool theron_v1_native_stage_4278_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);

bool theron_v1_native_stage_427b_owns(uint16_t pc);
bool theron_v1_native_stage_427b_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);

bool theron_v1_native_stage_4293_owns(uint16_t pc);
bool theron_v1_native_stage_4293_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);

bool theron_v1_native_stage_4621_owns(uint16_t pc);
bool theron_v1_native_stage_4621_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);

bool theron_v1_native_stage_466b_owns(uint16_t pc);
bool theron_v1_native_stage_466b_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);

bool theron_v1_native_stage_463b_owns(uint16_t pc);
bool theron_v1_native_stage_463b_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);

bool theron_v1_native_stage_45f8_bank80_owns(uint16_t pc);
bool theron_v1_native_stage_45f8_bank80_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);

bool theron_v1_native_stage_4cfe_owns(uint16_t pc);
bool theron_v1_native_stage_4cfe_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);

bool theron_v1_native_stage_4cbf_owns(uint16_t pc);
bool theron_v1_native_stage_4cbf_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
