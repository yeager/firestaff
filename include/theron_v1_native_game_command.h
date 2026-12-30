#ifndef THERON_V1_NATIVE_GAME_COMMAND_H
#define THERON_V1_NATIVE_GAME_COMMAND_H
#include "theron_v1_scene_cold_host.h"
#include "theron_v1_native_loaded_entry.h"

/* Authenticate the bounded command and position instructions in original media. */
bool theron_v1_native_game_command_source(const uint8_t *,size_t,const char *);
/* Match only the source-qualified live bank and instruction. A match does
 * not establish that the caller has reached this code through gameplay. */
bool theron_v1_native_game_command_owns(const TheronV1SceneColdMappedBus *,uint16_t);
bool theron_v1_native_game_command_helper_owns(
    const TheronV1SceneColdMappedBus *,uint16_t,bool jp);
/* Execute a bounded $453A/$4540 self-modifying transfer helper instruction.
 * The caller must own the matching $CD87 invocation and its live stack. */
bool theron_v1_native_game_command_us_cc85_frame(TheronV1SceneColdMappedBus *,uint8_t,unsigned);
bool theron_v1_native_game_command_helper_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,bool jp,unsigned *cycles);
/* Execute one instruction, including real stack writes for JSR and TII.
 * The caller owns clock advancement, IRQ sampling, and subsequent callees.
 * The supported PCs cover the command dispatch, return and $C1FC copy,
 * followed by the bounded $C203 continuation. */
bool theron_v1_native_game_command_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,bool jp,unsigned *cycles);
/* Verify the selected-reference caller frame at fixed stack offsets.
 * This remains live while the gateway saves and restores its context. */
bool theron_v1_native_game_command_reference_gateway_frame(
    TheronV1SceneColdMappedBus *,bool jp);
/* Frame retained by the reference exit's $CD3F/$CD52 inline gateway. */
bool theron_v1_native_game_command_reference_exit_frame(
    TheronV1SceneColdMappedBus *,bool jp);
/* Check the remaining live stack after the second display's RTS. */
bool theron_v1_native_game_command_us_second_restore_frame(TheronV1SceneColdMappedBus *);
bool theron_v1_native_game_command_us_third_restore_frame(TheronV1SceneColdMappedBus *);
bool theron_v1_native_game_command_us_outer_restore_frame(TheronV1SceneColdMappedBus *);
/* Reverse the selected-reference $453A/$4540 saved RAM context after
 * the target returns to $4578/$457E. The caller clocks each instruction. */
bool theron_v1_native_game_command_postwait_return_step(
    TheronV1SceneColdMappedBus *bus,TheronV1ColdCpu *cpu,unsigned *cycles);
bool theron_v1_native_game_command_reference_restore_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,bool jp,unsigned *cycles);
/* The selected slot's $6E:$CA9A far target retains the inline
 * gateway and reference-exit frames. */
bool theron_v1_native_game_command_slot_frame(TheronV1SceneColdMappedBus *,bool jp);
bool theron_v1_native_game_command_slot_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,bool jp,unsigned *cycles);
/* Selected $C458/$C466 far targets in bank $6F. The inline helper
 * retains a synthetic $4577/$457D return until the target RTS. */
bool theron_v1_native_game_command_far_target_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,bool jp,unsigned *cycles);
/* Start the source $DAC9/$DAD0 TII. Advance with loaded_tia_step on the same
 * audio clock, deferring IRQ sampling until DONE at the next instruction. */
bool theron_v1_native_game_command_far_transfer_begin(TheronV1NativeLoadedTia *,
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,bool jp,unsigned ratio);
/* Resume either selected command after the tile builder returns.
 * The next mapper or $CF8F call is a separate owner. */
bool theron_v1_native_game_command_builder_post_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,bool jp,unsigned *cycles);
bool theron_v1_native_game_command_resume_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,bool jp,unsigned *cycles);
bool theron_v1_native_game_command_far_target_frame(
    TheronV1SceneColdMappedBus *,bool jp);
/* Execute the $CF8F command loop, including its inline gateway and
 * reverse return. The nonnegative table branch stops at $CFB1. */
bool theron_v1_native_game_command_second_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,bool jp,unsigned *cycles);
/* Third selected command: clock the two TII transfers separately. */
bool theron_v1_native_game_command_third_transfer(TheronV1NativeLoadedTia *,
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,bool,unsigned);
bool theron_v1_native_game_command_third_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,bool,unsigned *);
/* Third-command address mapper and empty-record continuation. */
bool theron_v1_native_game_command_third_address_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,bool,unsigned *);
/* US third-command positive attribute, coordinate and selector prefix. */
bool theron_v1_native_game_command_third_positive_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *);
/* Separately clocked US third-command drawing transfers and caller. */
bool theron_v1_native_game_command_third_draw_transfer(TheronV1NativeLoadedTia *,
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,unsigned);
bool theron_v1_native_game_command_third_draw_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *);
/* Selected US third-command pointer reader, retaining the $D12B frame. */
bool theron_v1_native_game_command_third_pointer_step(
 TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
/* US third-command collision gateway and its banked first JSR. */
bool theron_v1_native_game_command_third_collision_step(
 TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
/* US collision inline helper and its interrupt-atomic RAM TII. */
bool theron_v1_native_game_command_collision_inline_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
bool theron_v1_native_game_command_collision_transfer_begin(
    TheronV1NativeLoadedTia *,TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,unsigned);
/* Source-qualified US collision body after the inline helper returns. */
bool theron_v1_native_game_command_collision_body_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
/* A single invocation of the selected pose inline far trampoline. */
typedef struct {
    uint16_t caller,next_pc;
    uint8_t entry_sp,saved_mpr6,phase;
} TheronV1NativePoseFar;
bool theron_v1_native_pose_jp_bios_frame(TheronV1SceneColdMappedBus *,uint8_t,unsigned);
/* Clock one selected $6A:$D8EC/$D8FF instruction while the pose far
 * invocation is active. The draw JSR is executed and leaves a separate
 * callee boundary. Resume at the target's RTS after the real draw return. */
bool theron_v1_native_pose_draw_tii_begin(TheronV1NativeLoadedTia *,
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,bool jp,
    const TheronV1NativePoseFar *,unsigned ratio);
bool theron_v1_native_pose_draw_step(TheronV1SceneColdMappedBus *bus,
    TheronV1ColdCpu *cpu,bool jp,const TheronV1NativePoseFar *far,unsigned *cycles);
bool theron_v1_native_pose_target_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,bool jp,const TheronV1NativePoseFar *,unsigned *);
/* Begin after the caller's JSR has pushed its return. The target is a
 * separate owner. After its real RTS, resume with the same state. */
/* Nested $5D97/$5D99 from the selected pose bitmap. */
bool theron_v1_native_pose_nested_far_begin(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *,bool,const TheronV1NativePoseFar *,TheronV1NativePoseFar *);
/* Resume the observed US scene JSR after the IRQ restores $D342.
 * Executes the JSR and retains its far frame. The target remains separate. */
bool theron_v1_native_scene_resume_far_begin(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,TheronV1NativePoseFar *,unsigned *);
bool theron_v1_native_pose_far_begin(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *,bool jp,TheronV1NativePoseFar *);
/* Enter the $4064 main-loop call and retain its real outer frame.
 * The far target remains a separate source owner. */
/* Execute the selected main-loop callee until its nested $C9BD call.
 * The far state remains live until the real callee returns. */
bool theron_v1_native_main_calc_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,bool,TheronV1NativePoseFar *,unsigned *);
bool theron_v1_native_main_body_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,bool,TheronV1NativePoseFar *,unsigned *);
bool theron_v1_native_main_far_begin(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,bool,TheronV1NativePoseFar *,unsigned *);
bool theron_v1_native_pose_far_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,bool jp,TheronV1NativePoseFar *,unsigned *);
#endif
