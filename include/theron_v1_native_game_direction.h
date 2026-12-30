#ifndef THERON_V1_NATIVE_GAME_DIRECTION_H
#define THERON_V1_NATIVE_GAME_DIRECTION_H
#include "theron_v1_cold_stage2_timed.h"

/* A bounded live owner for the authenticated direction routine. The caller
 * retains ownership after the original RTS returns. */
typedef struct { bool ready,jp; } TheronV1NativeGameDirectionSource;
typedef struct {
    TheronV1SceneColdHost *host;
    TheronV1HostAudioClockBridge *audio;
    TheronV1CpuClockSpeed speed;
    uint64_t remaining_master;
    uint8_t mpr0,mpr1,mpr2,mpr6,entry_sp,caller_mpr6,render_mpr3;
    bool jp,active,boundary,caller_active,caller_mapped,pending_active,queue_active,render_active,render_mapped,divide_active,irq_return_active,faulted;
} TheronV1NativeGameDirection;
typedef enum { THERON_GAME_DIRECTION_ERROR=-1, THERON_GAME_DIRECTION_STEP,
    THERON_GAME_DIRECTION_FRAME, THERON_GAME_DIRECTION_RETURN,
    THERON_GAME_DIRECTION_CALLER_CALL, THERON_GAME_DIRECTION_CALLER_RETURN,
    THERON_GAME_DIRECTION_PENDING_QUEUE, THERON_GAME_DIRECTION_QUEUE_DIRECTION,
    THERON_GAME_DIRECTION_QUEUE_STILL, THERON_GAME_DIRECTION_RENDER_DIVIDE,
    THERON_GAME_DIRECTION_IRQ_RETURN
} TheronV1NativeGameDirectionResult;
bool theron_v1_native_game_direction_source(const uint8_t *,size_t,const char *,
    TheronV1NativeGameDirectionSource *);
bool theron_v1_native_game_direction_begin(TheronV1NativeGameDirection *,
    const TheronV1NativeGameDirectionSource *,TheronV1SceneColdHost *,
    TheronV1HostAudioClockBridge *,TheronV1CpuClockSpeed);
/* Transfer the no-direction joypad POST directly to the same caller
 * continuation. The live IRQ JSR frame is still on the stack. */
bool theron_v1_native_game_direction_begin_post(TheronV1NativeGameDirection *,
    const TheronV1NativeGameDirectionSource *,TheronV1SceneColdHost *,
    TheronV1HostAudioClockBridge *,TheronV1CpuClockSpeed);
bool theron_v1_native_game_direction_continue_irq_return(TheronV1NativeGameDirection *);
bool theron_v1_native_game_direction_continue_caller(TheronV1NativeGameDirection *);
bool theron_v1_native_game_direction_continue_pending(TheronV1NativeGameDirection *);
bool theron_v1_native_game_direction_continue_queue(TheronV1NativeGameDirection *);
bool theron_v1_native_game_direction_continue_render(TheronV1NativeGameDirection *);
bool theron_v1_native_game_direction_continue_divide(TheronV1NativeGameDirection *);
TheronV1NativeGameDirectionResult theron_v1_native_game_direction_step(
    TheronV1NativeGameDirection *,uint64_t budget);
#endif
