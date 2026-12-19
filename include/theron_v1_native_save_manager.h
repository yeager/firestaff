#ifndef THERON_V1_NATIVE_SAVE_MANAGER_H
#define THERON_V1_NATIVE_SAVE_MANAGER_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_SAVE_MANAGER_INVALID=-1,
    THERON_SAVE_MANAGER_STEP,
    THERON_SAVE_MANAGER_CALL,
    THERON_SAVE_MANAGER_BOUNDARY
} TheronV1SaveManagerResult;
/* Qualify the resident source before selecting it among overlapping PC ranges. */
bool theron_v1_native_save_manager_owns(TheronV1SceneColdMappedBus *,uint16_t pc);
/* The CD service retains the original JSR frame while executing BIOS code.
 * The resident mapping and call bytes must still identify this serializer. */
bool theron_v1_native_save_manager_cd_context(TheronV1SceneColdMappedBus *,uint8_t sp,unsigned off);
bool theron_v1_native_save_manager_cd_request(TheronV1SceneColdMappedBus *,uint8_t sp);
/* Execute one original $6D:$DE21..$DEF8 instruction. CALL leaves the
 * actual JSR frame on the bus and the BIOS entry unexecuted. BOUNDARY
 * leaves unsupported branches untouched. The caller clocks each STEP
 * and CALL and arbitrates interrupts between instructions. */
TheronV1SaveManagerResult theron_v1_native_save_manager_step(
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
