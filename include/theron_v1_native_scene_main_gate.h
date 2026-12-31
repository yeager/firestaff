#ifndef THERON_V1_NATIVE_SCENE_MAIN_GATE_H
#define THERON_V1_NATIVE_SCENE_MAIN_GATE_H

#include "theron_v1_native_loaded_entry.h"

/* Authenticated game-owned main-loop and display entry instructions. */
typedef struct {
    uint8_t main[42], wait[12], display[8], mapper[10];
    uint8_t present[28], present_next[15], outline_prefix[12], outline_helper[34], outline_reader[30], outline_end[11], surface_helper[28], outline_dispatch[22], outline_record[64];
    uint8_t horizontal[38], vertical[33], surface_address[65], surface_ops[26];
    uint8_t horizontal_draw[120], vertical_draw[55], horizontal_masks[16], vertical_masks[8], vertical_helper[69];
    uint16_t wait_pc, display_pc, mapper_pc;
    uint32_t tag;
    /* Retained regional loop bytes. Existing field names serve both regions. */
    uint8_t us_loop_tail[0x7a], jp_4411[0x6a], jp_43f7[0x1a];
    uint8_t us_after_upload[0x1a], us_4415[7], us_441c[0x48], us_4464[3], us_4467[8];
} TheronV1NativeSceneMainSource;

bool theron_v1_native_scene_main_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneMainSource *);

typedef enum {
    THERON_NATIVE_MAIN_INVALID=-1,
    THERON_NATIVE_MAIN_STEP,
    THERON_NATIVE_MAIN_CALL,
    THERON_NATIVE_MAIN_CALL_A097
} TheronV1NativeSceneMainResult;

/* Execute one instruction from $4050 through the $A097 call or main
 * presentation. Presentation calls retain their actual JSR frames. The wait
 * samples the actual $28B7 byte and retains A across comparisons. CALL
 * leaves a real JSR frame on the live stack; the caller executes the
 * selected external routine and resumes at its actual RTS destination.
 * CALL_A097 likewise leaves the JSR frame and PC=$A097 for the scene owner.
 * The caller owns clock advancement, IRQ sampling and later display work.
 * Entry requires MPR2=$68, MPR0=$FF, MPR1=$F8, MPR7=$00 and binary mode. */
TheronV1NativeSceneMainResult theron_v1_native_scene_main_step(
    const TheronV1NativeSceneMainSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_native_scene_main_owns(const TheronV1NativeSceneMainSource *,
    const TheronV1SceneColdMappedBus *,uint16_t pc);
/* The horizontal drawing subroutine is also called by startup. The caller
 * validates its own stack frame and clocks block transfers separately. */
TheronV1NativeSceneMainResult theron_v1_native_scene_horizontal_step(
    const TheronV1NativeSceneMainSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_native_scene_horizontal_transfer_begin(
    const TheronV1NativeSceneMainSource *,TheronV1NativeLoadedTia *,
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,unsigned ratio);
TheronV1NativeSceneMainResult theron_v1_native_scene_vertical_step(
    const TheronV1NativeSceneMainSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_native_scene_vertical_transfer_begin(
    const TheronV1NativeSceneMainSource *,TheronV1NativeLoadedTia *,
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,unsigned ratio);
bool theron_v1_native_scene_surface_transfer_begin(
    const TheronV1NativeSceneMainSource *,TheronV1NativeLoadedTia *,
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,unsigned ratio);
/* Clock the source-owned final outline copy before its indirect dispatch. */
bool theron_v1_native_scene_outline_transfer_begin(
    const TheronV1NativeSceneMainSource *,TheronV1NativeLoadedTia *,
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,unsigned ratio);
#endif
