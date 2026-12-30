#ifndef THERON_V1_NATIVE_STARTUP_BOUNDS_H
#define THERON_V1_NATIVE_STARTUP_BOUNDS_H
#include "theron_v1_scene_cold_host.h"

typedef struct {
    uint8_t code[0x6f],call[3];
    bool jp;
    uint32_t tag;
} TheronV1NativeStartupBoundsSource;

bool theron_v1_native_startup_bounds_read(const uint8_t *,size_t,const char *,
    TheronV1NativeStartupBoundsSource *);
/* Execute the live $4245/$4248 bounds update through its RTS. The caller
 * supplies the JSR frame and owns IRQ arbitration and clock advancement. */
bool theron_v1_native_startup_bounds_step(const TheronV1NativeStartupBoundsSource *,
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
/* The loaded-entry caller owns the same specific outer frame as startup.
 * These helpers qualify that frame and the complete original routine.
 * They execute one instruction, including the caller JSR. */
bool theron_v1_native_startup_bounds_live_owns(
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,bool jp);
bool theron_v1_native_startup_bounds_live_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,bool jp,unsigned *cycles);
/* Validate the enclosing loaded frame while the far callee bank is mapped. */
bool theron_v1_native_startup_outer_raw(TheronV1SceneColdMappedBus *,bool jp,
    uint16_t *raw);
/* Authenticate the live post-bounds far-call frame and select its wrapper. */
bool theron_v1_native_startup_bounds_far_pair(TheronV1SceneColdMappedBus *,bool jp,
    uint16_t *wrapper_pc);
/* Validate the loaded target's complete canonical 91-byte span and
 * its live caller frame. Select the authentic seventh-JP trampoline variant
 * only when all eight paired operands and all other bytes match. The
 * third US dungeon also has a distinct inline target. */
bool theron_v1_native_startup_target_code_bind(
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,bool jp,
    uint8_t *code,size_t size);
#endif
