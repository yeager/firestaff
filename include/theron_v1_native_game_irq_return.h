#ifndef THERON_V1_NATIVE_GAME_IRQ_RETURN_H
#define THERON_V1_NATIVE_GAME_IRQ_RETURN_H
#include "theron_v1_native_game_raster.h"
typedef struct { bool ready,jp; } TheronV1NativeGameIrqReturnSource;
typedef struct {
    TheronV1SceneColdHost *host;
    TheronV1HostAudioClockBridge *audio;
    TheronV1CpuClockSpeed speed;
    uint64_t remaining_master;
    bool jp,active,returned,faulted;
} TheronV1NativeGameIrqReturn;
typedef enum { THERON_GAME_IRQ_RETURN_ERROR=-1, THERON_GAME_IRQ_RETURN_STEP,
    THERON_GAME_IRQ_RETURN_FRAME, THERON_GAME_IRQ_RETURN_DONE } TheronV1NativeGameIrqReturnResult;
bool theron_v1_native_game_irq_return_source(const uint8_t *,size_t,const char *,
    TheronV1NativeGameIrqReturnSource *);
/* Begin after the raster branch's pad/gate return. The stack contains saved
 * MPR6, MPR3, X, Y, A, and the hardware IRQ frame in that order. */
bool theron_v1_native_game_irq_return_begin(TheronV1NativeGameIrqReturn *,
    const TheronV1NativeGameIrqReturnSource *,TheronV1SceneColdHost *,
    TheronV1HostAudioClockBridge *,TheronV1CpuClockSpeed);
/* DONE follows the real RTI and clock drain. On FRAME acknowledge next_frame. */
TheronV1NativeGameIrqReturnResult theron_v1_native_game_irq_return_step(
    TheronV1NativeGameIrqReturn *,uint64_t budget);
#endif
